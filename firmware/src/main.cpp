#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiManager.h>
#include "meter_logic.h"
#include "logger.h"
#include "page.h"

static uint8_t ina_addr = 0x40;  // se autodetecta en 0x40..0x43 (A0 a GND/VS/SDA/SCL)
static const uint32_t SAMPLE_MS = 250;
static const uint32_t KEEPALIVE_MS = 12000;  // 10-15 s
static const char* FW = "0.5.0";
static const uint16_t INA_CFG = 0x7527;  // 3 canales, promedio 16, 1.1 ms, continuo

WebServer server(80);

meter::Reading last[meter::N_CH];
bool have_reading = false, configured = false;
uint16_t diag_id = 0;
int diag_err = -1;  // último código de Wire.endTransmission
uint32_t last_ok_ms = 0;
uint16_t raw_bus[meter::N_CH], raw_shunt[meter::N_CH];  // para el registro en flash

static bool rd16(uint8_t reg, uint16_t& v) {
  Wire.beginTransmission(ina_addr);
  Wire.write(reg);
  diag_err = Wire.endTransmission();
  if (diag_err != 0 || Wire.requestFrom((int)ina_addr, 2) != 2) return false;
  v = Wire.read() << 8;
  v |= Wire.read();
  return true;
}

static void sample() {
  uint16_t id, sh[meter::N_CH], bus[meter::N_CH];
  if (!configured)  // buscar el chip (también tras una reconexión)
    for (uint8_t a = 0x40; a <= 0x43; a++) { ina_addr = a; if (rd16(0xFE, id) && id == 0x5449) break; }
  bool ok = rd16(0xFE, id);
  diag_id = ok ? id : 0;
  ok = ok && id == 0x5449;  // ID de fabricante TI
  if (ok && !configured) {  // reaplica la configuración tras una reconexión
    Wire.beginTransmission(ina_addr);
    Wire.write((uint8_t)0x00); Wire.write((uint8_t)(INA_CFG >> 8)); Wire.write((uint8_t)INA_CFG);
    configured = Wire.endTransmission() == 0;
    ok = configured;
  }
  for (int i = 0; ok && i < meter::N_CH; i++) ok = rd16(1 + 2 * i, sh[i]) && rd16(2 + 2 * i, bus[i]);
  if (!ok) { configured = false; return; }
  for (int i = 0; i < meter::N_CH; i++) {
    raw_bus[i] = bus[i];
    raw_shunt[i] = sh[i];
    last[i].voltage_v = meter::bus_v(bus[i]);
    last[i].current_ma = meter::shunt_ma(sh[i]);
    last[i].power_mw = meter::power_mw(last[i].voltage_v, last[i].current_ma);
  }
  last_ok_ms = millis();
  have_reading = true;
}

// Muestrear y grabar. También se llama durante las descargas.
static void service() {
  static uint32_t t = 0;
  if (millis() - t < SAMPLE_MS) return;
  t = millis();
  sample();
  if (have_reading) logger::tick(last_ok_ms, raw_bus, raw_shunt);
}

// Copia las lecturas con su estado actual (Unavailable si están caducadas).
static uint32_t snapshot(meter::Reading* out) {
  uint32_t age = have_reading ? millis() - last_ok_ms : 0;
  for (int i = 0; i < meter::N_CH; i++) {
    out[i] = last[i];
    out[i].status = have_reading ? meter::classify(last[i].voltage_v, last[i].current_ma, age)
                                 : meter::Status::Unavailable;
  }
  return age;
}

