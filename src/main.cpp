#include <Arduino.h>

// ===== PINS =====
const int POT = 34;
const int BTN = 4;
const int LED_G = 12;
const int LED_R = 13;
const int BUZ = 14;
const int REL = 27;
const int SEG[] = {18, 19, 21, 22, 23, 25};

// ===== SETTINGS =====
const int THRESH = 75;
const int DEBOUNCE = 200;
const int LOCKOUT = 2000;

// ===== SHARED STATE =====
volatile bool warning = false;  // volatile ensures compiler doesn't optimize reads

// ===== TASK 1: READ SENSORS & DECIDE =====
void sensorTask(void *pvParameters) {
  unsigned long lastBtn = 0;
  unsigned long lockoutEnd = 0;

  for (;;) {
    // Read temperature
    int temp = map(analogRead(POT), 0, 4095, 0, 100);

    // Read button (with debounce)
    if (digitalRead(BTN) == LOW && millis() - lastBtn > DEBOUNCE) {
      lastBtn = millis();
      lockoutEnd = millis() + LOCKOUT;
      warning = false;  // Direct write - atomic on ESP32
    }

    // Decide state
    if (millis() < lockoutEnd) {
      warning = false;           // Lockout active
    } else if (temp >= THRESH) {
      warning = true;            // Enter warning
    } else {
      warning = false;           // Return to normal
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);  // 10 Hz
  }
}

// ===== TASK 2: UPDATE OUTPUTS =====
void outputTask(void *pvParameters) {
  int lastTemp = 0;
  bool lastWarning = false;

  for (;;) {
    // Read warning directly (no mutex needed for bool on ESP32)
    bool currentWarning = warning;

    // Only update outputs if state changed
    if (currentWarning != lastWarning) {
      if (currentWarning) {
        digitalWrite(LED_G, LOW);
        digitalWrite(LED_R, HIGH);
        tone(BUZ, 1000);
        digitalWrite(REL, LOW);       // Cut load
        for (int i = 0; i < 6; i++) digitalWrite(SEG[i], HIGH);  // Show "0"
      } else {
        digitalWrite(LED_G, HIGH);
        digitalWrite(LED_R, LOW);
        noTone(BUZ);
        digitalWrite(REL, HIGH);      // Enable load
        digitalWrite(SEG[0], LOW);    // A
        digitalWrite(SEG[1], HIGH);   // B
        digitalWrite(SEG[2], HIGH);   // C
        digitalWrite(SEG[3], LOW);    // D
        digitalWrite(SEG[4], LOW);    // E
        digitalWrite(SEG[5], LOW);    // F → shows "1"
      }
      lastWarning = currentWarning;
    }

    // Log temperature
    int temp = map(analogRead(POT), 0, 4095, 0, 100);
    if (abs(temp - lastTemp) > 1) {
      Serial.println(currentWarning 
        ? "[WARN] " + String(temp) + "C | CUT" 
        : "[OK]   " + String(temp) + "C | ON");
      lastTemp = temp;
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);  // 10 Hz
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(500);

  // Pin setup
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_R, OUTPUT);
  pinMode(BUZ, OUTPUT);
  pinMode(REL, OUTPUT);
  for (int i = 0; i < 6; i++) pinMode(SEG[i], OUTPUT);

  // Start normal
  digitalWrite(LED_G, HIGH);
  digitalWrite(LED_R, LOW);
  noTone(BUZ);
  digitalWrite(REL, HIGH);
  digitalWrite(SEG[0], LOW);
  digitalWrite(SEG[1], HIGH);
  digitalWrite(SEG[2], HIGH);
  digitalWrite(SEG[3], LOW);
  digitalWrite(SEG[4], LOW);
  digitalWrite(SEG[5], LOW);

  Serial.println("\n=== TEMP SUPERVISION  ===");
  Serial.println("Threshold: " + String(THRESH) + "C");

  // Create tasks
  xTaskCreatePinnedToCore(sensorTask, "Sensor", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(outputTask, "Output", 2048, NULL, 1, NULL, 1);

  // Delete default loop task
  vTaskDelete(NULL);
}

void loop() {
  // Never runs
}