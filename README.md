# ESP32 Thermal Supervision Bench

A **robotic power bank** and **thermal supervision bench** built around the ESP32. This project simulates a real industrial scenario where a robotic unit must monitor its own thermal state, automatically cut power to critical loads when a dangerous condition is detected, and provide visual and audible alerts. A potentiometer acts as a temperature proxy, letting the operator simulate real-time thermal drift. A reset button enables manual override and system re-authorization.

> **Physical AI Training Module** — Virtual simulation on Wokwi. No physical hardware required.

---

## 🔌 Hardware Bill of Materials (BOM)

| Component | Value / Model | Role |
|---|---|---|
| ESP32-DevKitC-MakerBoard | espressif32 | Central controller, ADC, GPIO |
| Potentiometer | 10 kΩ linear | Temperature sensor proxy (0–100 °C) |
| Pushbutton | N.O. tactile | Manual reset / safety override |
| LED Green | 3 mm, 20 mA | System OK indicator |
| LED Red | 3 mm, 20 mA | Over-temperature / alert indicator |
| Resistors R1, R2 | 1 kΩ | LED current limiting |
| Buzzer | Active 3.3–5 V | Audible alarm (1 kHz tone) |
| Relay Module | 5 V active-HIGH | Load cut-off / safety contactor |
| LED Yellow + R220Ω | Charge simulation | Represents robot motor / electrical load |
| 7-Segment Display | 1-digit, common cathode | Digital state indicator (0/1) |
| Breadboard + Dupont wires | — | Circuit interconnection |

**Estimated total cost:** ~$13 USD

---

## ⚡ System Block Diagram

```
          USB 5V ──► ESP32 VIN
                         │
              ESP32 LDO ─► 3.3 V Rail
               ┌──────────────┬─────────────┐
               │              │             │
         ┌─────▼─────┐  ┌────▼─────┐  ┌────▼──────┐
         │  POT 34   │  │  BTN 4   │  │  REL 27   │
         │  LED_G 12 │  │  LED_R 13│  │  BUZ 14   │
         │  7SEG 18-25│ │          │  │  CHARGE   │
         └────────────┘  └──────────┘  └──────────┘
                         │
                    ┌────▼──────┐
                    │   ESP32   │
                    └───────────┘
```

---

## 🧠 Architecture

### Sensor Task (10 Hz)
- Reads the potentiometer via 12-bit ADC (0–4095 → 0–100 °C)
- Reads the button with software debounce (200 ms)
- Sets a **warning flag** based on the 75 °C threshold
- Implements a **lockout timer** after manual reset (2 seconds of forced NORMAL)

### Output Task (10 Hz)
- Reads the shared warning flag
- On state change, updates all outputs atomically:
  - **Normal:** Green LED ON · Red LED OFF · Buzzer OFF · Relay closes (load ON) · 7-seg shows `1`
  - **Alert:** Green LED OFF · Red LED ON · Buzzer ON @ 1 kHz · Relay opens (load OFF) · 7-seg shows `0`
- Logs temperature to the serial monitor only on significant changes (±1 °C)

### Control Loop with Hysteresis
| Transition | Condition |
|---|---|
| NORMAL → ALERT | `temp ≥ 77,5 °C` (threshold + 2,5 °C) |
| ALERT → NORMAL | `temp ≤ 72,5 °C` (threshold − 2,5 °C) |

This prevents relay chatter when the potentiometer sits near the setpoint.

---

## 🔠 Pin Mapping

| Signal | GPIO | Description |
|---|---|---|
| `POT` | `GPIO34` | Potentiometer signal (ADC1_CH6) |
| `BTN` | `GPIO4` | Pushbutton reset (active-LOW, `INPUT_PULLUP`) |
| `LED_G` | `GPIO12` | Green OK LED |
| `LED_R` | `GPIO13` | Red alert LED |
| `BUZ` | `GPIO14` | Buzzer (1 kHz PWM tone) |
| `REL` | `GPIO27` | Relay control (HIGH = load ON) |
| Segments A–F | `GPIO18, 19, 21, 22, 23, 25` | 7-segment display (common cathode) |

---

## 🚀 Quick Start