// Diagnóstico I2C: dispositivos presentes y estado del INA3221.
static void handle_diag() {
  char buf[256];
  int n = snprintf(buf, sizeof buf, "{\"fw\":\"%s\",\"addr\":%u,\"id\":%u,\"err\":%d,\"configured\":%s,\"scan\":[",
                   FW, ina_addr, diag_id, diag_err, configured ? "true" : "false");
  bool first = true;
  for (uint8_t a = 0x08; a < 0x78 && n < (int)sizeof buf - 8; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { n += snprintf(buf + n, sizeof buf - n, "%s%u", first ? "" : ",", a); first = false; }
  }
  snprintf(buf + n, sizeof buf - n, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

static void handle_readings() {
  meter::Reading r[meter::N_CH];
  uint32_t age = snapshot(r);
  char buf[512];
  meter::json_all(buf, sizeof buf, r, millis(), age);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

// CSV (SPEC): comentario con shunt y versión, cabecera y la fila actual.
static void handle_txt() {
  meter::Reading r[meter::N_CH];
  snapshot(r);
  char buf[384];
  int n = snprintf(buf, sizeof buf, "# shunt_ohm=%.2f,fw=%s\n%s", meter::SHUNT_OHM, FW, meter::CSV_HEADER);
  meter::csv_row(buf + n, sizeof buf - n, r, millis());
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", buf);
}

// Página sin JavaScript: se renueva con meta refresh.
static void handle_nojs() {
  meter::Reading r[meter::N_CH];
  snapshot(r);
  char buf[800];
  int n = snprintf(buf, sizeof buf,
    "<!doctype html><html><head><meta charset=\"utf-8\"><meta http-equiv=\"refresh\" content=\"2\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>Medidor</title></head>"
    "<body style=\"font-family:sans-serif;text-align:center\"><h1>Medidor</h1><table style=\"margin:auto\">");
  for (int i = 0; i < meter::N_CH; i++) {
    if (r[i].status == meter::Status::Unavailable)
      n += snprintf(buf + n, sizeof buf - n, "<tr><th>%s</th><td colspan=3>no disponible</td></tr>", meter::CH_NAME[i]);
    else
      n += snprintf(buf + n, sizeof buf - n, "<tr><th>%s</th><td>%.3f V</td><td>%.1f mA</td><td>%.1f mW%s</td></tr>",
        meter::CH_NAME[i], r[i].voltage_v, r[i].current_ma, r[i].power_mw,
        r[i].status == meter::Status::OutOfRange ? " ⚠" : "");
  }
  snprintf(buf + n, sizeof buf - n, "</table></body></html>");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", buf);
}

// Tráfico mínimo hacia la puerta de enlace (p. ej. un iPhone como punto de acceso) para que no cierre
// el enlace por inactividad. Un datagrama UDP de 1 byte al puerto "discard"; no espera respuesta.
static void keepalive() {
  static WiFiUDP udp;
  if (WiFi.status() != WL_CONNECTED) return;
  udp.beginPacket(WiFi.gatewayIP(), 9);
  udp.write((uint8_t)'.');
  udp.endPacket();
}

// BOOT (GPIO0) mantenido 3 s con la placa ya arrancada: olvida la WiFi y reinicia en el portal.
static void wifi_reset_button() {
  static uint32_t since = 0;
  if (digitalRead(0) == HIGH) { since = 0; return; }
  if (!since) since = millis();
  if (millis() - since < 3000) return;
  digitalWrite(LED_BUILTIN, HIGH);           // LED encendido: ya puedes soltar
  while (digitalRead(0) == LOW) delay(10);   // reiniciar con GPIO0 en bajo puede dejar la placa en modo grabación
  logger::stop();
  WiFiManager().resetSettings();
  ESP.restart();
}

void setup() {
  pinMode(0, INPUT_PULLUP);
  digitalWrite(LED_BUILTIN, LOW);  // LED RGB apagado
  Wire.begin(4, 5);  // SDA=GPIO4, SCL=GPIO5

  WiFiManager wm;  // portal "PowerMeter-Setup" si no hay red guardada (FR-009)
  wm.setConnectTimeout(20);
  // Sin uso, el portal se cierra a los 3 min y la placa reinicia para reintentar la red guardada
  // (un iPhone como punto de acceso puede no estar visible en el arranque).
  wm.setConfigPortalTimeout(180);
  if (!wm.autoConnect("PowerMeter-Setup")) ESP.restart();
  WiFi.setSleep(false);                // radio siempre activa: mDNS y la web responden sin esperar a la siguiente baliza
  MDNS.begin("powermeter");

  server.on("/", []() {
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/api/readings", handle_readings);
  server.on("/api/readings.txt", handle_txt);
  server.on("/nojs", handle_nojs);
  server.on("/api/diag", handle_diag);
  logger::begin(server, FW, service);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
}

void loop() {
  service();
  static uint32_t tk = 0;
  if (millis() - tk >= KEEPALIVE_MS) { tk = millis(); keepalive(); }
  wifi_reset_button();
  server.handleClient();
}
