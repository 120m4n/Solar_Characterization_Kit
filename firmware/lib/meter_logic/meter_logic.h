// Lógica pura (sin Arduino) para poder probarla en el host.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>

namespace meter {

enum class Status { Ok, OutOfRange, Unavailable };

constexpr float MAX_BUS_V = 26.0f;
constexpr float SHUNT_OHM = 0.1f;           // por canal (SPEC v2)
constexpr float MAX_CURRENT_MA = 1600.0f;   // fondo de escala ±163.8 mV / 0.1 Ω = 1638 mA
constexpr uint32_t STALE_MS = 3000;         // sin lectura válida => Unavailable

struct Reading {
  float voltage_v = 0, current_ma = 0, power_mw = 0;
  Status status = Status::Unavailable;
};

// V * mA = mW
inline float power_mw(float v, float ma) { return v * ma; }

inline Status classify(float v, float ma, uint32_t ms_since_last_ok) {
  if (ms_since_last_ok >= STALE_MS) return Status::Unavailable;
  if (isnan(v) || isnan(ma) || v > MAX_BUS_V || fabsf(ma) >= MAX_CURRENT_MA)
    return Status::OutOfRange;
  return Status::Ok;
}

inline const char* status_name(Status s) {
  switch (s) {
    case Status::Ok: return "ok";
    case Status::OutOfRange: return "out_of_range";
    default: return "unavailable";
  }
}

// Registros INA3221: valor con signo en los bits 15..3. Shunt 40 µV/LSB, bus 8 mV/LSB.
inline float shunt_ma(uint16_t raw, float ohm = SHUNT_OHM) { return (int16_t)raw / 8 * 0.04f / ohm; }
inline float bus_v(uint16_t raw) { return (int16_t)raw / 8 * 0.008f; }

constexpr int N_CH = 3;
constexpr const char* CH_NAME[N_CH] = {"panel", "bat", "load"};
constexpr const char* CSV_HEADER =
    "t_ms,panel_v,panel_ma,panel_mw,panel_st,bat_v,bat_ma,bat_mw,bat_st,load_v,load_ma,load_mw,load_st\n";

// JSON de los 3 canales; Unavailable => valores null.
inline int json_all(char* b, size_t n, const Reading* r, uint32_t t_ms, uint32_t age_ms) {
  int o = snprintf(b, n, "{\"t_ms\":%lu,\"age_ms\":%lu", (unsigned long)t_ms, (unsigned long)age_ms);
  for (int i = 0; i < N_CH && o < (int)n; i++) {
    if (r[i].status == Status::Unavailable)
      o += snprintf(b + o, n - o, ",\"%s\":{\"voltage_v\":null,\"current_ma\":null,\"power_mw\":null,\"status\":\"unavailable\"}", CH_NAME[i]);
    else
      o += snprintf(b + o, n - o, ",\"%s\":{\"voltage_v\":%.3f,\"current_ma\":%.1f,\"power_mw\":%.1f,\"status\":\"%s\"}",
                    CH_NAME[i], r[i].voltage_v, r[i].current_ma, r[i].power_mw, status_name(r[i].status));
  }
  if (o < (int)n) o += snprintf(b + o, n - o, "}");
  return o;
}

// Una fila CSV; Unavailable => campos vacíos (nunca datos inventados).
inline int csv_row(char* b, size_t n, const Reading* r, uint32_t t_ms) {
  int o = snprintf(b, n, "%lu", (unsigned long)t_ms);
  for (int i = 0; i < N_CH && o < (int)n; i++) {
    if (r[i].status == Status::Unavailable)
      o += snprintf(b + o, n - o, ",,,,unavailable");
    else
      o += snprintf(b + o, n - o, ",%.3f,%.1f,%.1f,%s", r[i].voltage_v, r[i].current_ma, r[i].power_mw, status_name(r[i].status));
  }
  if (o < (int)n) o += snprintf(b + o, n - o, "\n");
  return o;
}

}  // namespace meter

