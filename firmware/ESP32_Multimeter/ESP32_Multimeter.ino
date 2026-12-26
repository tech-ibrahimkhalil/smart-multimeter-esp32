#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

#include "config.h"
#include "web_ui.h"

// ============================================================
// Global Objects & State
// ============================================================
WebServer server(HTTP_PORT);
DNSServer dnsServer;
Preferences prefs;

MeterConfig cfg;
MeterMode currentMode = MODE_OFF;
Measurement lastMeas;

bool buzzerActive = false;
uint32_t lastContPollMs = 0;
uint32_t lastCapMs = 0;
Measurement lastCapMeas;

// ============================================================
// NVS Persistence (Load / Save / Reset)
// ============================================================
void loadConfig() {
  prefs.begin("dmm", true);
  cfg.r1Ohm               = prefs.getFloat("r1", cfg.r1Ohm);
  cfg.r2Ohm               = prefs.getFloat("r2", cfg.r2Ohm);
  cfg.voltCal             = prefs.getFloat("vcal", cfg.voltCal);
  cfg.rLowOhm             = prefs.getFloat("rlow", cfg.rLowOhm);
  cfg.rHighOhm            = prefs.getFloat("rhigh", cfg.rHighOhm);
  cfg.gpioOutOhm          = prefs.getFloat("rgpio", cfg.gpioOutOhm);
  cfg.vddMv               = prefs.getFloat("vdd", cfg.vddMv);
  cfg.ohmZeroOffset       = prefs.getFloat("zoff", cfg.ohmZeroOffset);
  cfg.continuityThreshOhm = prefs.getFloat("cth", cfg.continuityThreshOhm);
  cfg.rShuntOhm           = prefs.getFloat("rshunt", cfg.rShuntOhm);
  cfg.currCal             = prefs.getFloat("ical", cfg.currCal);
  cfg.currZeroOffsetMa    = prefs.getFloat("izoff", cfg.currZeroOffsetMa);
  cfg.buzzerPassive       = prefs.getBool("pass", cfg.buzzerPassive);
  cfg.buzzerFreqHz        = prefs.getUShort("freq", cfg.buzzerFreqHz);
  prefs.end();
}

void saveConfig() {
  prefs.begin("dmm", false);
  prefs.putFloat("r1", cfg.r1Ohm);
  prefs.putFloat("r2", cfg.r2Ohm);
  prefs.putFloat("vcal", cfg.voltCal);
  prefs.putFloat("rlow", cfg.rLowOhm);
  prefs.putFloat("rhigh", cfg.rHighOhm);
  prefs.putFloat("rgpio", cfg.gpioOutOhm);
  prefs.putFloat("vdd", cfg.vddMv);
  prefs.putFloat("zoff", cfg.ohmZeroOffset);
  prefs.putFloat("cth", cfg.continuityThreshOhm);
  prefs.putFloat("rshunt", cfg.rShuntOhm);
  prefs.putFloat("ical", cfg.currCal);
  prefs.putFloat("izoff", cfg.currZeroOffsetMa);
  prefs.putBool("pass", cfg.buzzerPassive);
  prefs.putUShort("freq", cfg.buzzerFreqHz);
  prefs.end();
}

void resetConfig() {
  MeterConfig defaults;
  cfg = defaults;
  saveConfig();
}

// ============================================================
// Hardware Helpers (Buzzer, LED, Excitation, Trimmed ADC)
// ============================================================
void setBuzzer(bool on) {
  if (on == buzzerActive) return;
  buzzerActive = on;

  if (cfg.buzzerPassive) {
    if (on) {
      tone(PIN_BUZZER, cfg.buzzerFreqHz);
    } else {
      noTone(PIN_BUZZER);
      pinMode(PIN_BUZZER, OUTPUT);
      digitalWrite(PIN_BUZZER, LOW);
    }
  } else {
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
  }
  digitalWrite(PIN_LED, on ? HIGH : LOW);
}

// 0 = idle (both Hi-Z), 1 = low-range (GPIO 26 HIGH), 2 = high-range (GPIO 27 HIGH)
void setExcitation(int rangeMode) {
  if (rangeMode == 1) {
    pinMode(PIN_OHM_HIGH, INPUT);
    pinMode(PIN_OHM_LOW, OUTPUT);
    digitalWrite(PIN_OHM_LOW, HIGH);
    delay(3);
  } else if (rangeMode == 2) {
    pinMode(PIN_OHM_LOW, INPUT);
    pinMode(PIN_OHM_HIGH, OUTPUT);
    digitalWrite(PIN_OHM_HIGH, HIGH);
    delay(5);
  } else {
    pinMode(PIN_OHM_LOW, INPUT);
    pinMode(PIN_OHM_HIGH, INPUT);
  }
}

// Take N readings in mV, sort them, and average the middle 50% (trimmed mean)
// to reject Wi-Fi RF spikes and breadboard noise.
float readAdcMilliVolts(int pin, int samples = ADC_SAMPLES) {
  if (samples < 8) samples = 8;
  if (samples > 64) samples = 64;

  uint16_t buf[64];
  for (int i = 0; i < samples; i++) {
    buf[i] = analogReadMilliVolts(pin);
    delayMicroseconds(ADC_DELAY_US);
  }

  // Insertion sort (very fast for <= 64 samples)
  for (int i = 1; i < samples; i++) {
    uint16_t key = buf[i];
    int j = i - 1;
    while (j >= 0 && buf[j] > key) {
      buf[j + 1] = buf[j];
      j--;
    }
    buf[j + 1] = key;
  }

  int start = samples / 4;
  int end = samples - start;
  uint32_t sum = 0;
  for (int i = start; i < end; i++) {
    sum += buf[i];
  }
  return (float)sum / (float)(end - start);
}

