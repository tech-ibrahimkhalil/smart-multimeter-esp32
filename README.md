# ESP32 Smart Multimeter (Phone Web UI)

A DIY, UT33D+-inspired **smart digital multimeter** powered by an **ESP32 DevKit V1** using only resistors, a buzzer, a breadboard, and jumper wires. No external sensors, no internet, and no app installation required — your phone connects directly to the ESP32's Wi-Fi hotspot and opens the live multimeter dashboard in any browser.

## Features
- **DC Voltage (`V⎓` — `2V` / `18V` / `AUTO V`):** Precision resistor divider (`0–17.7 V` default with `47 kΩ / 10 kΩ`; up to `34.1 V` with `100 kΩ / 10 kΩ`).
- **Diode / LED Forward Voltage (`→| 3.2V`):** Safely tests standard diodes (~0.6 V) and LEDs (~1.8–3.0 V) using ~3 mA excitation.
- **Continuity (`•))) 50Ω`):** Instant hardware buzzer + onboard LED + optional **Phone Beep** (Web Audio API) with configurable Ω threshold.
- **Resistance (`200Ω` / `2k` / `200k` / `1M AUTO`):** Manual and auto-ranging between `R_low` (`1 kΩ`) and `R_high` (`100 kΩ`) to accurately measure from a few ohms up to ~1 MΩ (also supports single-resistor mode).
- **Smart Phone UI (`web_ui.h`):**
  - 10-position rated rotary dial + quick-category pills + live ratings strip
  - **HOLD**, **ZERO** (lead resistance nulling), **MIN / MAX**, and collapsible **live sparkline graph**
  - Glowing **probe jack guide** with real max voltage ratings under each jack
  - In-browser **Calibration & Settings** modal saved permanently in ESP32 flash (`Preferences`/NVS)
- **Zero External Libraries:** Uses only built-in Arduino-ESP32 libraries (`WiFi.h`, `WebServer.h`, `DNSServer.h`, `Preferences.h`). Compatible with Arduino-ESP32 v2.x, v3.x, and 4.0.0.
- **PWA + Native Android App:** Install directly from Chrome (`/manifest.json` + `/icon.svg`) or build the native Kotlin APK with built-in Wi-Fi connect and vibration via [android/README.md](android/README.md).

---

## Measurement Ratings (Real Hardware Limits)

Every range printed on the dial works on your **ESP32 DevKit V1 + resistors + buzzer** circuit (no fake `600V` / `10A` markings):

| Dial Position | Function | Range / Rating | Resolution | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **`2V`** | DC Voltage (Low) | `0.000 – 2.000 V` | `0.001 V` | Shows `OL` if `> 2.05 V` |
| **`18V`** *(or `34V`)* | DC Voltage (Max) | `0.00 – 17.7 V` *(default `47k/10k`)* | `0.01 V` | Swap `R1 = 100kΩ` for `0–34.1 V` |
| **`AUTO V`** | DC Voltage (Auto) | `0.000 – 17.7 V` | `0.001 / 0.01 V` | 3 decimals `< 2 V`, 2 decimals `≥ 2 V` |
| **`→| 3.2V`** | Diode / LED Test | `0.00 – 3.20 V @ ~3 mA` | `0.01 V` | Unpowered parts only; `OL` if reverse/open |
| **`•))) 50Ω`** | Continuity Buzzer | Beep when `≤ 50 Ω` | `1 Ω` | Threshold adjustable in **⚙ Settings** |
| **`200Ω`** | Resistance (Low) | `0.0 – 200.0 Ω` | `0.1 Ω` | Shows `OL` if `> 210 Ω`; tap **ZERO** first |
| **`2k`** | Resistance (Mid-Low) | `0.000 – 2.000 kΩ` | `0.001 kΩ` | Uses `R_low` (`1 kΩ`); `OL` if `> 2.1 kΩ` |
| **`200k`** | Resistance (Mid-High) | `0 – 200.0 kΩ` | `0.1 Ω – 0.1 kΩ` | Auto `R_low`/`R_high`; `OL` if `> 210 kΩ` |
| **`1M AUTO`** | Resistance (Auto) | `0 Ω – 1.00 MΩ` | Auto | Auto-ranges `R_low` ↔ `R_high` |

> **Not supported on resistors-only hardware:** AC Voltage / mains (`110V/220V`), DC/AC Current (`A` / `mA` — requires an **INA219/INA226** module), Capacitance, and NCV.

---

