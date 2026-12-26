# ESP32 DevKit V1 Smart Multimeter — Wiring Guide

> [!CAUTION]
> **Safety first — Low-Voltage DC Only!**
> - **NEVER** connect this breadboard multimeter to **AC mains (110 V / 220 V / 240 V)**, wall outlets, or high-energy battery packs.
> - **NEVER** touch a battery or external power supply to the **`Ω+` probe** — doing so can damage the ESP32. Use **`V+`** for voltage and **`Ω+`** only for unpowered resistors, wires, diodes, and LEDs.
> - When powered from a laptop USB port, the ESP32's `COM (GND)` is tied to your laptop's USB ground. For isolated/floating measurements, power the ESP32 from a **USB power bank**.

---

## Components Required
You only need the parts you already have:
- **1 × ESP32 DevKit V1** (30-pin or 38-pin — both have the exact same GPIO numbers used below)
- **Resistors (1/4 W, 1% metal-film recommended for best accuracy, 5% works too):**
  - Voltage divider: **`R1 = 47 kΩ`** (for 0–17.7 V DC) and **`R2 = 10 kΩ`**
    - *Want up to 30 V DC?* Use **`R1 = 100 kΩ`** and **`R2 = 10 kΩ`**, then update `R1` in the phone Settings UI.
  - Resistance / Continuity / Diode (auto-range, recommended):
    - **`R_low = 1 kΩ`** (GPIO 26)
    - **`R_high = 100 kΩ`** (GPIO 27)
    - **`R_prot = 1 kΩ`** (series protection to GPIO 35)
  - *Only have one `10 kΩ` resistor for resistance?* Skip `R_high`, connect `10 kΩ` to `GPIO 26`, and in the phone Settings set **`R_low = 10000`** and **`R_high = 0`**.
- **1 × Buzzer** (active buzzer works out of the box; passive piezo buzzer works too — toggle *Passive piezo buzzer* in Settings)
- **DC Current Shunt (optional, for `DC mA` mode on `GPIO 32`):**
  - **`R_shunt` (1/4 W):** `10 Ω` *(default, 10–120 mA)*, `100 Ω` *(1–30 mA)*, or `1 Ω` *(100–500 mA, 1/2 W recommended)*
  - **`R_prot_I = 10 kΩ`** (series protection from `I+` node to `GPIO 32`)
- **Breadboard + jumper wires** (use 2 long wires as your Red and Black probes)

---

## Pinout Table

| ESP32 DevKit V1 Pin | Function | Connected To |
| :--- | :--- | :--- |
| **`GPIO 34`** *(ADC1_CH6)* | DC Voltage Sense | Midpoint between `R1` and `R2` |
| **`GPIO 35`** *(ADC1_CH7)* | Ω / Cont / Diode / Cap Sense | `Ω+` probe node via **`1 kΩ` (`R_prot`)** |
| **`GPIO 32`** *(ADC1_CH4)* | DC Current (`mA`) Sense | `I+` shunt node via **`10 kΩ` (`R_prot_I`)** |
| **`GPIO 26`** | Low-Range Excitation | `Ω+` probe node via **`1 kΩ` (`R_low`)** |
| **`GPIO 27`** | High-Range Excitation *(optional)* | `Ω+` probe node via **`100 kΩ` (`R_high`)** |
| **`GPIO 25`** | Continuity Buzzer | Buzzer **`(+)`** leg |
| **`GND`** | Common Ground / Black Probe | `COM` probe, `R2` bottom leg, Buzzer **`(-)`** leg |
| **`GPIO 2`** *(onboard)* | Status / Continuity LED | Built into the DevKit V1 board (no wire needed) |

> Why **GPIO 34 & 35**? When Wi-Fi AP is enabled on an ESP32, **ADC2 pins do not work**. `GPIO 34` and `GPIO 35` are input-only **ADC1** pins, so they read cleanly while serving the phone dashboard.

---

## Breadboard Wiring Diagram