// Format resistance automatically across Ohm, kOhm, MOhm
void formatResistance(float ohms, char* outDisplay, size_t dispLen, char* outUnit, size_t unitLen) {
  if (ohms < 100.0f) {
    snprintf(outDisplay, dispLen, "%.1f", ohms);
    snprintf(outUnit, unitLen, "\xCE\xA9"); // Ω (UTF-8)
  } else if (ohms < 1000.0f) {
    snprintf(outDisplay, dispLen, "%.0f", ohms);
    snprintf(outUnit, unitLen, "\xCE\xA9");
  } else if (ohms < 10000.0f) {
    snprintf(outDisplay, dispLen, "%.2f", ohms / 1000.0f);
    snprintf(outUnit, unitLen, "k\xCE\xA9");
  } else if (ohms < 1000000.0f) {
    snprintf(outDisplay, dispLen, "%.1f", ohms / 1000.0f);
    snprintf(outUnit, unitLen, "k\xCE\xA9");
  } else {
    snprintf(outDisplay, dispLen, "%.2f", ohms / 1000000.0f);
    snprintf(outUnit, unitLen, "M\xCE\xA9");
  }
}

// Format capacitance automatically across nF and uF
void formatCapacitance(float capUf, char* outDisplay, size_t dispLen, char* outUnit, size_t unitLen) {
  if (capUf < 1.0f) {
    float nf = capUf * 1000.0f;
    snprintf(outDisplay, dispLen, "%.1f", nf);
    snprintf(outUnit, unitLen, "nF");
  } else if (capUf < 10.0f) {
    snprintf(outDisplay, dispLen, "%.2f", capUf);
    snprintf(outUnit, unitLen, "\xC2\xB5""F"); // µF (UTF-8)
  } else if (capUf < 1000.0f) {
    snprintf(outDisplay, dispLen, "%.1f", capUf);
    snprintf(outUnit, unitLen, "\xC2\xB5""F");
  } else {
    snprintf(outDisplay, dispLen, "%.0f", capUf);
    snprintf(outUnit, unitLen, "\xC2\xB5""F");
  }
}

// Discharge capacitor on Ohm+ node through R_low (D26 LOW)
bool dischargeCap() {
  pinMode(PIN_OHM_HIGH, INPUT);
  pinMode(PIN_OHM_LOW, OUTPUT);
  digitalWrite(PIN_OHM_LOW, LOW);
  uint32_t t0 = millis();
  while ((millis() - t0) < CAP_DISCHARGE_TIMEOUT_MS) {
    if (analogReadMilliVolts(PIN_ADC_OHM) < 40) {
      delay(15);
      return true;
    }
    yield();
  }
  return false;
}

// Charge capacitor to 63.2% of Vdd (1 * tau = R * C) and return elapsed microseconds (0 on timeout)
uint32_t chargeTimeUs(int rangeMode, uint32_t timeoutMs) {
  float targetMv = cfg.vddMv * CAP_TARGET_RATIO;
  uint32_t timeoutUs = timeoutMs * 1000UL;
  if (rangeMode == 2) {
    pinMode(PIN_OHM_LOW, INPUT);
    pinMode(PIN_OHM_HIGH, OUTPUT);
    digitalWrite(PIN_OHM_HIGH, HIGH);
  } else {
    pinMode(PIN_OHM_HIGH, INPUT);
    pinMode(PIN_OHM_LOW, OUTPUT);
    digitalWrite(PIN_OHM_LOW, HIGH);
  }
  uint32_t startUs = micros();
  uint32_t loops = 0;
  while (true) {
    uint32_t elapsed = micros() - startUs;
    if (analogReadMilliVolts(PIN_ADC_OHM) >= targetMv) {
      return elapsed;
    }
    if (elapsed >= timeoutUs) {
      return 0;
    }
    if ((++loops & 0x3F) == 0) {
      yield();
    }
  }
}

