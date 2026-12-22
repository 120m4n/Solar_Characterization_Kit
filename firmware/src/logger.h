// Registro en la flash interna (LittleFS). Solo graba entre /api/log/start y /api/log/stop:
// al arrancar la placa nunca graba. Un archivo por inicio; formato en meter_logic.h (Rec).
#pragma once
#include <LittleFS.h>
#include <WebServer.h>
#include "meter_logic.h"

namespace logger {

static const uint32_t FLUSH_MS = 60000;       // un corte de luz pierde como mucho esto
static const uint32_t FILE_MAX_ROWS = 86400;  // el CSV resultante queda bajo los 20 MB que importa la página
static const uint32_t FILE_MAX_MS = 86400000;
static const size_t MIN_FREE = 64 * 1024;     // al bajar de aquí se borra el archivo más antiguo
static const int BUF_N = 240;                 // 60 s a 250 ms

static meter::Rec buf[BUF_N];
static meter::Avg avg;                       // lecturas desde la última fila
static uint32_t last_seen_ms = 0;
static int n_buf = 0;
static bool mounted = false, active = false;
static uint32_t interval_ms = 1000, epoch0 = 0, start_ms = 0, last_rec_ms = 0, last_flush_ms = 0;
static uint32_t file_rows = 0, rows = 0, downloading = 0;  // downloading: archivo en descarga (no se borra)
static size_t total_b = 0, used_b = 0;                      // usedBytes() recorre la partición: se cachea
static const char* error = "";

static String path(uint32_t epoch) { return "/" + String(epoch) + ".bin"; }

static void usage() { total_b = LittleFS.totalBytes(); used_b = LittleFS.usedBytes(); }

// El nombre más bajo es el más antiguo.
static uint32_t oldest() {
  uint32_t best = 0, e;
  File dir = LittleFS.open("/");
  for (File f = dir.openNextFile(); f; f = dir.openNextFile())
    if (meter::parse_log_name(f.name(), e) && e != epoch0 && e != downloading && (!best || e < best)) best = e;
  return best;
}

static bool flush() {
  last_flush_ms = millis();
  if (!n_buf) return true;
  usage();
  while (total_b - used_b < MIN_FREE) {
    uint32_t e = oldest();
    if (!e || !LittleFS.remove(path(e))) break;
    usage();
  }
  File f = LittleFS.open(path(epoch0), "a");
  size_t want = n_buf * sizeof(meter::Rec);
  bool ok = f && f.write((const uint8_t*)buf, want) == want;
  if (f) f.close();
  n_buf = 0;
  usage();
  if (!ok) { active = false; error = "fallo de escritura: registro detenido"; }
  return ok;
}

static void new_file(uint32_t epoch, uint32_t now) {
  while (LittleFS.exists(path(epoch))) epoch++;  // nunca se añade a un archivo anterior
  epoch0 = epoch;
  start_ms = now;
  file_rows = 0;
}

static void stop() {
  if (!active) return;
  flush();
  active = false;
}

static void flush_if_due() {
  if (n_buf == BUF_N || millis() - last_flush_ms >= FLUSH_MS) flush();
}

// Llamar tras cada muestreo. t = millis() de la última lectura válida.
static void tick(uint32_t t, const uint16_t* bus, const uint16_t* shunt) {
  if (!active) return;
  if (t == last_seen_ms || (int32_t)(t - start_ms) < 0) return flush_if_due();  // sin lectura nueva
  last_seen_ms = t;
  avg.add(bus, shunt);
  if (t - last_rec_ms >= interval_ms - 20) {
    if (file_rows >= FILE_MAX_ROWS || t - start_ms >= FILE_MAX_MS) {
      if (!flush()) return;
      new_file(epoch0 + (t - start_ms) / 1000, t);
    }
    meter::Rec& q = buf[n_buf++];
    q.t_ms = t - start_ms;
    avg.take(q);
    last_rec_ms = t;
    file_rows++;
    rows++;
  }
  flush_if_due();
}

static void send_status(WebServer& s, int code = 200) {
  char b[256];
  snprintf(b, sizeof b,
           "{\"mounted\":%s,\"logging\":%s,\"interval_ms\":%u,\"file\":%u,\"rows\":%u,\"total\":%u,\"free\":%u,\"error\":\"%s\"}",
           mounted ? "true" : "false", active ? "true" : "false", (unsigned)interval_ms, (unsigned)(active ? epoch0 : 0),
           (unsigned)rows, (unsigned)total_b, (unsigned)(total_b - used_b), error);
  s.sendHeader("Cache-Control", "no-store");
  s.send(code, "application/json", b);
}

static void handle_start(WebServer& s) {
  uint32_t epoch = strtoul(s.arg("epoch").c_str(), nullptr, 10);
  uint32_t iv = strtoul(s.arg("interval").c_str(), nullptr, 10);
  if (epoch < 1600000000u || (iv != 250 && iv != 500 && iv != 1000 && iv != 5000)) { s.send(400, "text/plain", "parametros no validos"); return; }
  if (!mounted || active) { send_status(s, 409); return; }
  interval_ms = iv;
  error = "";
  rows = 0;
  n_buf = 0;
  epoch0 = 0;
  new_file(epoch, millis());
  last_rec_ms = start_ms - iv;
  last_seen_ms = start_ms - 1;
  avg = meter::Avg();
  last_flush_ms = start_ms;
  active = true;
  send_status(s);
}

static void handle_files(WebServer& s) {
  String out = "[";
  uint32_t e;
  File dir = LittleFS.open("/");
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    if (!meter::parse_log_name(f.name(), e)) continue;
    if (out.length() > 1) out += ',';
    out += "{\"f\":\"" + String(f.name()) + "\",\"t0\":" + String(e) + ",\"rows\":" + String((uint32_t)(f.size() / sizeof(meter::Rec))) + "}";
  }
  s.sendHeader("Cache-Control", "no-store");
  s.send(200, "application/json", out + "]");
}