## Project Structure
```text
MultimeterProject/
├── README.md                                  # Project overview, ratings & setup
├── .gitignore                                 # Ignore Gradle/Arduino/OS build artifacts
├── .github/
│   └── workflows/
│       └── build-apk.yml                      # Auto-builds ESP32-Multimeter.apk on GitHub Actions
├── firmware/
│   └── ESP32_Multimeter/                      # Arduino IDE sketch folder
│       ├── ESP32_Multimeter.ino               # Main firmware, measurement engine, HTTP/DNS server
│       ├── config.h                           # Pinout, Wi-Fi AP defaults, NVS config struct
│       └── web_ui.h                           # Self-contained offline UT33D+-style PWA Web UI
├── android/                                   # Native Kotlin Android APK project
│   ├── README.md                              # GitHub Actions & Android Studio build guide
│   ├── build.gradle.kts
│   ├── gradle.properties
│   ├── settings.gradle.kts
│   └── app/                                   # MainActivity.kt, layouts, icons, bundled index.html
└── docs/
    ├── ESP32_Smart_Multimeter_Documentation.pdf  # 5-page visual UI & engineering PDF
    ├── wiring_and_ratings_guide.html             # Interactive offline wiring & calculator guide
    └── WIRING.md                                 # Text breadboard wiring diagram & resistor guide
```

### Quick Links
- **5-Page Visual PDF:** [docs/ESP32_Smart_Multimeter_Documentation.pdf](docs/ESP32_Smart_Multimeter_Documentation.pdf)
- **Interactive Offline Wiring & Ratings Guide:** [docs/wiring_and_ratings_guide.html](docs/wiring_and_ratings_guide.html)
- **Text Wiring Guide:** [docs/WIRING.md](docs/WIRING.md)
- **ESP32 Firmware Sketch:** [firmware/ESP32_Multimeter/ESP32_Multimeter.ino](firmware/ESP32_Multimeter/ESP32_Multimeter.ino)
- **Android APK Build Guide:** [android/README.md](android/README.md)

---

## Setup & Upload (Arduino IDE)

1. **Wire the breadboard** following [docs/WIRING.md](docs/WIRING.md) (or open [docs/wiring_and_ratings_guide.html](docs/wiring_and_ratings_guide.html)).
2. **Open `firmware/ESP32_Multimeter/ESP32_Multimeter.ino`** in Arduino IDE.
   - Make sure `config.h` and `web_ui.h` stay inside `firmware/ESP32_Multimeter/` (they appear as tabs automatically).
3. **Install the ESP32 Board Package** (if not installed yet):
   - *File → Preferences* → add to *Additional Boards Manager URLs*:
     `https://espressif.github.io/arduino-esp32-package/package_esp32_index.json`
     *(or `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`)*
   - *Tools → Board → Boards Manager* → search **esp32** by Espressif Systems → Install.
4. **Select Board & Port:**
   - Board: **`DOIT ESP32 DEVKIT V1`** (or `ESP32 Dev Module`)
   - Port: your ESP32's COM port
5. **Click Upload** (if stuck on `Connecting...`, hold the **BOOT** button on the ESP32 until upload starts).
   - Once booted, the onboard blue LED flashes **3 times**.

---

## Using the Phone Dashboard

1. On your phone, open Wi-Fi settings and connect to:
   - **Network:** `ESP32-Multimeter`
   - **Password:** `12345678`
   *(If your phone warns "No internet connection", choose **Keep connected**.)*
2. Most phones will auto-open the dashboard via captive portal. If not, open Chrome/Safari and go to:
   - **`http://192.168.4.1`**
3. Tap the rotary dial (or quick-mode pills) to switch between `OFF`, `V⎓`, `•)))`, `Ω`, and `→|`.

---

## Calibration Guide (for Best Accuracy)

Because breadboard resistors and the ESP32's internal 3.3 V regulator vary slightly:

1. **DC Voltage Calibration:**
   - Measure a known source (like a regulated 5 V USB rail or a battery checked with a real multimeter).
   - Open **⚙ Settings** on the phone.
   - Confirm **`R1`** and **`R2`** match the resistors on your breadboard.
   - Adjust **`Voltage Cal Multiplier`**:
     $$\text{new voltCal} = \text{current voltCal} \times \frac{\text{true voltage}}{\text{shown voltage}}$$
   - Tap **Save Settings**.

2. **Resistance & Continuity Zeroing:**
   - Switch to **`OHM`** or **`CONT`** mode.
   - Firmly touch the **`Ω+`** and **`COM`** probe tips together.
   - Tap **`ZERO`** — this subtracts jumper wire resistance and saves it to flash.

3. **Vdd Calibration (Optional):**
   - If resistor readings are slightly off across all ranges, tweak **`GPIO High Vdd (mV)`** (typically `3200–3320 mV`) in **⚙ Settings** against a known resistor (e.g., `10 kΩ`).

---

## Safety Reminder
This is a **low-voltage DC hobby instrument**. **Do not** use it on AC mains (`110 V / 220 V`), high-current supplies, or unisolated inductive loads.
