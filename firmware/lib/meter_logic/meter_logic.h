// Lógica pura (sin Arduino) para poder probarla en el host.
#pragma once
#include <math.h>
#include <stdint.h>

namespace meter {

enum class Status { Ok, OutOfRange, Unavailable };

constexpr float MAX_BUS_V = 26.0f;
constexpr float MAX_CURRENT_MA = 2000.0f;   // calibración 32V_2A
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

}  // namespace meter