// Descarga como CSV. service() se llama entre bloques para no dejar de muestrear ni de grabar.
static void handle_get(WebServer& s, const char* fw, void (*service)()) {
  uint32_t e;
  String name = s.arg("f");
  if (!meter::parse_log_name(name.c_str(), e)) { s.send(400, "text/plain", "nombre no valido"); return; }
  if (active && e == epoch0) flush();
  File f = LittleFS.open(path(e), "r");
  if (!f) { s.send(404, "text/plain", "no existe"); return; }
  downloading = e;
  static char out[4096];
  meter::csv_preamble(out, sizeof out, e, fw);
  s.setContentLength(CONTENT_LENGTH_UNKNOWN);
  s.sendHeader("Content-Disposition", "attachment; filename=\"solar_" + String(e) + ".csv\"");
  s.send(200, "text/csv", "");
  s.sendContent(out);
  size_t left = f.size() / sizeof(meter::Rec);  // lo que hay ahora; lo que se grabe después no entra
  meter::Rec q[32];
  meter::Reading r[meter::N_CH];
  while (left && s.client().connected()) {
    size_t want = left < 32 ? left : 32;
    size_t got = f.read((uint8_t*)q, want * sizeof(meter::Rec)) / sizeof(meter::Rec);
    if (!got) break;
    int o = 0;
    for (size_t i = 0; i < got; i++) {
      meter::rec_readings(q[i], r);
      o += meter::csv_row(out + o, sizeof out - o, r, q[i].t_ms);
    }
    s.sendContent(out, o);
    left -= got;
    service();
  }
  s.sendContent("");
  downloading = 0;
}

static void begin(WebServer& s, const char* fw, void (*service)()) {
  mounted = LittleFS.begin(true);  // formatea si no hay sistema de archivos (primer arranque)
  if (mounted) usage(); else error = "no se pudo montar la memoria";
  static WebServer* srv = &s;
  static const char* version = fw;
  static void (*svc)() = service;
  s.on("/api/log", HTTP_GET, []() { send_status(*srv); });
  s.on("/api/log/start", HTTP_POST, []() { handle_start(*srv); });
  s.on("/api/log/stop", HTTP_POST, []() { stop(); send_status(*srv); });
  s.on("/api/log/files", HTTP_GET, []() { handle_files(*srv); });
  s.on("/api/log/get", HTTP_GET, []() { handle_get(*srv, version, svc); });
}

}  // namespace logger