// Auto-ranging RC capacitance meter using existing R_high (100k) and R_low (1k)
void measureCapacitance(Measurement& m) {
  setBuzzer(false);
  strcpy(m.activeJack, "OHM");
  m.rawMv = 0.0f;

  if (!dischargeCap()) {
    setExcitation(0);
    m.overload = true;
    strcpy(m.display, "DISCH");
    strcpy(m.unit, "");
    strcpy(m.range, "CAP (DISCHARGE!)");
    return;
  }

  float capUf = 0.0f;
  bool ok = false;

  if (cfg.rHighOhm > 100.0f) {
    uint32_t dtHigh = chargeTimeUs(2, CAP_HIGH_TIMEOUT_MS);
    if (dtHigh > 0) {
      if (dtHigh < 120) {
        // Stray capacitance / open probes (< ~1.2 nF)
        m.value = 0.0f;
        m.overload = false;
        strcpy(m.display, "0.0");
        strcpy(m.unit, "nF");
        strcpy(m.range, "CAP AUTO (OPEN)");
        dischargeCap();
        setExcitation(0);
        return;
      }
      capUf = (float)dtHigh / (cfg.rHighOhm + cfg.gpioOutOhm);
      strcpy(m.range, "CAP AUTO (nF/HI)");
      ok = true;
    }
  }

  if (!ok) {
    if (!dischargeCap()) {
      setExcitation(0);
      m.overload = true;
      strcpy(m.display, "DISCH");
      strcpy(m.unit, "");
      strcpy(m.range, "CAP (DISCHARGE!)");
      return;
    }
    uint32_t dtLow = chargeTimeUs(1, CAP_LOW_TIMEOUT_MS);
    if (dtLow == 0) {
      m.overload = true;
      strcpy(m.display, "OL");
      strcpy(m.unit, "");
      strcpy(m.range, "CAP (>2500\xC2\xB5""F)");
    } else {
      capUf = (float)dtLow / (cfg.rLowOhm + cfg.gpioOutOhm);
      strcpy(m.range, "CAP AUTO (\xC2\xB5""F/LO)");
      ok = true;
    }
  }

  if (ok) {
    m.value = capUf;
    m.overload = false;
    formatCapacitance(capUf, m.display, sizeof(m.display), m.unit, sizeof(m.unit));
    m.rawMv = cfg.vddMv * CAP_TARGET_RATIO;
  }

  // Always discharge safely after reading and return excitation pins to Hi-Z
  pinMode(PIN_OHM_HIGH, INPUT);
  pinMode(PIN_OHM_LOW, OUTPUT);
  digitalWrite(PIN_OHM_LOW, LOW);
  delay(15);
  setExcitation(0);
}

