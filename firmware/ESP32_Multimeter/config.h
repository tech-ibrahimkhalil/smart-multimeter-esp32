#pragma once

#include <Arduino.h>

// ============================================================
// Wi-Fi Access Point Configuration
// Connect your phone to this Wi-Fi network, then open:
//   http://192.168.4.1
// ============================================================
static const char* AP_SSID = "ESP32-Multimeter";
static const char* AP_PASS = "12345678"; // Minimum 8 characters
static const uint16_t HTTP_PORT = 80;
static const uint16_t DNS_PORT = 53;

// ============================================================
// Hardware Pinout (ESP32 DevKit V1 — 30-pin & 38-pin safe)
// IMPORTANT: All analog reads use ADC1 (GPIO 32-39) because
// ADC2 cannot be used while Wi-Fi is active.
// ============================================================
static const int PIN_ADC_VOLT = 34;  // ADC1_CH6 (input-only): V+ divider midpoint
static const int PIN_ADC_OHM  = 35;  // ADC1_CH7 (input-only): Ohm+ node via 1k protection
static const int PIN_ADC_CURR = 32;  // ADC1_CH4: Low-side shunt I+ via 10k protection
static const int PIN_OHM_LOW  = 26;  // Low-range Ohm / Continuity / Diode excitation (R_low)
static const int PIN_OHM_HIGH = 27;  // High-range Ohm excitation (R_high, optional)
static const int PIN_BUZZER   = 25;  // Buzzer (+) leg; (-) leg to GND
static const int PIN_LED      = 2;   // Onboard blue LED on ESP32 DevKit V1

// ============================================================
// Sampling & Timing Defaults
// ============================================================
static const int ADC_SAMPLES          = 48;
static const uint32_t ADC_DELAY_US    = 150;
static const uint32_t CONT_POLL_MS    = 50;
static const float VOLT_NOISE_FLOOR_MV = 15.0f;
static const float VOLT_OVERLOAD_MV   = 3050.0f;
static const float CURR_NOISE_FLOOR_MV = 20.0f;
static const float CURR_OVERLOAD_MV   = 3050.0f;
static const float SHUNT_MAX_WATT     = 0.25f;
static const float OHM_OPEN_MARGIN_MV = 90.0f;
static const float CONT_OPEN_MARGIN_MV = 120.0f;
static const float ADC_SAT_MV         = 3090.0f; // Open-circuit ceiling for ADC_11db on ESP32-D0WD-V3 (~3129 mV measured)
static const float OHM_AUTORANGE_RATIO = 0.88f; // Switch to R_high when mv > 88% of Vdd
static const float MAX_ZERO_OFFSET_OHM = 200.0f;

// Capacitance RC charge-time constants (1 - 1/e = 0.63212)
static const float CAP_TARGET_RATIO            = 0.63212f;
static const uint32_t CAP_DISCHARGE_TIMEOUT_MS = 800;
static const uint32_t CAP_HIGH_TIMEOUT_MS      = 260;
static const uint32_t CAP_LOW_TIMEOUT_MS       = 2600;
static const uint32_t CAP_POLL_INTERVAL_MS     = 900;

// ============================================================
// Multimeter Modes (12-Position Rated Rotary Dial)
// Every printed range works on ESP32 DevKit V1 + resistors + buzzer.
// ============================================================
enum MeterMode : uint8_t {
  MODE_OFF      = 0,  // Off
  MODE_DCV_2V   = 1,  // DC Voltage 2V range (0.000 - 2.000 V, OL > 2.05 V)
  MODE_DCV_20V  = 2,  // DC Voltage MAX/20V range (0.00 - maxV, default 17.7 V)
  MODE_DCV_AUTO = 3,  // Auto DC Voltage (3 decimals < 2V, 2 decimals >= 2V)
  MODE_DIODE    = 4,  // Diode / LED forward drop (0.00 - 3.20 V @ ~3 mA)
  MODE_CONT     = 5,  // Continuity buzzer (<= continuityThreshOhm)
  MODE_OHM_200  = 6,  // Resistance 200 Ohm range (OL > 210 Ohm)
  MODE_OHM_2K   = 7,  // Resistance 2 kOhm range (OL > 2100 Ohm)
  MODE_OHM_200K = 8,  // Resistance 200 kOhm range (OL > 210 kOhm)
  MODE_OHM_AUTO = 9,  // Auto Resistance (0 Ohm - 1.00 MOhm)
  MODE_CAP      = 10, // Auto Capacitance via RC charge-time (nF / uF)
  MODE_DC_MA    = 11  // Low-side resistor-shunt DC Current (mA) on GPIO 32
};

// ============================================================
// Persistent Calibration & Hardware Configuration (stored in NVS)
// ============================================================
struct MeterConfig {
  float r1Ohm               = 47000.0f;  // Top resistor of voltage divider (V+ -> GPIO 34)
  float r2Ohm               = 10000.0f;  // Bottom resistor of voltage divider (GPIO 34 -> GND)
  float voltCal             = 1.000f;    // Fine-tune multiplier for DC Voltage
  float rLowOhm             = 1000.0f;   // Excitation resistor on GPIO 26 (or single R_ref)
  float rHighOhm            = 100000.0f; // Excitation resistor on GPIO 27 (0 = single-resistor mode)
  float gpioOutOhm          = 35.0f;     // ESP32 GPIO internal drive resistance estimate
  float vddMv               = 3280.0f;   // Measured GPIO HIGH voltage in mV
  float ohmZeroOffset       = 0.0f;      // Lead resistance offset subtracted in Ohm/Cont modes
  float continuityThreshOhm = 50.0f;     // Beep when resistance <= this value
  float rShuntOhm           = 10.0f;     // Low-side current shunt resistor (I+ -> GND)
  float currCal             = 1.000f;    // Fine-tune multiplier for DC Current (mA)
  float currZeroOffsetMa    = 0.0f;      // Zero offset subtracted in DC mA mode
  bool  buzzerPassive       = false;     // false = active buzzer, true = passive piezo (tone)
  uint16_t buzzerFreqHz     = 2700;      // Tone frequency for passive piezo buzzer
};

// ============================================================
// Measurement Result Structure
// ============================================================
struct Measurement {
  MeterMode mode     = MODE_OFF;
  float value        = 0.0f;
  char unit[8]       = "";
  char display[16]   = "---";
  float rawMv        = 0.0f;
  char range[24]     = "OFF";
  bool overload      = false;
  bool beeping       = false;
  char activeJack[8] = "NONE"; // "NONE", "V", "OHM", or "MA"
  float maxV         = 0.0f;
  float maxMa        = 0.0f;
  float shuntMw      = 0.0f;
};
