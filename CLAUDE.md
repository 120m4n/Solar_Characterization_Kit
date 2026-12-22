# Contexto para Claude Code

Proyecto: Solar Characterization Kit. Idea central: usar un INA3221 para sensar potencia y validar si un panel solar o un controlador comercial es descartable.

## Léelo primero
- `docs/SPEC.md`: objetivo, topología, telemetría, CSV, Wh, criterios PASS/FAIL.
- `docs/pinout.md`: conexiones ESP32-S3 ↔ INA3221 y canales.
- `docs/hardware-baseline.md`: cableado en serie y validación con multímetro.

## Estado
- `firmware/` mide 3 canales con INA3221 (panel, batería, carga): I2C autodetectado en 0x40–0x43, SDA=GPIO4, SCL=GPIO5.
- WiFiManager + mDNS `powermeter.local`, endpoints `/`, `/nojs`, `/api/readings`, `/api/readings.txt`, `/api/diag`, `page.h` (UI), `meter_logic.h` con pruebas Unity en host.
- `analysis/analyze.py`: Wh/Ah, eficiencia y veredicto desde el CSV.
- Pendientes: sección TODO de `README.md`.

## Reglas
- Repo público: no subir claves WiFi ni datos personales.
- Probar la lógica pura en el host (`pio test -e native`) antes de grabar.
- Antes de flashear la placa, pedir al usuario que pulse el botón BOOT (modo grabación) y esperar su confirmación.