// ============================================================
// Measurement Engine (12 Rated Modes)
// ============================================================
Measurement takeMeasurement() {
  Measurement m;
  m.mode = currentMode;

  float dividerRatio = (cfg.r1Ohm + cfg.r2Ohm) / cfg.r2Ohm;
  m.maxV = 3.10f * dividerRatio;

  float safeShunt = (cfg.rShuntOhm < 0.1f) ? 0.1f : cfg.rShuntOhm;
  float maxMaTherm = sqrtf(SHUNT_MAX_WATT / safeShunt) * 1000.0f;
  float maxMaAdc = CURR_OVERLOAD_MV / safeShunt;
  m.maxMa = (maxMaTherm < maxMaAdc) ? maxMaTherm : maxMaAdc;

  switch (currentMode) {
    case MODE_OFF: {
      setExcitation(0);
      setBuzzer(false);
      strcpy(m.display, "---");
      strcpy(m.unit, "");
      strcpy(m.range, "OFF");
      strcpy(m.activeJack, "NONE");
      break;
    }

    case MODE_DCV_2V:
    case MODE_DCV_20V:
    case MODE_DCV_AUTO: {
      setExcitation(0);
      setBuzzer(false);
      float mv = readAdcMilliVolts(PIN_ADC_VOLT);
      m.rawMv = mv;
      strcpy(m.activeJack, "V");

      if (mv < VOLT_NOISE_FLOOR_MV) {
        mv = 0.0f;
      }
      float volts = (mv / 1000.0f) * dividerRatio * cfg.voltCal;
      m.value = volts;

      if (currentMode == MODE_DCV_2V) {
        strcpy(m.range, "2V DC");
        if (volts > 2.05f || mv >= VOLT_OVERLOAD_MV) {
          m.overload = true;
          strcpy(m.display, "OL");
          strcpy(m.unit, "");
        } else {
          snprintf(m.display, sizeof(m.display), "%.3f", volts);
          strcpy(m.unit, "V");
        }
      } else if (currentMode == MODE_DCV_20V) {
        snprintf(m.range, sizeof(m.range), "0-%.1f V DC", m.maxV);
        if (mv >= VOLT_OVERLOAD_MV) {
          m.overload = true;
          strcpy(m.display, "OL");
          strcpy(m.unit, "");
        } else {
          snprintf(m.display, sizeof(m.display), "%.2f", volts);
          strcpy(m.unit, "V");
        }
      } else {
        snprintf(m.range, sizeof(m.range), "AUTO DCV (0-%.1fV)", m.maxV);
        if (mv >= VOLT_OVERLOAD_MV) {
          m.overload = true;
          strcpy(m.display, "OL");
          strcpy(m.unit, "");
        } else if (volts < 2.0f) {
          snprintf(m.display, sizeof(m.display), "%.3f", volts);
          strcpy(m.unit, "V");
        } else {
          snprintf(m.display, sizeof(m.display), "%.2f", volts);
          strcpy(m.unit, "V");
        }
      }
      break;
    }

    case MODE_DIODE: {
      setBuzzer(false);
      setExcitation(1);
      float mv = readAdcMilliVolts(PIN_ADC_OHM);
      m.rawMv = mv;
      strcpy(m.activeJack, "OHM");
      strcpy(m.range, "DIODE 0-3.2V");

      if (mv >= (cfg.vddMv - CONT_OPEN_MARGIN_MV) || mv >= ADC_SAT_MV) {
        m.overload = true;
        strcpy(m.display, "OL");
        strcpy(m.unit, "");
      } else {
        float vf = mv / 1000.0f;
        if (vf < 0.01f) vf = 0.0f;
        m.value = vf;
        snprintf(m.display, sizeof(m.display), "%.2f", vf);
        strcpy(m.unit, "V");
      }
      break;
    }

    case MODE_CONT: {
      setExcitation(1);
      float mv = readAdcMilliVolts(PIN_ADC_OHM);
      m.rawMv = mv;
      strcpy(m.activeJack, "OHM");
      snprintf(m.range, sizeof(m.range), "CONT <= %.0f\xCE\xA9", cfg.continuityThreshOhm);

      if (mv >= (cfg.vddMv - CONT_OPEN_MARGIN_MV) || mv >= ADC_SAT_MV) {
        m.overload = true;
        m.beeping = false;
        setBuzzer(false);
        strcpy(m.display, "OL");
        strcpy(m.unit, "");
      } else {
        float rEff = (cfg.rLowOhm + cfg.gpioOutOhm) * (mv / (cfg.vddMv - mv)) - cfg.ohmZeroOffset;
        if (rEff < 0.0f) rEff = 0.0f;
        m.value = rEff;
        bool isShort = (rEff <= cfg.continuityThreshOhm);
        m.beeping = isShort;
        setBuzzer(isShort);

        if (rEff < 1000.0f) {
          snprintf(m.display, sizeof(m.display), "%03d", (int)(rEff + 0.5f));
          strcpy(m.unit, "\xCE\xA9");
        } else {
          formatResistance(rEff, m.display, sizeof(m.display), m.unit, sizeof(m.unit));
        }
      }
      break;
    }

    case MODE_OHM_200:
    case MODE_OHM_2K: {
      setBuzzer(false);
      strcpy(m.activeJack, "OHM");

      setExcitation(1);
      float mv = readAdcMilliVolts(PIN_ADC_OHM);
      float rRef = cfg.rLowOhm + cfg.gpioOutOhm;
      m.rawMv = mv;

      if (mv >= (cfg.vddMv - OHM_OPEN_MARGIN_MV) || mv >= ADC_SAT_MV) {
        m.overload = true;
        strcpy(m.display, "OL");
        strcpy(m.unit, "");
        strcpy(m.range, (currentMode == MODE_OHM_200) ? "200\xCE\xA9 RANGE" : "2k\xCE\xA9 RANGE");
      } else {
        float r = rRef * (mv / (cfg.vddMv - mv)) - cfg.ohmZeroOffset;
        if (r < 0.0f) r = 0.0f;
        m.value = r;

        if (currentMode == MODE_OHM_200) {
          strcpy(m.range, "200\xCE\xA9 RANGE");
          if (r > 210.0f) {
            m.overload = true;
            strcpy(m.display, "OL");
            strcpy(m.unit, "");
          } else {
            snprintf(m.display, sizeof(m.display), "%.1f", r);
            strcpy(m.unit, "\xCE\xA9");
          }
        } else {
          strcpy(m.range, "2k\xCE\xA9 RANGE");
          if (r > 2100.0f) {
            m.overload = true;
            strcpy(m.display, "OL");
            strcpy(m.unit, "");
          } else {
            snprintf(m.display, sizeof(m.display), "%.3f", r / 1000.0f);
            strcpy(m.unit, "k\xCE\xA9");
          }
        }
      }
      break;
    }

    case MODE_OHM_200K:
    case MODE_OHM_AUTO: {
      setBuzzer(false);
      strcpy(m.activeJack, "OHM");

      setExcitation(1);
      float mv = readAdcMilliVolts(PIN_ADC_OHM);
      float rRef = cfg.rLowOhm + cfg.gpioOutOhm;
      bool usedHigh = false;

      if (cfg.rHighOhm > 100.0f && mv > (cfg.vddMv * OHM_AUTORANGE_RATIO)) {
        setExcitation(2);
        mv = readAdcMilliVolts(PIN_ADC_OHM);
        rRef = cfg.rHighOhm + cfg.gpioOutOhm;
        usedHigh = true;
      }

      m.rawMv = mv;
      if (currentMode == MODE_OHM_200K) {
        strcpy(m.range, "200k\xCE\xA9 RANGE");
      } else {
        strcpy(m.range, usedHigh ? "1M\xCE\xA9 AUTO (HI)" : "1M\xCE\xA9 AUTO (LO)");
      }

      if (mv >= (cfg.vddMv - OHM_OPEN_MARGIN_MV) || mv >= ADC_SAT_MV) {
        m.overload = true;
        strcpy(m.display, "OL");
        strcpy(m.unit, "");
      } else {
        float r = rRef * (mv / (cfg.vddMv - mv)) - cfg.ohmZeroOffset;
        if (r < 0.0f) r = 0.0f;
        m.value = r;
        if (currentMode == MODE_OHM_200K && r > 210000.0f) {
          m.overload = true;
          strcpy(m.display, "OL");
          strcpy(m.unit, "");
        } else {
          formatResistance(r, m.display, sizeof(m.display), m.unit, sizeof(m.unit));
        }
      }
      break;
    }

    case MODE_CAP: {
      uint32_t now = millis();
      if (lastCapMs == 0 || (now - lastCapMs) >= CAP_POLL_INTERVAL_MS) {
        measureCapacitance(m);
        lastCapMeas = m;
        lastCapMs = millis();
      } else {
        m = lastCapMeas;
      }
      break;
    }

    case MODE_DC_MA: {
      setExcitation(0);
      strcpy(m.activeJack, "MA");
      float mv = readAdcMilliVolts(PIN_ADC_CURR);
      m.rawMv = mv;

      if (mv >= CURR_OVERLOAD_MV || mv >= ADC_SAT_MV) {
        m.overload = true;
        m.beeping = true;
        setBuzzer(true);
        strcpy(m.display, "OL");
        strcpy(m.unit, "");
        strcpy(m.range, "DC mA (OVERLOAD!)");
      } else {
        float effMv = (mv < CURR_NOISE_FLOOR_MV) ? 0.0f : mv;
        float ma = (effMv / safeShunt) * cfg.currCal - cfg.currZeroOffsetMa;
        if (ma < 0.0f) ma = 0.0f;
        m.value = ma;
        float powerMw = (ma * ma * safeShunt) / 1000.0f;
        m.shuntMw = powerMw;

        if (ma > m.maxMa * 1.15f) {
          m.overload = true;
          m.beeping = true;
          setBuzzer(true);
          strcpy(m.display, "OL");
          strcpy(m.unit, "");
          snprintf(m.range, sizeof(m.range), "OVER >%.0fmA!", m.maxMa);
        } else if (ma > m.maxMa * 0.90f) {
          m.overload = true;
          m.beeping = true;
          setBuzzer(true);
          snprintf(m.display, sizeof(m.display), (ma < 100.0f) ? "%.1f" : "%.0f", ma);
          strcpy(m.unit, "mA");
          snprintf(m.range, sizeof(m.range), "HOT! %.0fmW (%.0f\xCE\xA9)", powerMw, safeShunt);
        } else {
          setBuzzer(false);
          snprintf(m.display, sizeof(m.display), (ma < 100.0f) ? "%.1f" : "%.0f", ma);
          strcpy(m.unit, "mA");
          snprintf(m.range, sizeof(m.range), "DC mA (%.0f\xCE\xA9\xC2\xB7%.0fmW)", safeShunt, powerMw);
        }
      }
      break;
    }
  }

  lastMeas = m;
  return m;
}

