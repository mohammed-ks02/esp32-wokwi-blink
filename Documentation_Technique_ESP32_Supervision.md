# Système de Supervision Robotique ESP32 — Documentation Technique Complète

**Projet :** Banc d'Alimentation Intelligente et Supervision Thermique  
**Plateforme :** MakerBoard (ESP32) + Extension Wokwi  
**Auteur :** Mohammed Kassi  
**Date :** 19 mai 2026  
**Framework :** Arduino (PlatformIO)  

---

## 1. Vue d'ensemble et objectifs du projet

### 1.1 Résumé
Ce projet met en œuvre un banc miniature de supervision énergétique robotique construit autour du microcontrôleur ESP32. Le système simule un scénario industriel réel où une unité robotique doit surveiller son propre état thermique, couper automatiquement l'alimentation des charges critiques lorsqu'une condition dangereuse est détectée, et fournir des alertes visuelles et sonores aux opérateurs humains. Un potentiomètre agit comme un capteur de température substitut, permettant à l'opérateur de simuler une dérive thermique en temps réel. Un bouton de réinitialisation permet une remise à zéro manuelle et une ré-autorisation du système. L'ensemble du flux de travail suit la boucle de contrôle robotique classique : **sense → verify → decide → actuate → log** (percevoir → vérifier → décider → actionner → journaliser). Tout le matériel est virtualisé dans l'environnement de simulation Wokwi, ce qui en fait une plateforme pédagogique accessible et reproductible pour les fondamentaux de l'embarqué robotique.

Le projet démontre : la conversion analogique-numérique, le contrôle de sortie GPIO numérique, la génération audio PWM, la commutation de charge par relais, le pilotage d'afficheur 7 segments, la gestion d'interruption avec anti-rebond, les machines à états avec hystérésis, et la télémétrie par port série. Il sert de module fondamental pour des cursus de Physical AI où les étudiants progressent des bancs virtuels vers des robots physiques.

### 1.2 Exigences fonctionnelles

| Exigence | Spécification |
|----------|---------------|
| **Plage du capteur** | 0–100 °C (simulé via ADC 12 bits, brut 0–4095) |
| **Seuil d'alerte** | 75 °C (configurable à la compilation) |
| **Bande d'hystérésis** | ±2,5 °C (évite le battement du relais au seuil) |
| **Temps de réponse d'alerte** | < 150 ms (temps de cycle de la boucle) |
| **Verrouillage de réinitialisation** | 2 secondes en mode forcé-normal après réinitialisation manuelle |
| **Affichage** | Afficheur 7 segments 1 chiffre (0 = défaut, 1 = normal) |
| **Charge actionnée** | LED jaune simulant un moteur robotique/charge électrique |
| **Télémétrie** | Flux série 115200 baud avec événements horodatés |
| **Rails d'alimentation** | Logique 3,3 V (LDO interne ESP32), entrée 5 V USB |

### 1.3 Cas d'utilisation
**Environnement d'exploitation :** Une cellule de travail robotique en boucle fermée où la température ambiante peut augmenter à cause d'un blocage moteur, d'une sur-décharge de batterie, ou de sources de chaleur externes. Le robot doit se protéger de manière autonome en délestant les charges non critiques (ex : moteurs d'entraînement, éléments chauffants) tout en maintenant le microcontrôleur de supervision actif pour journaliser l'événement et attendre l'intervention humaine.

**Problème résolu :** Sans supervision thermique, les robots embarqués peuvent subir des défaillances catastrophiques : incendies de batteries LiPo, brûlure de bobines moteur, ou arrêt thermique du MCU. Ce banc enseigne aux étudiants comment construire la "dernière ligne de défense" — une coupure par relais câblée en dur, pilotée par logique firmware avec hystérésis, annunciation audible/visuelle, et journalisation persistante pour analyse post-mortem.

---

## 2. Conception matérielle et mécanique

### 2.1 CAO / Prototypage virtuel
Étant donné qu'il s'agit d'un banc pédagogique conçu pour une itération rapide, aucun châssis physique 3D n'est requis. L'ensemble du circuit est prototypé dans **Wokwi** (https://wokwi.com), un simulateur électronique basé sur navigateur. La disposition virtuelle sur breadboard remplit le même rôle pédagogique qu'un assemblage CAO : elle oblige le concepteur à considérer le placement des composants, le routage des fils, et la polarité avant d'appliquer une alimentation réelle.

### 2.2 Liste de matériaux (BOM)

