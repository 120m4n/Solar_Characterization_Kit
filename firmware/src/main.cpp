#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiManager.h>
#include "meter_logic.h"
#include "logger.h"
#include "display.h"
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

static const uint32_t PORTAL_MS = 180000;  // sin uso, el portal se cierra y la placa reinicia para reintentar la red guardada
static const char* AP_NAME = "PowerMeter-Setup";
static WiFiManager wm;
static bool portal = false, btn_held = false;
static const int N_SCREENS = 5;
static int screen = 0;       // 0 Resumen, 1 Potencia, 2 Red, 3 Registro, 4 Diagnóstico
static bool redraw = true;
static uint32_t portal_t0 = 0;

static bool every(uint32_t& t, uint32_t ms) {
  if (millis() - t < ms) return false;
  t = millis();
  return true;
}

// BOOT (GPIO0) mantenido 3 s con la placa ya arrancada: olvida la WiFi y reinicia en el portal.
static void wifi_reset_button() {
  static uint32_t since = 0, ui = 0;
  btn_held = false;
  if (digitalRead(0) == HIGH) {
    if (since && meter::press_kind(millis() - since) == meter::Press::Short) { screen = (screen + 1) % N_SCREENS; redraw = true; }
    since = 0;
    return;
  }
  if (!since) since = millis();
  uint32_t held = millis() - since;
  btn_held = held >= 700;  // por debajo es una pulsación corta: cambia de pantalla
  if (held < 3000) {
    char b[22];
    snprintf(b, sizeof b, "Reset WiFi en %us", (unsigned)((3000 - held) / 1000 + 1));
    if (held >= 700 && every(ui, 200)) oled::text("Manten BOOT pulsado", b);
    return;
  }
  digitalWrite(LED_BUILTIN, HIGH);           // LED encendido: ya puedes soltar
  oled::text("WiFi olvidada", "Suelta BOOT");
  while (digitalRead(0) == LOW) delay(10);   // reiniciar con GPIO0 en bajo puede dejar la placa en modo grabación
  logger::stop();
  wm.resetSettings();
  ESP.restart();
}