// ============================================================
// JSON Serialization Helpers
// ============================================================
String configToJson(bool includeOk) {
  String json = "{";
  if (includeOk) json += "\"ok\":true,";
  json += "\"r1\":" + String(cfg.r1Ohm, 1) + ",";
  json += "\"r2\":" + String(cfg.r2Ohm, 1) + ",";
  json += "\"vcal\":" + String(cfg.voltCal, 4) + ",";
  json += "\"rlow\":" + String(cfg.rLowOhm, 1) + ",";
  json += "\"rhigh\":" + String(cfg.rHighOhm, 1) + ",";
  json += "\"rgpio\":" + String(cfg.gpioOutOhm, 1) + ",";
  json += "\"vdd\":" + String(cfg.vddMv, 1) + ",";
  json += "\"zeroOffset\":" + String(cfg.ohmZeroOffset, 2) + ",";
  json += "\"cthresh\":" + String(cfg.continuityThreshOhm, 1) + ",";
  json += "\"rshunt\":" + String(cfg.rShuntOhm, 2) + ",";
  json += "\"ical\":" + String(cfg.currCal, 4) + ",";
  json += "\"izero\":" + String(cfg.currZeroOffsetMa, 2) + ",";
  json += "\"passive\":" + String(cfg.buzzerPassive ? "true" : "false") + ",";
  json += "\"freq\":" + String(cfg.buzzerFreqHz);
  json += "}";
  return json;
}

// ============================================================
// CORS & HTTP Handlers
// ============================================================
void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void handleRoot() {
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleManifest() {
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send(200, "application/manifest+json", MANIFEST_JSON);
}

void handleIcon() {
  server.sendHeader("Cache-Control", "public, max-age=86400");
  server.send(200, "image/svg+xml", ICON_SVG);
}

void handleRead() {
  Measurement m = takeMeasurement();
  String json = "{";
  json += "\"mode\":" + String((int)m.mode) + ",";
  json += "\"value\":" + String(m.value, 3) + ",";
  json += "\"unit\":\"" + String(m.unit) + "\",";
  json += "\"display\":\"" + String(m.display) + "\",";
  json += "\"rawMv\":" + String(m.rawMv, 1) + ",";
  json += "\"range\":\"" + String(m.range) + "\",";
  json += "\"overload\":" + String(m.overload ? "true" : "false") + ",";
  json += "\"beeping\":" + String(m.beeping ? "true" : "false") + ",";
  json += "\"activeJack\":\"" + String(m.activeJack) + "\",";
  json += "\"maxV\":" + String(m.maxV, 2) + ",";
  json += "\"maxMa\":" + String(m.maxMa, 1) + ",";
  json += "\"shuntMw\":" + String(m.shuntMw, 1) + ",";
  json += "\"rshunt\":" + String(cfg.rShuntOhm, 2) + ",";
  json += "\"izero\":" + String(cfg.currZeroOffsetMa, 2) + ",";
  json += "\"zeroOffset\":" + String(cfg.ohmZeroOffset, 2) + ",";
  json += "\"cthresh\":" + String(cfg.continuityThreshOhm, 0);
  json += "}";
  sendCorsHeaders();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleMode() {
  sendCorsHeaders();
  if (!server.hasArg("m")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing m\"}");
    return;
  }
  int mVal = server.arg("m").toInt();
  if (mVal < 0 || mVal > 11) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid m\"}");
    return;
  }
  currentMode = (MeterMode)mVal;
  setBuzzer(false);
  if (currentMode == MODE_CAP) {
    lastCapMs = 0;
  }
  if (currentMode <= MODE_DCV_AUTO || currentMode == MODE_DC_MA) {
    setExcitation(0);
  }
  server.send(200, "application/json", "{\"ok\":true,\"mode\":" + String((int)currentMode) + "}");
}

