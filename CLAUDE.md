# Contexto para Claude Code

Proyecto: Solar Characterization Kit. Idea central: usar un INA3221 para sensar potencia y validar si un panel solar o un controlador comercial es descartable.

## Léelo primero
- `docs/SPEC.md`: objetivo, topología, telemetría, CSV, Wh, criterios PASS/FAIL.
- `docs/hardware-baseline.md`: lo aprendido con el INA219 (cableado en serie, validación con multímetro).

## Estado
- `firmware/` es el medidor de 1 canal con INA219 (Adafruit_INA219, dir 0x40, SDA=GPIO4, SCL=GPIO5). Funciona, pero hay que portarlo a INA3221 (3 canales).
- Lo reutilizable tal cual: WiFiManager + mDNS `powermeter.local`, endpoints `/`, `/nojs`, `/api/readings`, `/api/readings.txt`, `page.h` (UI), `meter_logic.h` con pruebas Unity en host.

## Próximos pasos sugeridos
1. Portar el muestreo a INA3221 (3 canales: panel, batería, carga) y ampliar el JSON/CSV.
2. Integrar Wh y Ah en el firmware o en un script de análisis.
3. Implementar los criterios PASS/FAIL de `docs/SPEC.md` (los umbrales están por definir).

## Reglas
- Repo público: no subir claves WiFi ni datos personales.
- Probar la lógica pura en el host (`pio test -e native`) antes de grabar.
- Antes de flashear la placa, pedir al usuario que pulse el botón FLASH y esperar su confirmación.