### 1. DC Voltage Probe (`V+` — max 17.7 V with 47 kΩ / 10 kΩ)
```text
 [V+ Red Probe] ----[ R1: 47 kΩ ]----+----[ R2: 10 kΩ ]---- GND
                                     |
                                  GPIO 34
```

### 2. Resistance / Continuity / Diode Probe (`Ω+` — UNPOWERED parts only!)
```text
 GPIO 26 ----[ R_low:  1 kΩ   ]----+
                                   |
 GPIO 27 ----[ R_high: 100 kΩ ]----+----[ Ω+ Red Probe ]
                                   |
 GPIO 35 ----[ R_prot: 1 kΩ   ]----+
```
*(In single-resistor mode, leave GPIO 27 unconnected and put a `10 kΩ` resistor on GPIO 26.)*

### 3. DC Current Shunt Probe (`I+` — Low-Side SERIES Only!)
```text
 Battery (+) ----> [ LOAD / LED ] ----> [I+ Probe] ----+----[ R_shunt: 10 Ω ]---- GND (COM -> Battery -)
                                                       |
                                                [ R_prot_I: 10 kΩ ]
                                                       |
                                                    GPIO 32
```

| Shunt Resistor (`R_shunt`) | Usable DC Range | Safe Thermal Max (1/4 W) | Best For |
| :--- | :--- | :--- | :--- |
| **`100 Ω`** | `1 – 30 mA` | `~30.5 mA` *(ADC limited)* | LEDs, small sensors, IC bias |
| **`10 Ω`** *(default)* | `10 – 120 mA` | `~158 mA` | ESP/Arduino, relays, small loads |
| **`1 Ω`** *(1/2 W rec.)* | `100 – 500 mA` | `~500 mA` *(1/4 W)* | Motors, fans, USB chargers |

> [!CAUTION]
> **NEVER connect `I+` and `COM` directly across a battery's `+` and `-` terminals!** Always break the circuit on the **GND (low) side** and put the shunt **in series** with the load.

### 4. Buzzer & Common Ground (`COM`)
```text
 GPIO 25 ----(+) [ Buzzer ] (-)---- GND

 [COM Black Probe] ---------------- GND
```

---

## Resistor Value Alternatives (Use What You Have!)
You don't need the exact default values — just plug whatever resistors you own into the **⚙ Settings** menu on your phone!

| Goal | `R1` (top) | `R2` (bottom) | Safe Max DC Voltage |
| :--- | :--- | :--- | :--- |
| Li-ion / 5 V / 9 V / 12 V *(default)* | `47 kΩ` | `10 kΩ` | **~17.7 V** |
| Up to 24 V / 30 V | `100 kΩ` | `10 kΩ` | **~34.1 V** |
| Low voltage (0–6 V, higher resolution) | `10 kΩ` | `10 kΩ` | **~6.2 V** |
| If you only have `10 kΩ` and `22 kΩ` | `22 kΩ` | `10 kΩ` | **~9.9 V** |

*Formula for max safe DC voltage:*
$$V_{max} = 3.1 \times \frac{R_1 + R_2}{R_2}$$

---

## Quick Troubleshooting
- **Phone shows `0.00 V` when probing a battery:** Check that `COM` (black probe) is connected to the battery `(-)` and `V+` (red probe) is connected to `(+)`. Reversed polarity reads `0.00 V` on this single-ended ADC circuit.
- **Buzzer makes a faint click instead of a loud beep:** You probably have a **passive piezo buzzer**. Open **⚙ Settings**, check **Passive piezo buzzer**, tap **Save Settings**, then tap **Test Buzzer**.
- **Continuity/Ω shows `15–40 Ω` when probes touch directly:** That is jumper-wire resistance + ESP32 GPIO output impedance. In `OHM` or `CONT` mode, hold the two probes firmly together and tap **`ZERO`** on your phone!
- **Reading fluctuates wildly with nothing connected in `V⎓`:** Verify `R2` is firmly seated between `GPIO 34` and `GND`.
