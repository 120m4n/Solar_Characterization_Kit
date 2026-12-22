// OLED SSD1306 128x64 en el bus I2C (0x3C/0x3D). Si no hay pantalla, todo son no-ops.
// ¿Es SH1106 (1,3")? Compila con -DOLED_SH1106.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <qrcode.h>

namespace oled {

#ifdef OLED_SH1106
static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8(U8G2_R0, U8X8_PIN_NONE);
#else
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8(U8G2_R0, U8X8_PIN_NONE);
#endif
static bool present = false;

// Llamar con el bus ya iniciado (Wire.begin(4, 5)).
static void begin() {
  for (uint8_t a = 0x3C; a <= 0x3D && !present; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() != 0) continue;
    u8.setI2CAddress(a << 1);
    present = u8.begin();
  }
  if (present) { u8.setBusClock(400000); u8.setFont(u8g2_font_6x10_tf); }
}

// Hasta 6 líneas de 21 caracteres (nullptr = fin). 'lines' no se copia.
static void text(const char* l1, const char* l2 = nullptr, const char* l3 = nullptr,
                 const char* l4 = nullptr, const char* l5 = nullptr, const char* l6 = nullptr) {
  if (!present) return;
  const char* l[] = {l1, l2, l3, l4, l5, l6};
  u8.clearBuffer();
  u8.setFont(u8g2_font_6x10_tf);
  for (int i = 0; i < 6 && l[i]; i++) u8.drawUTF8(0, 10 * (i + 1), l[i]);
  u8.sendBuffer();
}

// QR a la izquierda (fondo claro: los lectores esperan módulos oscuros) y hasta 8 líneas a la derecha.
static void qr_and_text(const char* qr_text, const char* const* lines, int n) {
  if (!present) return;
  static QRCode qr;
  static uint8_t data[256];  // versión 3 necesita 67 bytes
  qrcode_initText(&qr, data, 3, ECC_LOW, qr_text);
  u8.clearBuffer();
  u8.drawBox(0, 0, 62, 62);
  u8.setDrawColor(0);
  for (uint8_t y = 0; y < qr.size; y++)
    for (uint8_t x = 0; x < qr.size; x++)
      if (qrcode_getModule(&qr, x, y)) u8.drawBox(2 + 2 * x, 2 + 2 * y, 2, 2);
  u8.setDrawColor(1);
  u8.setFont(u8g2_font_5x7_tf);
  for (int i = 0; i < n && i < 8; i++) u8.drawUTF8(66, 8 * (i + 1), lines[i]);
  u8.sendBuffer();
}

}  // namespace oled
