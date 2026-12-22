// Lógica pura (sin Arduino) para poder probarla en el host.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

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
// Los bits 2..0 llegan a cero del chip; en los promedios guardados llevan la fracción (1/8 de LSB).
inline float shunt_ma(uint16_t raw, float ohm = SHUNT_OHM) { return (int16_t)raw / 8.0f * 0.04f / ohm; }
inline float bus_v(uint16_t raw) { return (int16_t)raw / 8.0f * 0.008f; }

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

// Registro en flash: tiempo relativo al inicio del archivo y los registros crudos del INA3221.
struct Rec {
  uint32_t t_ms;
  uint16_t bus[N_CH], shunt[N_CH];
};
static_assert(sizeof(Rec) == 16, "el formato en flash es de 16 bytes");

inline void rec_readings(const Rec& q, Reading* r) {
  for (int i = 0; i < N_CH; i++) {
    r[i].voltage_v = bus_v(q.bus[i]);
    r[i].current_ma = shunt_ma(q.shunt[i]);
    r[i].power_mw = power_mw(r[i].voltage_v, r[i].current_ma);
    r[i].status = classify(r[i].voltage_v, r[i].current_ma, 0);
  }
}

// Promedia las lecturas crudas de un intervalo de registro. Si alguna de un canal está fuera de rango,
// se guarda esa tal cual: el promedio no debe esconderla.
struct Avg {
  int32_t bus[N_CH] = {}, shunt[N_CH] = {};
  uint16_t out_bus[N_CH] = {}, out_shunt[N_CH] = {};
  bool out[N_CH] = {};
  int n = 0;

  void add(const uint16_t* b, const uint16_t* s) {
    for (int i = 0; i < N_CH; i++) {
      bus[i] += (int16_t)b[i];
      shunt[i] += (int16_t)s[i];
      if (classify(bus_v(b[i]), shunt_ma(s[i]), 0) == Status::OutOfRange) {
        out[i] = true;
        out_bus[i] = b[i];
        out_shunt[i] = s[i];
      }
    }
    n++;
  }

  // Requiere al menos un add(). Rellena las medidas de q y reinicia.
  void take(Rec& q) {
    for (int i = 0; i < N_CH; i++) {
      q.bus[i] = out[i] ? out_bus[i] : (uint16_t)(int16_t)lroundf((float)bus[i] / n);
      q.shunt[i] = out[i] ? out_shunt[i] : (uint16_t)(int16_t)lroundf((float)shunt[i] / n);
    }
    *this = Avg();
  }
};

// Nombre de archivo de registro: "<epoch en segundos, 10 cifras>.bin". Nada más es válido (sin rutas).
inline bool parse_log_name(const char* s, uint32_t& epoch) {
  if (strlen(s) != 14 || strcmp(s + 10, ".bin") != 0) return false;
  uint64_t v = 0;
  for (int i = 0; i < 10; i++) {
    if (s[i] < '0' || s[i] > '9') return false;
    v = v * 10 + (s[i] - '0');
  }
  if (v > UINT32_MAX) return false;
  epoch = (uint32_t)v;
  return true;
}

// Comentario (con la fecha de inicio en UTC) y cabecera del CSV descargado.
inline int csv_preamble(char* b, size_t n, uint32_t epoch, const char* fw) {
  time_t t = (time_t)epoch;
  struct tm u;
  gmtime_r(&t, &u);
  char iso[24];
  strftime(iso, sizeof iso, "%Y-%m-%dT%H:%M:%SZ", &u);
  return snprintf(b, n, "# shunt_ohm=%.2f,fw=%s,t0=%s\n%s", SHUNT_OHM, fw, iso, CSV_HEADER);
}

// --- Textos para la OLED (21 caracteres como máximo por línea) ---

// Motivo de un fallo de WiFi.begin: códigos wl_status_t de Arduino.
inline const char* wifi_reason(int st) {
  switch (st) {
    case 1: return "Red no visible";
    case 4: return "Clave incorrecta";
    case 5: return "Conexion perdida";
    case 6: return "Sin conectar";
    default: return "Conectando...";
  }
}
// Pista para el caso típico: un hotspot de iPhone solo se anuncia con su pantalla abierta.
inline const char* wifi_tip(int st) { return st == 1 ? "Activa el hotspot" : ""; }

// "P 18.20V +1250mA"
inline int oled_row(char* b, size_t n, char tag, const Reading& r) {
  if (r.status == Status::Unavailable) return snprintf(b, n, "%c  --- sin dato ---", tag);
  return snprintf(b, n, "%c %5.2fV %+5.0fmA", tag, r.voltage_v, r.current_ma);
}

// "P  +22.75 W" (con " !" si el canal está fuera de rango)
inline int oled_pw(char* b, size_t n, char tag, const Reading& r) {
  if (r.status == Status::Unavailable) return snprintf(b, n, "%c  --- sin dato ---", tag);
  return snprintf(b, n, "%c %+7.2f W%s", tag, r.power_mw / 1000.0f, r.status == Status::OutOfRange ? " !" : "");
}

// --- Elegir la red desde la placa (portal) ---

enum class Press { None, Short, Long };
inline Press press_kind(uint32_t held_ms) { return held_ms < 40 ? Press::None : held_ms < 700 ? Press::Short : Press::Long; }

struct Net { char ssid[33]; int rssi; };

// Ordena por señal (mayor primero), descarta nombres vacíos y repetidos (se queda con el más fuerte). Devuelve cuántas quedan.
inline int rank_nets(Net* a, int n) {
  int m = 0;
  for (int i = 0; i < n; i++) {
    if (!a[i].ssid[0]) continue;
    int j = 0;
    while (j < m && strcmp(a[j].ssid, a[i].ssid)) j++;
    if (j < m) { if (a[i].rssi > a[j].rssi) a[j].rssi = a[i].rssi; continue; }
    a[m++] = a[i];
  }
  for (int i = 1; i < m; i++)
    for (int j = i; j > 0 && a[j].rssi > a[j - 1].rssi; j--) { Net t = a[j]; a[j] = a[j - 1]; a[j - 1] = t; }
  return m;
}

// Codifica en %XX todo lo que no sea alfanumérico (seguro dentro de un literal JS y válido para UTF-8).
inline void url_escape(char* o, size_t n, const char* s) {
  size_t k = 0;
  for (; *s && k + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) o[k++] = c;
    else k += snprintf(o + k, n - k, "%%%02X", c);
  }
  o[k] = 0;
}

}  // namespace meter