void handleGetConfig() {
  sendCorsHeaders();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", configToJson(false));
}

void handlePostConfig() {
  sendCorsHeaders();
  if (server.hasArg("reset") && server.arg("reset") == "1") {
    resetConfig();
    server.send(200, "application/json", configToJson(true));
    return;
  }

  if (server.hasArg("r1")) {
    float v = server.arg("r1").toFloat();
    if (v >= 100.0f && v <= 10000000.0f) cfg.r1Ohm = v;
  }
  if (server.hasArg("r2")) {
    float v = server.arg("r2").toFloat();
    if (v >= 100.0f && v <= 10000000.0f) cfg.r2Ohm = v;
  }
  if (server.hasArg("vcal")) {
    float v = server.arg("vcal").toFloat();
    if (v >= 0.5f && v <= 1.5f) cfg.voltCal = v;
  }
  if (server.hasArg("rlow")) {
    float v = server.arg("rlow").toFloat();
    if (v >= 100.0f && v <= 1000000.0f) cfg.rLowOhm = v;
  }
  if (server.hasArg("rhigh")) {
    float v = server.arg("rhigh").toFloat();
    if (v == 0.0f || (v >= 1000.0f && v <= 10000000.0f)) cfg.rHighOhm = v;
  }
  if (server.hasArg("rgpio")) {
    float v = server.arg("rgpio").toFloat();
    if (v >= 0.0f && v <= 200.0f) cfg.gpioOutOhm = v;
  }
  if (server.hasArg("vdd")) {
    float v = server.arg("vdd").toFloat();
    if (v >= 2800.0f && v <= 3600.0f) cfg.vddMv = v;
  }
  if (server.hasArg("cthresh")) {
    float v = server.arg("cthresh").toFloat();
    if (v >= 1.0f && v <= 500.0f) cfg.continuityThreshOhm = v;
  }
  if (server.hasArg("rshunt")) {
    float v = server.arg("rshunt").toFloat();
    if (v >= 0.1f && v <= 1000.0f) cfg.rShuntOhm = v;
  }
  if (server.hasArg("ical")) {
    float v = server.arg("ical").toFloat();
    if (v >= 0.5f && v <= 1.5f) cfg.currCal = v;
  }
  if (server.hasArg("passive")) {
    bool wasPassive = cfg.buzzerPassive;
    cfg.buzzerPassive = (server.arg("passive") == "1" || server.arg("passive") == "true");
    if (wasPassive != cfg.buzzerPassive) {
      setBuzzer(false);
    }
  }
  if (server.hasArg("freq")) {
    int v = server.arg("freq").toInt();
    if (v >= 500 && v <= 6000) cfg.buzzerFreqHz = (uint16_t)v;
  }

  saveConfig();
  server.send(200, "application/json", configToJson(true));
}

void handleZero() {
  sendCorsHeaders();
  if (server.hasArg("clear") && server.arg("clear") == "1") {
    cfg.ohmZeroOffset = 0.0f;
    cfg.currZeroOffsetMa = 0.0f;
    saveConfig();
    server.send(200, "application/json", "{\"ok\":true,\"offset\":0,\"message\":\"Cleared\"}");
    return;
  }

  if (currentMode == MODE_DC_MA) {
    setExcitation(0);
    float safeShunt = (cfg.rShuntOhm < 0.1f) ? 0.1f : cfg.rShuntOhm;
    float mv = readAdcMilliVolts(PIN_ADC_CURR, 64);
    if (mv >= CURR_OVERLOAD_MV || mv >= ADC_SAT_MV) {
      server.send(200, "application/json",
                  "{\"ok\":false,\"offset\":" + String(cfg.currZeroOffsetMa, 2) +
                  ",\"message\":\"Current input overloaded. Disconnect load before zeroing.\"}");
      return;
    }
    float rawMa = (mv / safeShunt) * cfg.currCal;
    if (rawMa > 50.0f) {
      server.send(200, "application/json",
                  "{\"ok\":false,\"offset\":" + String(cfg.currZeroOffsetMa, 2) +
                  ",\"message\":\"Reading is > 50 mA. Disconnect load to zero baseline.\"}");
      return;
    }
    cfg.currZeroOffsetMa = rawMa;
    saveConfig();
    server.send(200, "application/json",
                "{\"ok\":true,\"offset\":" + String(cfg.currZeroOffsetMa, 2) + ",\"message\":\"mA Zeroed\"}");
    return;
  }

  if (currentMode < MODE_CONT || currentMode > MODE_OHM_AUTO) {
    server.send(200, "application/json",
                "{\"ok\":false,\"offset\":" + String(cfg.ohmZeroOffset, 2) +
                ",\"message\":\"Switch to CONT, OHM, or DC mA range first.\"}");
    return;
  }

  setExcitation(1);
  float mv = readAdcMilliVolts(PIN_ADC_OHM, 64);
  if (mv >= (cfg.vddMv - CONT_OPEN_MARGIN_MV) || mv >= ADC_SAT_MV) {
    server.send(200, "application/json",
                "{\"ok\":false,\"offset\":" + String(cfg.ohmZeroOffset, 2) +
                ",\"message\":\"Probes appear open (OL). Touch probes together and retry.\"}");
    return;
  }

  float rawOhm = (cfg.rLowOhm + cfg.gpioOutOhm) * (mv / (cfg.vddMv - mv));
  if (rawOhm > MAX_ZERO_OFFSET_OHM) {
    server.send(200, "application/json",
                "{\"ok\":false,\"offset\":" + String(cfg.ohmZeroOffset, 2) +
                ",\"message\":\"Measured resistance is > 200\xCE\xA9. Touch probes firmly and retry.\"}");
    return;
  }

  cfg.ohmZeroOffset = rawOhm;
  saveConfig();
  server.send(200, "application/json",
              "{\"ok\":true,\"offset\":" + String(cfg.ohmZeroOffset, 2) + ",\"message\":\"Zeroed\"}");
}

