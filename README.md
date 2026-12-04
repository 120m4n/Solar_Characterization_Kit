# Solar Characterization Kit

Kit barato para decidir si un **panel solar** o una **placa controladora de carga comercial** (CN3791, TP4056, BQ25570…) sirve o se descarta.

Idea central: un **INA3221** (3 canales, I2C) mide tensión, corriente y potencia en panel, batería y carga a la vez; un **ESP8266** registra y sirve los datos por WiFi; el análisis calcula Wh y eficiencia y emite un veredicto **PASS/FAIL**.

```
Panel ──[ch1]──► Controlador ──[ch2]──► Batería
                      └──────[ch3]──► Carga
```

## Estado

Fase de especificación. `firmware/` es la base heredada del medidor de un canal (ESP8266 + INA219) y **aún no usa el INA3221**.

| Qué | Dónde |
|---|---|
| Especificación del kit | [docs/SPEC.md](docs/SPEC.md) |
| Cableado y validación heredados | [docs/hardware-baseline.md](docs/hardware-baseline.md) |
| Firmware base (INA219, 1 canal) | [firmware/](firmware/) |

## Firmware base

Servidor web en el ESP8266 con portal WiFi (`PowerMeter-Setup`), página multímetro/gráfica, `/api/readings` (JSON), `/api/readings.txt` y `/nojs`. Lógica pura probada en el host.

```
cd firmware
pio run -t upload        # grabar
pio test -e native       # pruebas (requiere gcc)
```

Origen: https://github.com/120m4n/ina_esp8266_meter (privado).
