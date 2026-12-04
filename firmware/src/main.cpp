#include <Arduino.h>
#include <Wire.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <WiFiManager.h>
#include <Adafruit_INA219.h>
#include "meter_logic.h"
#include "page.h"

static const uint8_t INA_ADDR = 0x40;
static const uint32_t SAMPLE_MS = 250;

Adafruit_INA219 ina(INA_ADDR);
ESP8266WebServer server(80);

meter::Reading last;
bool have_reading = false;
uint32_t last_ok_ms = 0;

static bool sensor_present() {
  Wire.beginTransmission(INA_ADDR);
  return Wire.endTransmission() == 0;
}

static void sample() {
  if (!sensor_present() || !ina.begin()) return;  // begin() reaplica la calibración tras una reconexión
  float v = ina.getBusVoltage_V();
  float ma = ina.getCurrent_mA();
  last.voltage_v = v;
  last.current_ma = ma;
  last.power_mw = meter::power_mw(v, ma);
  last_ok_ms = millis();
  have_reading = true;
}

static meter::Status current_status(uint32_t& age) {
  age = millis() - last_ok_ms;
  return have_reading ? meter::classify(last.voltage_v, last.current_ma, age)
                      : meter::Status::Unavailable;
}

static void handle_readings() {
  uint32_t age;
  meter::Status st = current_status(age);
  char buf[160];
  if (st == meter::Status::Unavailable) {
    snprintf(buf, sizeof buf,
             "{\"voltage_v\":null,\"current_ma\":null,\"power_mw\":null,\"status\":\"unavailable\",\"age_ms\":%lu}",
             (unsigned long)(have_reading ? age : 0));
  } else {
    snprintf(buf, sizeof buf,
             "{\"voltage_v\":%.3f,\"current_ma\":%.1f,\"power_mw\":%.1f,\"status\":\"%s\",\"age_ms\":%lu}",
             last.voltage_v, last.current_ma, last.power_mw, meter::status_name(st), (unsigned long)age);
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

// Texto plano key=value; sin valores si el sensor no está disponible.
static void handle_txt() {
  uint32_t age;
  meter::Status st = current_status(age);
  char buf[128];
  int n = snprintf(buf, sizeof buf, "status=%s\n", meter::status_name(st));
  if (st != meter::Status::Unavailable)
    n += snprintf(buf + n, sizeof buf - n, "voltage_v=%.3f\ncurrent_ma=%.1f\npower_mw=%.1f\n",
                  last.voltage_v, last.current_ma, last.power_mw);
  snprintf(buf + n, sizeof buf - n, "age_ms=%lu\n", (unsigned long)(have_reading ? age : 0));
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", buf);
}

// Página sin JavaScript: se renueva con meta refresh.
static void handle_nojs() {
  uint32_t age;
  meter::Status st = current_status(age);
  char buf[560];
  int n = snprintf(buf, sizeof buf,
    "<!doctype html><html><head><meta charset=\"utf-8\"><meta http-equiv=\"refresh\" content=\"2\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>Medidor</title></head>"
    "<body style=\"font-family:sans-serif;text-align:center\"><h1>Medidor</h1>");
  if (st == meter::Status::Unavailable)
    n += snprintf(buf + n, sizeof buf - n, "<h2>Sensor no disponible</h2>");
  else
    n += snprintf(buf + n, sizeof buf - n,
      "%s<h2>%.3f V</h2><h2>%.1f mA</h2><h2>%.1f mW</h2>",
      st == meter::Status::OutOfRange ? "<p><b>Fuera de rango</b></p>" : "",
      last.voltage_v, last.current_ma, last.power_mw);
  snprintf(buf + n, sizeof buf - n, "</body></html>");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html", buf);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(4, 5);  // SDA=GPIO4 (D2), SCL=GPIO5 (D1)

  WiFiManager wm;  // portal "PowerMeter-Setup" si no hay red guardada (FR-009)
  wm.setConnectTimeout(20);
  wm.autoConnect("PowerMeter-Setup");
  MDNS.begin("powermeter");

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/readings", handle_readings);
  server.on("/api/readings.txt", handle_txt);
  server.on("/nojs", handle_nojs);
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
  server.begin();
  Serial.println(WiFi.localIP());
}

void loop() {
  static uint32_t t = 0;
  if (millis() - t >= SAMPLE_MS) { t = millis(); sample(); }
  server.handleClient();
  MDNS.update();
}