void handleAutoCal() {
  sendCorsHeaders();
  if (!server.hasArg("ref")) {
    server.send(400, "application/json", "{\"ok\":false,\"message\":\"Missing reference voltage.\"}");
    return;
  }
  float refV = server.arg("ref").toFloat();
  if (refV < 0.5f || refV > 40.0f) {
    server.send(200, "application/json", "{\"ok\":false,\"message\":\"Enter a known DC voltage between 0.5 V and 40 V.\"}");
    return;
  }
  setExcitation(0);
  float mv = readAdcMilliVolts(PIN_ADC_VOLT, 64);
  if (mv < 50.0f) {
    server.send(200, "application/json", "{\"ok\":false,\"message\":\"No voltage detected on V+ & COM. Connect your reference source first.\"}");
    return;
  }
  float dividerRatio = (cfg.r1Ohm + cfg.r2Ohm) / cfg.r2Ohm;
  float rawV = (mv / 1000.0f) * dividerRatio;
  float newCal = refV / rawV;
  if (newCal < 0.5f || newCal > 1.5f) {
    server.send(200, "application/json",
                "{\"ok\":false,\"message\":\"Calculated factor (" + String(newCal, 3) +
                ") is out of range (0.5-1.5). Check your R1/R2 values first.\"}");
    return;
  }
  cfg.voltCal = newCal;
  saveConfig();
  server.send(200, "application/json",
              "{\"ok\":true,\"vcal\":" + String(cfg.voltCal, 4) +
              ",\"rawV\":" + String(rawV, 3) +
              ",\"ref\":" + String(refV, 2) +
              ",\"message\":\"Auto-calibrated & saved!\"}");
}

void handleBuzzerTest() {
  sendCorsHeaders();
  bool prev = buzzerActive;
  setBuzzer(false);
  setBuzzer(true);
  delay(200);
  setBuzzer(prev);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleNotFound() {
  if (server.method() == HTTP_OPTIONS) {
    sendCorsHeaders();
    server.send(204, "text/plain", "");
    return;
  }
  // Captive portal redirect so phones auto-prompt to open the meter UI
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

// ============================================================
// Setup & Loop
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  setExcitation(0);

  // Configure ADC1 pins (12-bit, 11dB attenuation ~0-3.1V calibrated)
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_ADC_VOLT, ADC_11db);
  analogSetPinAttenuation(PIN_ADC_OHM, ADC_11db);
  analogSetPinAttenuation(PIN_ADC_CURR, ADC_11db);

  loadConfig();

  // Start Wi-Fi Access Point (no router or internet needed)
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  delay(100);

  IPAddress apIP = WiFi.softAPIP();
  Serial.println();
  Serial.println("========================================");
  Serial.println(" ESP32 Smart Multimeter Ready!");
  Serial.print(" Wi-Fi SSID : "); Serial.println(AP_SSID);
  Serial.print(" Password   : "); Serial.println(AP_PASS);
  Serial.print(" Open URL   : http://"); Serial.println(apIP);
  Serial.println("========================================");

  // Captive portal DNS: resolve all hostnames to ESP32 AP IP
  dnsServer.start(DNS_PORT, "*", apIP);

  // Register HTTP & PWA endpoints
  server.on("/", HTTP_GET, handleRoot);
  server.on("/manifest.json", HTTP_GET, handleManifest);
  server.on("/icon.svg", HTTP_GET, handleIcon);
  server.on("/api/read", HTTP_GET, handleRead);
  server.on("/api/mode", HTTP_POST, handleMode);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/zero", HTTP_POST, handleZero);
  server.on("/api/autocal", HTTP_POST, handleAutoCal);
  server.on("/api/buzzer-test", HTTP_POST, handleBuzzerTest);
  server.onNotFound(handleNotFound);
  server.begin();

  // Ready blink (3 quick flashes)
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_LED, HIGH);
    delay(80);
    digitalWrite(PIN_LED, LOW);
    delay(80);
  }
}