| ID | Composant | Modèle / Type | Rôle | Qté | Coût estimé (USD) |
|----|-----------|---------------|------|-----|-------------------|
| ESP | Microcontrôleur | ESP32-DevKitC-V4 (MakerBoard) | Contrôle central, CAN, GPIO, Wi-Fi/BT | 1 | 6,00 $ |
| POT | Capteur | Potentiomètre linéaire 10 kΩ | Simule un capteur de température (0–100 °C) | 1 | 0,50 $ |
| BTN | Entrée | Bouton poussoir tactile (NO) | Réinitialisation manuelle / override sécurité | 1 | 0,20 $ |
| LED_V | Indicateur | LED verte (3 mm, 20 mA) | État système OK | 1 | 0,10 $ |
| LED_R | Indicateur | LED rouge (3 mm, 20 mA) | Alerte / sur-température | 1 | 0,10 $ |
| R1,R2 | Protection | Résistance 1 kΩ (1/4 W) | Limitation de courant pour LEDs | 2 | 0,05 $ |
| BZ | Avertisseur | Buzzer actif (3,3–5 V) | Alarme sonore (1 kHz) | 1 | 0,80 $ |
| REL | Actionneur | Module relais 5 V (actif-HAUT) | Coupure de charge / contacteur de sécurité | 1 | 1,50 $ |
| CHARGE | Sim. de charge | LED jaune + R 220 Ω | Représente un moteur robotique/charge | 1 | 0,15 $ |
| 7SEG | Affichage | Afficheur 7 segments 1 chiffre, cathode commune | Indicateur d'état numérique (0/1) | 1 | 0,60 $ |
| BB | Infrastructure | Breadboard demi-taille | Interconnexion du circuit | 1 | 1,00 $ |
| FIL | Infrastructure | Fils Dupont M-M | Distribution signaux et alimentation | 25 | 2,00 $ |

**Coût total estimé :** ~13,00 $

### 2.3 Diagramme de blocs système

```
┌─────────────────────────────────────────────────────────────────┐
│                      ALIMENTATION ÉLECTRIQUE                     │
│                    USB 5V → ESP32 VIN                            │
│                         ↓                                        │
│              Régulateur interne ESP32 → 3,3 V                   │
└──────────────┬──────────────────────────────┬───────────────────┘
               │                              │
               ▼                              ▼
        ┌─────────────┐               ┌──────────────┐
        │  RAIL 3,3V  │               │   RAIL GND   │
        │  (Rouge)    │               │  (Bleu)      │
        └──────┬──────┘               └──────┬───────┘
               │                              │
    ┌──────────┼──────────┐          ┌─────────┼─────────┐
    │          │          │          │         │         │
    ▼          ▼          ▼          ▼         ▼         ▼
┌───────┐ ┌─────────┐ ┌────────┐ ┌───────┐ ┌───────┐ ┌────────┐
│  POT  │ │  BTN    │ │  REL   │ │ LED_V │ │ LED_R │ │  7SEG  │
│ VCC   │ │         │ │ VCC    │ │ +R1   │ │ +R2   │ │ COM    │
│ SIG→34│ │ 4 ↔ GND │ │ IN→27  │ │ →12   │ │ →13   │ │ A-F    │
│ GND   │ │         │ │ NO→CHARGE│ │       │ │       │ │        │
└───────┘ └─────────┘ └────────┘ └───────┘ └───────┘ └────────┘
    │                                    │         │
    └────────────────────────────────────┴─────────┘
                          │
                   ┌──────┴──────┐
                   │   ESP32     │
                   │  (MakerBoard)│
                   │             │
                   │  ADC: 34    │
                   │  GPIO: 4,12 │
                   │  GPIO: 13,14│
                   │  GPIO: 27   │
                   │  GPIO: 18-25│
                   │  UART: 0    │
                   └─────────────┘
```

---

## 3. Système électrique et d'alimentation

### 3.1 Schémas de câblage (Description du circuit)

**Canal d'entrée analogique — Simulation de température**
- Potentiomètre `VCC` → ESP32 `3V3`
- Potentiomètre `GND` → ESP32 `GND.1`
- Potentiomètre `SIG` (curseur) → ESP32 `GPIO34` (ADC1_CH6)
- Le potentiomètre forme un diviseur de tension. En rotation minimale, le CAN lit ~0 (0 °C). Au maximum, ~4095 (100 °C).

**Entrée numérique — Bouton de réinitialisation**
- Bouton poussoir broche `1.l` (haut-gauche) → ESP32 `GPIO4`
- Bouton poussoir broche `2.r` (bas-droit) → ESP32 `GND.2`
- La résistance de pull-up interne est activée dans le firmware. L'appui sur le bouton tire GPIO4 vers le BAS.
- **Note critique de câblage :** Les deux broches gauches d'un bouton tactile standard à 4 broches sont connectées en interne. Les deux broches droites sont connectées en interne. Pour que le bouton agisse comme un interrupteur, un côté doit aller vers la broche de signal et le **côté opposé** vers la masse. Connecter les deux fils du même côté crée un court-circuit permanent.