static void start_services() {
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

// Intenta la red guardada hasta 20 s mostrando en la OLED a qué red y por qué falla.
static bool try_saved(const String& ssid) {
  WiFi.begin();
  char b[22], c[22];
  snprintf(c, sizeof c, "%.21s", ssid.c_str());
  for (uint32_t t0 = millis(); millis() - t0 < 20000 && WiFi.status() != WL_CONNECTED; delay(250)) {
    service();
    int st = WiFi.status();
    snprintf(b, sizeof b, "%2u/20 s", (unsigned)((millis() - t0) / 1000));
    oled::text("Conectando a:", c, b, meter::wifi_reason(st), meter::wifi_tip(st));
  }
  return WiFi.status() == WL_CONNECTED;
}

static void start_portal() {
  portal = true;
  portal_t0 = millis();
  wm.setConfigPortalBlocking(false);  // la OLED y la medición siguen vivas
  wm.setConfigPortalTimeout(0);       // el cierre lo controla portal_ui()
  wm.startConfigPortal(AP_NAME);
}

// Elegir la red en la placa: BOOT corto = siguiente, largo = aceptar. Solo falta la clave, en el móvil.
static meter::Net nets[16];
static int n_nets = 0, cursor = 0;
static enum { QR, LIST, CHOSEN } mode = QR;
static char head[200];  // setCustomHeadElement guarda el puntero, no copia
static char chosen[33];

static void scan_nets() {
  oled::text("Buscando redes...");
  int n = WiFi.scanNetworks();
  n_nets = 0;
  for (int i = 0; i < n && n_nets < 16; i++) {
    snprintf(nets[n_nets].ssid, sizeof nets[0].ssid, "%s", WiFi.SSID(i).c_str());
    nets[n_nets++].rssi = WiFi.RSSI(i);
  }
  WiFi.scanDelete();
  n_nets = meter::rank_nets(nets, n_nets);
  cursor = 0;
}

static void choose(const char* ssid) {
  snprintf(chosen, sizeof chosen, "%s", ssid);
  char e[110];
  meter::url_escape(e, sizeof e, ssid);
  snprintf(head, sizeof head, "<script>addEventListener('load',function(){var s=document.getElementById('s');if(s)s.value=decodeURIComponent('%s')})</script>", e);
  wm.setCustomHeadElement(head);
  mode = CHOSEN;
}

static void list_ui() {
  char row[6][22];
  const char* r[6] = {"corto:sig  largo:OK", row[0], row[1], row[2], row[3], row[4]};
  int total = n_nets + 1;                       // la última entrada vuelve a escanear
  int first = cursor < 4 ? 0 : cursor - 4;      // ventana de 5 filas con el cursor visible
  for (int i = 0; i < 5; i++) {
    int k = first + i;
    if (k >= total) { r[1 + i] = ""; continue; }
    if (k == n_nets) snprintf(row[i], 22, "%c<buscar de nuevo>", k == cursor ? '>' : ' ');
    else snprintf(row[i], 22, "%c%.15s %4d", k == cursor ? '>' : ' ', nets[k].ssid, nets[k].rssi);
  }
  oled::text(r[0], r[1], r[2], r[3], r[4], r[5]);
}

static void portal_button() {
  static uint32_t down = 0;
  if (digitalRead(0) == LOW) { if (!down) down = millis(); return; }
  if (!down) return;
  auto k = meter::press_kind(millis() - down);
  down = 0;
  if (k == meter::Press::None) return;
  if (mode != LIST) {                      // cualquier pulsación abre la lista
    scan_nets();
    mode = LIST;
  } else if (k == meter::Press::Short) {
    cursor = (cursor + 1) % (n_nets + 1);
  } else if (cursor == n_nets) {
    scan_nets();
  } else {
    choose(nets[cursor].ssid);
  }
}

static void portal_ui() {
  static uint32_t t = 0;
  if (WiFi.status() == WL_CONNECTED) {  // clave aceptada: reiniciar para arrancar los servicios limpios
    oled::text("WiFi guardada", WiFi.SSID().c_str(), "Reiniciando...");
    delay(1500);
    ESP.restart();
  }
  uint32_t used = millis() - portal_t0;
  if (used >= PORTAL_MS) ESP.restart();
  portal_button();
  if (mode == LIST) { list_ui(); return; }
  if (!every(t, 500)) return;
  char left[22], cli[22], a[13], b[13];
  snprintf(left, sizeof left, "Quedan %us", (unsigned)((PORTAL_MS - used) / 1000));
  snprintf(cli, sizeof cli, "Clientes: %d", WiFi.softAPgetStationNum());
  const char* alt = (used / 2000) % 2 ? left : cli;
  char qr[48];
  snprintf(qr, sizeof qr, "WIFI:S:%s;T:nopass;;", AP_NAME);
  if (mode == CHOSEN) {
    snprintf(a, sizeof a, "%.12s", chosen);
    snprintf(b, sizeof b, "%.12s", strlen(chosen) > 12 ? chosen + 12 : "");
    const char* l[] = {"Red elegida:", a, b, "1 Unete (QR)", "2 Navegador:", "192.168.4.1", "3 Pon clave", alt};
    oled::qr_and_text(qr, l, 8);
  } else {
    const char* l[] = {"1 Escanea QR", "2 Abre:", "192.168.4.1", "", "BOOT corto:", "elegir red", "", alt};
    oled::qr_and_text(qr, l, 8);
  }
}

static void status_ui() {
  static uint32_t t = 0;
  if (btn_held || !(every(t, 500) || redraw)) return;
  redraw = false;
  meter::Reading r[meter::N_CH];
  uint32_t age = snapshot(r);
  char l[5][22], foot[22];
  const char* o[5] = {l[0], l[1], l[2], l[3], l[4]};
  int st = WiFi.status();
  snprintf(foot, sizeof foot, "%-18s%d/%d", "BOOT corto=sig", screen + 1, N_SCREENS);
  switch (screen) {
    case 0:
      snprintf(l[0], 22, "%.13s %ddB", WiFi.SSID().c_str(), (int)WiFi.RSSI());
      snprintf(l[1], 22, "%s", st == WL_CONNECTED ? WiFi.localIP().toString().c_str() : meter::wifi_reason(st));
      meter::oled_row(l[2], 22, 'P', r[0]);
      meter::oled_row(l[3], 22, 'B', r[1]);
      meter::oled_row(l[4], 22, 'C', r[2]);
      break;
    case 1:
      snprintf(l[0], 22, "Potencia  P / B / C");
      meter::oled_pw(l[1], 22, 'P', r[0]);
      meter::oled_pw(l[2], 22, 'B', r[1]);
      meter::oled_pw(l[3], 22, 'C', r[2]);
      snprintf(l[4], 22, "B: +carga -descarga");
      break;
    case 2:
      snprintf(l[0], 22, "%.21s", WiFi.SSID().c_str());
      snprintf(l[1], 22, "Senal %d dBm", (int)WiFi.RSSI());
      snprintf(l[2], 22, "%s", st == WL_CONNECTED ? WiFi.localIP().toString().c_str() : meter::wifi_reason(st));
      snprintf(l[3], 22, "powermeter.local");
      snprintf(l[4], 22, "Mant. BOOT 3s=olvidar");
      break;
    case 3:
      snprintf(l[0], 22, "Registro: %s", logger::active ? "GRABANDO" : "parado");
      snprintf(l[1], 22, "Filas: %u", (unsigned)logger::rows);
      snprintf(l[2], 22, "Libre: %u KB", (unsigned)((logger::total_b - logger::used_b) / 1024));
      snprintf(l[3], 22, "Flash: %s", logger::mounted ? "ok" : "NO MONTADA");
      snprintf(l[4], 22, "%.21s", logger::error);
      break;
    default:
      snprintf(l[0], 22, "INA3221: %s", have_reading ? "ok" : "SIN RESPUESTA");
      snprintf(l[1], 22, "Dir 0x%02X ID 0x%04X", ina_addr, diag_id);
      snprintf(l[2], 22, "Ultimo dato: %u ms", (unsigned)age);
      snprintf(l[3], 22, "I2C err %d", diag_err);
      snprintf(l[4], 22, "FW %s heap %uK", FW, (unsigned)(ESP.getFreeHeap() / 1024));
  }
  oled::text(o[0], o[1], o[2], o[3], o[4], foot);
}

void setup() {
  pinMode(0, INPUT_PULLUP);
  digitalWrite(LED_BUILTIN, LOW);  // LED RGB apagado
  Wire.begin(4, 5);  // SDA=GPIO4, SCL=GPIO5
  oled::begin();
  oled::text("PowerMeter", FW);

  WiFi.mode(WIFI_STA);
  String ssid = wm.getWiFiSSID(true);  // red guardada ("" si no hay)
  if (ssid.length() && try_saved(ssid)) {
    WiFi.setSleep(false);              // radio siempre activa: mDNS y la web responden sin esperar a la siguiente baliza
    start_services();
  } else {
    start_portal();                    // FR-009
  }
}

void loop() {
  service();
  if (!portal) wifi_reset_button();
  if (portal) { wm.process(); portal_ui(); return; }
  static uint32_t tk = 0;
  if (millis() - tk >= KEEPALIVE_MS) { tk = millis(); keepalive(); }
  status_ui();
  server.handleClient();
}