// ============================================================
// Serial Self-Test Commands (TEST / BEEP at 115200 baud)
// ============================================================
void runSerialSelfTest() {
  Serial.println();
  Serial.println("=== ESP32 MULTIMETER SELF-TEST ===");
  Serial.print("Wi-Fi AP     : "); Serial.print(AP_SSID);
  Serial.print(" | IP: "); Serial.print(WiFi.softAPIP());
  Serial.print(" | Clients: "); Serial.println(WiFi.softAPgetStationNum());

  // 1. DC Voltage pin (D34) with excitation off
  setExcitation(0);
  float dividerRatio = (cfg.r1Ohm + cfg.r2Ohm) / cfg.r2Ohm;
  float vMv = readAdcMilliVolts(PIN_ADC_VOLT);
  float vCalc = ((vMv < VOLT_NOISE_FLOOR_MV) ? 0.0f : (vMv / 1000.0f)) * dividerRatio * cfg.voltCal;
  Serial.print("D34 (V+)     : "); Serial.print(vMv, 1); Serial.print(" mV -> ");
  Serial.print(vCalc, 3); Serial.print(" V DC (max ");
  Serial.print(3.10f * dividerRatio, 1); Serial.println(" V)");

  // 1b. DC mA current shunt pin (D32) with excitation off
  float safeShunt = (cfg.rShuntOhm < 0.1f) ? 0.1f : cfg.rShuntOhm;
  float maxMaTherm = sqrtf(SHUNT_MAX_WATT / safeShunt) * 1000.0f;
  float maxMaAdc = CURR_OVERLOAD_MV / safeShunt;
  float maxMa = (maxMaTherm < maxMaAdc) ? maxMaTherm : maxMaAdc;
  float iMv = readAdcMilliVolts(PIN_ADC_CURR);
  float iCalc = ((iMv < CURR_NOISE_FLOOR_MV) ? 0.0f : (iMv / safeShunt)) * cfg.currCal - cfg.currZeroOffsetMa;
  if (iCalc < 0.0f) iCalc = 0.0f;
  Serial.print("D32 (I+)     : "); Serial.print(iMv, 1); Serial.print(" mV -> ");
  Serial.print(iCalc, 1); Serial.print(" mA (R_shunt ");
  Serial.print(safeShunt, 1); Serial.print(" Ohm, max ");
  Serial.print(maxMa, 0); Serial.println(" mA)");

  // 2. Ohm/Diode pin (D35) with R_low (D26 HIGH)
  setExcitation(1);
  float lowMv = readAdcMilliVolts(PIN_ADC_OHM);
  Serial.print("D35 R_low    : "); Serial.print(lowMv, 1); Serial.print(" mV -> ");
  if (lowMv >= (cfg.vddMv - OHM_OPEN_MARGIN_MV) || lowMv >= ADC_SAT_MV) {
    Serial.println("OL (open)");
  } else {
    float rLow = (cfg.rLowOhm + cfg.gpioOutOhm) * (lowMv / (cfg.vddMv - lowMv)) - cfg.ohmZeroOffset;
    if (rLow < 0.0f) rLow = 0.0f;
    char dBuf[16], uBuf[8];
    formatResistance(rLow, dBuf, sizeof(dBuf), uBuf, sizeof(uBuf));
    Serial.print(dBuf); Serial.print(" "); Serial.print(uBuf);
    Serial.print(" | Diode Vf: "); Serial.print(lowMv / 1000.0f, 2); Serial.println(" V");
  }

  // 3. Ohm pin (D35) with R_high (D27 HIGH)
  if (cfg.rHighOhm > 100.0f) {
    setExcitation(2);
    float highMv = readAdcMilliVolts(PIN_ADC_OHM);
    Serial.print("D35 R_high   : "); Serial.print(highMv, 1); Serial.print(" mV -> ");
    if (highMv >= (cfg.vddMv - OHM_OPEN_MARGIN_MV) || highMv >= ADC_SAT_MV) {
      Serial.println("OL (open)");
    } else {
      float rHigh = (cfg.rHighOhm + cfg.gpioOutOhm) * (highMv / (cfg.vddMv - highMv)) - cfg.ohmZeroOffset;
      if (rHigh < 0.0f) rHigh = 0.0f;
      char dBuf[16], uBuf[8];
      formatResistance(rHigh, dBuf, sizeof(dBuf), uBuf, sizeof(uBuf));
      Serial.print(dBuf); Serial.print(" "); Serial.println(uBuf);
    }
  } else {
    Serial.println("D35 R_high   : disabled (single-resistor mode)");
  }

  // Restore excitation to match current dial mode
  if (currentMode <= MODE_DCV_AUTO || currentMode == MODE_DC_MA) {
    setExcitation(0);
  } else {
    setExcitation(1);
  }

  // 4. Pulse buzzer (D25) + onboard blue LED (D2)
  bool prevBuzz = buzzerActive;
  setBuzzer(false);
  setBuzzer(true);
  delay(200);
  setBuzzer(prevBuzz);
  Serial.println("Buzzer/LED pulse: OK (200 ms)");
  Serial.println("=== TEST DONE ===");
}

void handleSerialCommands() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();
  if (cmd == "TEST") {
    runSerialSelfTest();
  } else if (cmd == "BEEP") {
    bool prevBuzz = buzzerActive;
    setBuzzer(false);
    setBuzzer(true);
    delay(200);
    setBuzzer(prevBuzz);
    Serial.println("BEEP OK");
  }
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  handleSerialCommands();

  // Fast background continuity buzzer update (feels instant even between UI polls)
  if (currentMode == MODE_CONT && (millis() - lastContPollMs) >= CONT_POLL_MS) {
    lastContPollMs = millis();
    setExcitation(1);
    float mv = readAdcMilliVolts(PIN_ADC_OHM, 16);
    if (mv >= (cfg.vddMv - CONT_OPEN_MARGIN_MV) || mv >= ADC_SAT_MV) {
      setBuzzer(false);
    } else {
      float rEff = (cfg.rLowOhm + cfg.gpioOutOhm) * (mv / (cfg.vddMv - mv)) - cfg.ohmZeroOffset;
      if (rEff < 0.0f) rEff = 0.0f;
      setBuzzer(rEff <= cfg.continuityThreshOhm);
    }
  }
}