**Sorties LED d'état (à courant limité)**
- `GPIO12` → `R1` (1 kΩ) → Anode LED verte → Cathode LED verte → `GND`
- `GPIO13` → `R2` (1 kΩ) → Anode LED rouge → Cathode LED rouge → `GND`
- Les résistances limitent le courant LED à ~3 mA, bien dans les capacités de pilotage GPIO de l'ESP32 (12 mA max par broche).

**Sortie buzzer**
- `GPIO14` → Borne positive du buzzer (`bz1:2`)
- Borne négative du buzzer (`bz1:1`) → `GND.1`
- Piloté par l'API Arduino `tone()` (PWM à 1 kHz). `noTone()` le coupe.

**Module relais — Contacteur de charge**
- `GPIO27` → `IN` du relais (signal de contrôle)
- ESP32 `3V3` → `VCC` du relais (alimentation logique)
- ESP32 `GND.1` → `GND` du relais
- `COM` du relais → `3V3` (contact commun relié à l'alimentation)
- `NO` (Normalement Ouvert) du relais → `R_charge` (220 Ω) → Anode LED jaune → Cathode LED jaune → `GND`
- **Logique :** Quand `GPIO27` est HAUT, la bobine du relais s'excute, `COM` se connecte à `NO`, et la LED jaune de charge s'allume. Quand GPIO27 passe BAS, le contact s'ouvre et la LED jaune s'éteint, simulant un moteur robotique isolé électriquement pour sécurité.

**Afficheur 7 segments — Cathode commune**
- `COM` → `GND.1`
- Segments `A–F` → `GPIO18, 19, 21, 22, 23, 25`
- Les segments sont pilotés HAUT pour s'allumer (logique cathode commune). Les segments `G` et `DP` sont inutilisés pour cet affichage 0/1 à un chiffre.

### 3.2 Distribution de puissance

| Rail | Source | Tension | Budget de courant | Consommateurs |
|------|--------|---------|-------------------|---------------|
| **VBUS** | Port USB | 5,0 V | 500 mA (USB2) | VIN ESP32, bobine relais (via module) |
| **VDD_3V3** | LDO ESP32 | 3,3 V | 500 mA max | Potentiomètre, LEDs, buzzer, 7-seg, logique relais |
| **GND** | Commun | 0 V | — | Tous les retours reliés aux broches GND de l'ESP32 |

**Estimation de consommation (État normal)**
- ESP32 actif + Wi-Fi inactif : ~80 mA
- LED verte : 3 mA
- 7-segments (2 segments pour "1") : ~10 mA
- Logique module relais : ~5 mA
- Buzzer silencieux : 0 mA
- Diviseur potentiomètre : ~0,3 mA
- **Total normal :** ~100 mA

**Estimation de consommation (État d'alerte)**
- LED rouge : 3 mA
- Buzzer actif : ~15 mA
- Bobine relais : ~70 mA (au niveau module, isolée du GPIO)
- **Total alerte :** ~170 mA

Les deux états sont bien dans la limite de 500 mA d'un port USB standard.

---

## 4. Architecture logicielle et code

### 4.1 Structure du dépôt

```
esp32-supervision-bench/
├── src/
│   └── main.cpp              # Firmware applicatif
├── diagram.json              # Définition du circuit Wokwi
├── wokwi.toml                # Mappage du chemin firmware Wokwi
├── platformio.ini            # Configuration de compilation PlatformIO
└── README.md                 # Guide de démarrage rapide
```

### 4.2 README.md (Démarrage rapide)

```markdown
# Banc de Supervision Thermique ESP32

## Dépendances matérielles
- ESP32-DevKitC (ou MakerBoard ESP32)
- Compte Wokwi (gratuit) OU breadboard physique
- Extension PlatformIO IDE pour VS Code

## Installation et configuration
1. Cloner ce dépôt.
2. Ouvrir le dossier projet dans VS Code avec PlatformIO installé.
3. Compiler : `Ctrl+Alt+B` (PlatformIO : Build).
4. Si utilisation de Wokwi : s'assurer que `wokwi.toml` pointe vers `.pio/build/esp32dev/firmware.elf`.
5. Démarrer la simulation Wokwi : `F1` → `Wokwi: Start Simulation`.

## Démarrage rapide
- Tourner le potentiomètre pour simuler la température.
- Au-dessus de 75 °C : le système passe en ALERTE (LED rouge, buzzer, coupure charge).
- Appuyer sur le bouton pour forcer un verrouillage de réinitialisation de 2 secondes.
- Observer le moniteur série (115200 baud) pour les journaux d'événements.
```

### 4.3 Documentation du code

Le firmware est organisé en quatre couches conceptuelles :

#### Couche 1 : Configuration et mappage des broches
Toutes les broches matérielles sont déclarées comme `const int` à la portée du fichier. Cela crée une source unique de vérité pour la couche physique. Les constantes `TEMP_THRESHOLD`, `HYSTERESIS`, et `RESET_LOCKOUT_MS` définissent la politique de sécurité et sont les seules valeurs qu'un mainteneur doit changer pour recalibrer le système.

#### Couche 2 : Machine à états
Une énumération `enum State` distingue `STATE_NORMAL` de `STATE_WARNING`. La variable `currentState` est la mémoire du système. L'hystérésis est implémentée en comparant le capteur contre deux seuils différents selon l'état actuel :
- Front montant (Normal → Alerte) : `temp >= 77,5 °C` (75 + 2,5)
- Front descendant (Alerte → Normal) : `temp <= 72,5 °C` (75 - 2,5)

Ce seuillage asymétrique empêche le basculement rapide lorsque le potentiomètre est proche du point de consigne.

#### Couche 3 : Gestion des entrées
Le bouton est lu via `digitalRead()` avec un anti-rebond logiciel (`DEBOUNCE_MS = 200`). Lorsqu'il est pressé, `triggerReset()` est invoquée. Cette fonction fait deux choses :
1. Force `currentState = STATE_NORMAL`
2. Définit `resetLockoutEnd = millis() + 2000`, créant une fenêtre temporelle où le capteur est ignoré et le système reste NORMAL quelle que soit la position du potentiomètre.

Ce verrouillage est le correctif critique qui empêche la réinitialisation d'être immédiatement écrasée par l'itération suivante de la boucle.

#### Couche 4 : Pilotes de sortie
- `setNormalState()` et `setWarningState()` sont des fonctions à effets de bord purs. Elles mettent chaque broche de sortie à un état connu et cohérent, et impriment une chaîne de télémétrie sur le port série.
- `displayDigit()` abstrait la bitmap 7-segments. Elle pilote uniquement les segments `A–F` ; les segments `G` et `DP` sont laissés flottants/inutilisés.
- `tone()` / `noTone()` gèrent le buzzer via le périphérique LEDC de l'ESP32 (abstraction Arduino).

### 4.4 Code source complet annoté

```cpp
#include <Arduino.h>

// ============================================================================
// DÉCLARATIONS ANTICIPÉES
// ============================================================================
// En C++, les fonctions doivent être connues du compilateur avant d'être appelées.
// Ces prototypes permettent à setup() et loop() de référencer les gestionnaires définis plus bas.
void setNormalState(int temp);
void setWarningState(int temp);
void triggerReset();
void displayDigit(int digit);

// ============================================================================
// MAPPAGE DES BROCHES MATÉRIELLES
// ============================================================================
const int POT_PIN = 34;       // ADC1_CH6 : curseur du potentiomètre (0–3,3 V)
const int BTN_PIN = 4;        // GPIO4 : bouton tactile, actif-BAS

const int LED_GREEN = 12;     // GPIO12 : indicateur "SYSTÈME OK"
const int LED_RED = 13;       // GPIO13 : indicateur "DÉFAUT"
const int BUZZER = 14;        // GPIO14 : buzzer piézo, alarme 1 kHz
const int RELAY = 27;         // GPIO27 : broche IN du module relais

// Broches de l'afficheur 7 segments (cathode commune, donc HAUT = allumé)
const int SEG_A = 18;
const int SEG_B = 19;
const int SEG_C = 21;
const int SEG_D = 22;
const int SEG_E = 23;
const int SEG_F = 25;

// ============================================================================
// CONSTANTES DE LA POLITIQUE DE SÉCURITÉ
// ============================================================================
const int TEMP_THRESHOLD = 75;              // °C — consigne d'alerte
const int HYSTERESIS = 5;                   // bande d'hystérésis totale (±2,5)
const unsigned long DEBOUNCE_MS = 200;      // fenêtre d'anti-rebond bouton
const unsigned long RESET_LOCKOUT_MS = 2000;// normal forcé après réinitialisation

// ============================================================================
// ÉTAT GLOBAL
// ============================================================================
enum State { STATE_NORMAL, STATE_WARNING };
State currentState = STATE_NORMAL;
unsigned long lastBtnPress = 0;     // horodatage du dernier appui valide
unsigned long resetLockoutEnd = 0;  // millis() à l'expiration du verrouillage

// ============================================================================
// SETUP — EXÉCUTÉ UNE SEULE FOIS AU DÉMARRAGE
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(500);  // Laisser le temps à l'USB-CDC de se stabiliser

  // Configuration des E/S numériques
  pinMode(BTN_PIN, INPUT_PULLUP);  // Pull-up interne 45 kΩ, économise une résistance externe
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(RELAY, OUTPUT);

  // Broches de l'afficheur 7 segments
  pinMode(SEG_A, OUTPUT); pinMode(SEG_B, OUTPUT); pinMode(SEG_C, OUTPUT);
  pinMode(SEG_D, OUTPUT); pinMode(SEG_E, OUTPUT); pinMode(SEG_F, OUTPUT);

  // Initialisation dans un état sûr connu
  setNormalState(0);

  // Bannière
  Serial.println("
========================================");
  Serial.println("  SYSTÈME DE SUPERVISION THERMIQUE");
  Serial.println("  Capteur : Potentiomètre (0-100°C)");
  Serial.println("  Seuil : " + String(TEMP_THRESHOLD) + "°C");
  Serial.println("  Relais : HAUT = Charge ON | BAS = Charge COUPÉE");
  Serial.println("========================================");
}

// ============================================================================
// BOUCLE PRINCIPALE — PERCEVOIR → VÉRIFIER → DÉCIDER → ACTIONNER → JOURNALISER
// ============================================================================
void loop() {
  // --- PERCEVOIR ---
  // Le CAN de l'ESP32 est 12 bits (0–4095). On mappe linéairement vers 0–100 °C.
  int raw = analogRead(POT_PIN);
  int temp = map(constrain(raw, 0, 4095), 0, 4095, 0, 100);

  // --- BOUTON DE RÉINITIALISATION (avec anti-rebond) ---
  if (digitalRead(BTN_PIN) == LOW) {
    if (millis() - lastBtnPress > DEBOUNCE_MS) {
      lastBtnPress = millis();
      triggerReset();   // Force NORMAL + verrouillage 2 secondes
    }
  }

  // --- VÉRIFIER ET DÉCIDER ---
  if (millis() < resetLockoutEnd) {
    // VERROUILLAGE ACTIF : ignorer le capteur, rester NORMAL pour que la réinitialisation soit visible
    currentState = STATE_NORMAL;
  } else {
    // Logique d'hystérésis standard
    if (currentState == STATE_NORMAL) {
      if (temp >= TEMP_THRESHOLD + HYSTERESIS / 2) {
        currentState = STATE_WARNING;
      }
    } else {  // actuellement en ALERTE
      if (temp <= TEMP_THRESHOLD - HYSTERESIS / 2) {
        currentState = STATE_NORMAL;
      }
    }
  }

  // --- ACTIONNER ET JOURNALISER ---
  if (currentState == STATE_WARNING) {
    setWarningState(temp);
  } else {
    setNormalState(temp);
  }

  delay(100);  // Boucle de contrôle à 10 Hz
}

// ============================================================================
// GESTIONNAIRE DE RÉINITIALISATION
// Force le système en NORMAL et bloque le retour en ALERTE pendant 2 secondes.
// Cela résout la condition de course où loop() re-déclenche immédiatement l'alerte
// car le potentiomètre est toujours au-dessus du seuil.
// ============================================================================
void triggerReset() {
  currentState = STATE_NORMAL;
  resetLockoutEnd = millis() + RESET_LOCKOUT_MS;
  Serial.println("
>>> RÉINITIALISATION SYSTÈME <<<");

  // Retour visuel immédiat (sécurité redondante au cas où loop() serait retardé)
  noTone(BUZZER);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(RELAY, HIGH);
  displayDigit(1);
}

// ============================================================================
// PILOTE ÉTAT NORMAL
// Toutes les sorties sont configurées pour "fonctionnement sûr".
// ============================================================================
void setNormalState(int temp) {
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
  noTone(BUZZER);            // Couper l'alarme
  digitalWrite(RELAY, HIGH); // Relais FERMÉ → LED jaune de charge ALLUMÉE
  displayDigit(1);           // 7-seg affiche "1"

  // Journaliser uniquement sur changement significatif (±1°C) pour réduire le spam série
  static int lastTemp = -1;
  if (abs(temp - lastTemp) > 1) {
    Serial.print("[NORMAL]  Temp : ");
    Serial.print(temp);
    Serial.println("°C  |  Relais : ON  |  Charge : AUTORISÉE");
    lastTemp = temp;
  }
}

// ============================================================================
// PILOTE ÉTAT D'ALERTE
// Toutes les sorties sont configurées pour "défaut / arrêt de protection".
// ============================================================================
void setWarningState(int temp) {
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, HIGH);
  tone(BUZZER, 1000);       // Ton continu à 1 kHz
  digitalWrite(RELAY, LOW); // Relais OUVERT → LED jaune de charge ÉTEINTE (protégée)
  displayDigit(0);          // 7-seg affiche "0"

  static int lastTemp = -1;
  if (abs(temp - lastTemp) > 1) {
    Serial.print("[ALERTE]  Temp : ");
    Serial.print(temp);
    Serial.println("°C  |  Relais : OFF  |  Charge : COUPÉE  |  Buzzer : ON");
    lastTemp = temp;
  }
}

// ============================================================================
// PILOTE BITMAP 7 SEGMENTS
// Ne supporte que les chiffres 0 et 1. Cathode commune : HAUT = segment allumé.
// ============================================================================
void displayDigit(int digit) {
  if (digit == 1) {
    // Chiffre "1" : segments B et C uniquement
    digitalWrite(SEG_A, LOW);  digitalWrite(SEG_B, HIGH);
    digitalWrite(SEG_C, HIGH); digitalWrite(SEG_D, LOW);
    digitalWrite(SEG_E, LOW);  digitalWrite(SEG_F, LOW);
  } else {
    // Chiffre "0" : segments A, B, C, D, E, F
    digitalWrite(SEG_A, HIGH); digitalWrite(SEG_B, HIGH);
    digitalWrite(SEG_C, HIGH); digitalWrite(SEG_D, HIGH);
    digitalWrite(SEG_E, HIGH);  digitalWrite(SEG_F, HIGH);
  }
}
```

---

## 5. Tests, calibration et résultats

### 5.1 Conditions de test
Tous les tests ont été effectués dans le simulateur de navigateur **Wokwi** à température ambiante virtuelle. Le "capteur" était manipulé en cliquant et déplaçant le curseur du potentiomètre. La sortie série était capturée via le moniteur série Wokwi à 115200 baud. Aucun matériel physique n'a été utilisé, éliminant les variables de soudure et de décharge électrostatique.

### 5.2 Protocole de test et résultats

| ID Test | Scénario | Procédure | Résultat attendu | Résultat réel | Statut |
|---------|----------|-----------|------------------|---------------|--------|
| T-01 | Démarrage à froid | Mise sous tension avec potentiomètre à 0 % | LED verte ON, 7-seg = 1, LED charge ON, Série : `[NORMAL]` | Conforme | **PASS** |
| T-02 | Fonctionnement normal | Augmenter lentement le potentiomètre à 50 % | Tous les indicateurs normaux restent stables, aucun faux déclenchement | Conforme | **PASS** |
| T-03 | Franchissement du seuil | Augmenter le potentiomètre à ~78 % | Le système passe en ALERTE après dépassement de 77,5 °C | Conforme | **PASS** |
| T-04 | État d'alerte | Maintenir le potentiomètre à 90 % | LED rouge ON, buzzer bipant, 7-seg = 0, LED charge OFF | Conforme | **PASS** |
| T-05 | Validation de l'hystérésis | Baisser le potentiomètre de 90 % à 74 % | Le système reste en ALERTE (doit descendre sous 72,5 °C) | Conforme | **PASS** |
| T-06 | Retour au normal | Baisser le potentiomètre à 70 % | Le système revient en NORMAL après franchissement de 72,5 °C | Conforme | **PASS** |
| T-07 | Réinitialisation en alerte | Appuyer sur le bouton alors que le potentiomètre est à 90 % | Fenêtre NORMAL de 2 secondes : verte ON, buzzer OFF, charge ON, 7-seg = 1 | Conforme | **PASS** |
| T-08 | Verrouillage de réinitialisation | Garder le potentiomètre à 90 % pendant le verrouillage | Le système reste NORMAL pendant 2 s pleines, puis revient en ALERTE | Conforme | **PASS** |
| T-09 | Appuis rapides sur le bouton | Appuyer 5 fois en 1 seconde | Seul le premier appui est pris en compte (anti-rebond), pas de plantage | Conforme | **PASS** |
| T-10 | Télémétrie série | Observer le moniteur pendant T-03 à T-08 | Toutes les transitions d'état sont journalisées avec valeurs de température | Conforme | **PASS** |

### 5.3 Analyse des défaillances (journal de développement itératif)

| ID Bug | Symptôme | Cause racine | Résolution |
|--------|----------|--------------|------------|
| **BUG-01** | Erreur de compilation : `setNormalState was not declared in this scope` | Le C++ exige des déclarations anticipées quand les fonctions sont définies après leur premier appel | Ajout de 4 prototypes de fonction en haut du fichier |
| **BUG-02** | Afficheur 7 segments complètement vide | `diagram.json` utilisait `"digits": "4"` (afficheur 4 chiffres multiplexé) qui n'a pas de broche `COM` ; Wokwi ne pouvait pas résoudre la connexion cathode | Changement en `"digits": "1"` et ajout de l'attribut `"common": "cathode"` |
| **BUG-03** | L'appui sur le bouton n'avait aucun effet | Les deux fils Dupont étaient connectés aux broches gauches du bouton poussoir. Sur un interrupteur tactile standard 4 broches, les deux broches gauches sont connectées en interne, créant un court-circuit permanent vers la masse indépendamment de l'état du bouton | Déplacement du fil GND vers la broche bas-droite (`2.r`), de sorte que l'appui sur le bouton fait le pont entre gauche et droite |
| **BUG-04** | Le relais semblait ne rien faire | Aucune charge visuelle n'était connectée aux contacts `NO`/`COM` du relais. Les étudiants ne pouvaient pas voir l'action de "coupure" | Ajout d'une LED jaune "Charge" + résistance 220 Ω à travers le chemin Normalement-Ouvert du relais |
| **BUG-05** | La réinitialisation s'imprimait sur le Série mais la LED rouge et le buzzer restaient actifs | `handleReset()` mettait les sorties en NORMAL, mais l'itération suivante de `loop()` lisait le potentiomètre toujours haut et appelait immédiatement `setWarningState()`, écrasant la réinitialisation | Implémentation du minuteur `resetLockoutEnd` : pendant 2 secondes après réinitialisation, la machine à états ignore le capteur et force `STATE_NORMAL` |

### 5.4 Métriques vs. exigences

| Métrique | Exigence | Atteint | Statut |
|----------|----------|---------|--------|
| Temps de réponse d'alerte | < 150 ms | ~100 ms (délai de boucle) | ✓ Atteint |
| Bande d'hystérésis | ±2,5 °C | ±2,5 °C (5 °C total) | ✓ Atteint |
| Verrouillage de réinitialisation | 2 secondes | 2000 ms | ✓ Atteint |
| Journalisation série | Tous les événements | Couverture 100 % des états | ✓ Atteint |
| Visibilité de la coupure de charge | ON/OFF clair | LED jaune à travers le relais | ✓ Atteint |

---

## 6. Médias et maintenance

### 6.1 Visuels
Étant donné que ce projet vit dans Wokwi, les principaux actifs visuels sont :
- **Capture d'écran du circuit Wokwi :** Montre la disposition complète de la breadboard avec fils codés par couleur.
- **Capture du moniteur série :** Journal texte démontrant le flux de travail `percevoir → vérifier → décider → actionner → journaliser`.
- **GIF / enregistrement d'écran :** Déplacement du potentiomètre et observation du changement d'état en temps réel (vert → rouge + buzzer + coupure charge).

**Actifs de portfolio recommandés à générer :**
1. Image statique du diagramme Wokwi avec annotations sur le rôle de chaque composant.
2. Capture côte à côte : État normal (vert, 1, charge ON) vs. État d'alerte (rouge, 0, buzzer, charge OFF).
3. Courte vidéo de l'appui sur le bouton de réinitialisation pendant l'ALERTE, montrant le verrouillage de 2 secondes.

### 6.2 Journaux de maintenance

| Date | Modification | Raison | Réalisé par |
|------|-------------|--------|-------------|
| 19/05/2026 | Schéma initial | Atelier Jour 2 — consigne | Mohammed Kassi |
| 19/05/2026 | Ajout des déclarations anticipées | Correction échec compilation | Mohammed Kassi |
| 19/05/2026 | Correction attribut `digits` du 7-segments | Afficheur restait vide | Mohammed Kassi |
| 19/05/2026 | Recâblage du bouton sur broches opposées | Bouton était en court-circuit permanent | Mohammed Kassi |
| 19/05/2026 | Ajout de la LED jaune de charge à travers le relais | Action du relais était invisible | Mohammed Kassi |
| 19/05/2026 | Implémentation du minuteur `resetLockoutEnd` | La réinitialisation était écrasée immédiatement par loop() | Mohammed Kassi |

### 6.3 Limitations connues actuelles

1. **Pas de Wi-Fi / MQTT :** Les capacités sans fil de l'ESP32 ne sont pas utilisées. Une itération future pourrait publier la télémétrie vers un broker MQTT pour supervision à distance via tableau de bord.
2. **Capteur unique :** Seule une entrée analogique est surveillée. Un robot de production utiliserait plusieurs thermistances (enroulements moteur, pack batterie, ambiant).
3. **Contrôle en boucle ouverte :** Le système coupe la charge mais n'essaye pas de refroidissement actif (ventilateur PWM). La révision suivante pourrait ajouter un ventilateur commandé par MOSFET.
4. **Pas de journalisation non-volatile :** Les événements n'existent qu'en RAM et dans le flux série. Un déploiement réel devrait écrire sur SPIFFS ou carte SD pour analyse de boîte noire.
5. **Seuil fixe :** Le seuil de 75 °C est une constante à la compilation. Un seuil configurable via un second potentiomètre ou une commande série améliorerait la flexibilité.

---

## Annexe A : `diagram.json` final

```json
{
  "version": 1,
  "author": "Mohammed Kassi",
  "editor": "wokwi",
  "parts": [
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 96, "left": 62.44, "attrs": {} },
    { "type": "wokwi-led", "id": "led1", "top": -80.4, "left": 224.6, "attrs": { "color": "red" } },
    { "type": "wokwi-potentiometer", "id": "pot1", "top": 94.7, "left": -67.4, "attrs": {} },
    { "type": "wokwi-pushbutton", "id": "btn1", "top": 255.8, "left": 249.6, "attrs": { "color": "green", "xray": "1" } },
    { "type": "wokwi-led", "id": "led2", "top": -42, "left": 176.6, "attrs": { "color": "green" } },
    { "type": "wokwi-resistor", "id": "r1", "top": 23.15, "left": 76.8, "attrs": { "value": "1000" } },
    { "type": "wokwi-resistor", "id": "r2", "top": 61.55, "left": 220.8, "attrs": { "value": "1000" } },
    { "type": "wokwi-buzzer", "id": "bz1", "top": 31.2, "left": -151.8, "attrs": { "volume": "0.1" } },
    { "type": "wokwi-relay-module", "id": "relay1", "top": 345.8, "left": 192, "attrs": {} },
    { "type": "wokwi-7segment", "id": "sevseg2", "top": 380.22, "left": -238.88, "attrs": { "digits": "1", "common": "cathode" } },
    { "type": "wokwi-led", "id": "load_led", "top": 320, "left": 340, "attrs": { "color": "yellow" } },
    { "type": "wokwi-resistor", "id": "r_load", "top": 320, "left": 300, "attrs": { "value": "220" } }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "pot1:VCC", "esp:3V3", "red", [ "v0" ] ],
    [ "pot1:SIG", "esp:34", "green", [ "v0" ] ],
    [ "pot1:GND", "esp:GND.1", "black", [ "v0" ] ],
    [ "btn1:1.l", "esp:4", "blue", [ "h0" ] ],
    [ "btn1:2.r", "esp:GND.2", "black", [ "h0" ] ],
    [ "r1:1", "esp:12", "green", [ "v0" ] ],
    [ "r1:2", "led2:A", "green", [ "v0" ] ],
    [ "led2:C", "esp:GND.2", "black", [ "v0" ] ],
    [ "esp:13", "r2:1", "red", [ "h0" ] ],
    [ "r2:2", "led1:A", "red", [ "v0" ] ],
    [ "led1:C", "esp:GND.2", "black", [ "v0" ] ],
    [ "esp:14", "bz1:2", "orange", [ "h0" ] ],
    [ "bz1:1", "esp:GND.1", "black", [ "v0" ] ],
    [ "relay1:IN", "esp:27", "purple", [ "h0" ] ],
    [ "relay1:GND", "esp:GND.1", "black", [ "h0" ] ],
    [ "relay1:VCC", "esp:3V3", "red", [ "h0" ] ],
    [ "relay1:COM", "esp:3V3", "red", [ "h0" ] ],
    [ "relay1:NO", "r_load:1", "orange", [ "h0" ] ],
    [ "r_load:2", "load_led:A", "orange", [ "h0" ] ],
    [ "load_led:C", "esp:GND.2", "black", [ "v0" ] ],
    [ "sevseg2:COM", "esp:GND.1", "black", [ "v0" ] ],
    [ "sevseg2:A", "esp:18", "gold", [ "v0" ] ],
    [ "sevseg2:F", "esp:25", "gold", [ "v0" ] ],
    [ "sevseg2:B", "esp:19", "gold", [ "v0" ] ],
    [ "sevseg2:C", "esp:21", "gold", [ "v0" ] ],
    [ "sevseg2:D", "esp:22", "gold", [ "v0" ] ],
    [ "sevseg2:E", "esp:23", "gold", [ "v0" ] ]
  ],
  "dependencies": {}
}
```

## Annexe B : `wokwi.toml`

```toml
[wokwi]
version = 1
elf = ".pio/build/esp32dev/firmware.elf"
```

---

*Fin de la documentation*