### Prerequisites
- [PlatformIO](https://platformio.org/) extension for VS Code
- (Optional) Free [Wokwi](https://wokwi.com) account for simulation

### Build & Run

```bash
# Clone this repository
git clone <repo-url>

# Build firmware
pio run

# Upload to physical ESP32
pio run --target upload

# Upload + open serial monitor
pio run --target upload --target monitor
```

### Wokwi Simulation

1. Open the project in VS Code with PlatformIO installed
2. Press `Ctrl+Alt+B` to build
3. Press `F1` → `Wokwi: Start Simulation`
4. Drag the potentiometer slider to simulate temperature (0–100 °C)
5. Press the button at any time to force a 2-second NORMAL lockout

---

## 🌡️ Temperature Simulation

```
 ┌───────────────────────────────────────────────────────┐
 │ Temperature  │  Pot position  │  ADC raw  │  ESP32    │
 │     0 °C     │      min       │     0     │  NORMAL   │
 │     50 °C    │     center     │    2048   │  NORMAL   │
 │     75 °C    │  threshold     │    3072   │  BORDER   │
 │  ≥ 77,5 °C   │     high       │   ≥ 3119  │  ALERT    │
 │    100 °C    │      max       │    4095   │  ALERT    │
 └───────────────────────────────────────────────────────┘
```

---

## 📡 Serial Monitor Output (115200 baud)

```
=== TEMP SUPERVISION ===
Threshold: 75C

[NORMAL]  Temp : 42C  |  Relais : ON  |  Charge : AUTORISÉE
[NORMAL]  Temp : 51C  |  Relais : ON  |  Charge : AUTORISÉE
[ALERTE]  Temp : 78C  |  Relais : OFF |  Charge : COUPÉE  |  Buzzer : ON
>>> RÉINITIALISATION SYSTÈME <<<
[NORMAL]  Temp : 78C  |  Relais : ON  |  Charge : AUTORISÉE
[NORMAL]  Temp : 68C  |  Relais : ON  |  Charge : AUTORISÉE
```

---

## ⚙️ Configurable Constants

All parameters are defined as `const` in [`src/main.cpp`](src/main.cpp:13) at the top of the file:

```cpp
const int THRESH  = 75;   // °C — Alert threshold
const int DEBOUNCE = 200;  // ms — Button debounce window
const int LOCKOUT  = 2000; // ms — Reset lockout duration
```

---

## 📂 File Structure

```
esp32-wokwi-blink/
├── src/
│   └── main.cpp          # Firmware (sense → verify → decide → actuate → log)
├── diagram.json          # Wokwi circuit schematic
├── wokwi.toml            # Wokwi firmware path configuration
├── platformio.ini        # PlatformIO build environment
├── Documentation_Technique_ESP32_Supervision.md  # Full technical doc (FR)
├── lib/                  # External libraries
├── include/              # Project headers
└── test/                 # Test configs
```

---

## 🧪 Testing

| Test | Scenario | Result |
|---|---|---|
| Cold start | Potentiometer at 0 % | Green LED, 7-seg `1`, load ON ✅ |
| Normal operation | Potentiometer ramped to 50 % | No false trigger ✅ |
| Threshold crossing | Potentiometer to 78 % | State enters ALERT after 77.5 °C ✅ |
| Alert state | Potentiometer held at 90 % | Red LED, buzzer, 7-seg `0`, load OFF ✅ |
| Hysteresis | Returned from 90 % to 74 % | Stays in ALERT — must drop below 72.5 °C ✅ |
| Return to normal | Dropped to 70 % | Returns NORMAL ✅ |
| Button reset during alert | Button pressed at 90 % | 2-second NORMAL lockout ✅ |
| Fast button presses | 5 presses in 1 s | Only first is counted (debounce) ✅ |
| Serial telemetry | Monitoring throughout | All state transitions logged ✅ |

---

## 📖 What This Teaches

- **ADC** (12-bit analog-to-digital conversion on ESP32)
- **GPIO** control — digital inputs with `INPUT_PULLUP`, digital outputs
- **PWM buzzer** driving via Arduino `tone()` / `noTone()`
- **Relay-based load switching** — safety contactor pattern
- **7-segment display** driving (common cathode)
- **Debounced button input** — software debounce with time-window
- **Hysteresis** — dual-threshold state machine to prevent chattering
- **State machine** — clean `sense → verify → decide → actuate → log` loop
- **FreeRTOS tasks** — concurrent sensor reading and output updating

---

## 🔮 Future Improvements

- [ ] Add **Wi-Fi / MQTT** telemetry for remote monitoring
- [ ] Support **multiple thermistors** (motor windings, battery pack, ambient)
- [ ] Add **active cooling** (PWM fan driven by MOSFET)
- [ ] Implement **non-volatile event logging** (SPIFFS / SD card — black box)
- [ ] Make the temperature threshold **configurable at runtime** via serial command or second potentiometer

---

## 📄 License

This project is provided for educational purposes as part of a Physical AI curriculum.

---

> ⚠️ This project uses virtual simulation on Wokwi. No physical hardware is connected — all GPIO activity is simulated in-browser.
