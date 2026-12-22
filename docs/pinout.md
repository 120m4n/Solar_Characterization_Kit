# Pinout: ESP32-S3 ↔ INA3221

## Bus I2C y alimentación

| ESP32-S3 | GPIO | INA3221 (módulo) | Función |
|---|---|---|---|
| 3V3 | — | VS (o VCC) | Alimentación del sensor |
| GND | — | GND | Masa común |
| 4 | GPIO4 | SDA | Datos I2C |
| 5 | GPIO5 | SCL | Reloj I2C |

El resto de pines del módulo (VPU, PV, TC, CRI, WAR) no se usa. Los nombres cambian según el fabricante: comprueba la serigrafía.

- Alimenta el sensor desde **3V3**, no desde 5V: los pull-ups de SDA/SCL del módulo van a su alimentación y los GPIO del ESP32-S3 trabajan a 3,3 V y no toleran 5 V.
- Dirección I2C: 0x40–0x43 según A0 (GND, VS, SDA, SCL). El firmware la autodetecta y `/api/diag` la muestra.

## Pantalla OLED (opcional)

OLED I2C de 128×64 en el **mismo bus** (SDA=GPIO4, SCL=GPIO5, alimentada a 3V3). Su dirección es 0x3C (o 0x3D), distinta de las del INA3221 (0x40–0x43). El firmware la autodetecta; sin OLED funciona igual.

- Muestra el estado de la WiFi, el portal de configuración (con QR) y las 3 lecturas.
- Controlador SSD1306 por defecto. Si es una de 1,3" (SH1106) y se ve desplazada o con ruido, añade `-DOLED_SH1106` a `build_flags` en `platformio.ini`.

## Canales de medida (en serie)

| Canal del módulo | Magnitud | IN+ | IN− |
|---|---|---|---|
| CH1 | Panel | Panel (+) | Entrada (+) del controlador |
| CH2 | Batería | Salida BAT (+) del controlador | Batería (+) |
| CH3 | Carga | Salida de carga (+) del controlador | Carga (+) |

```
Panel (+) ──► CH1+ [shunt] CH1− ──► Controlador IN+
Controlador BAT+ ──► CH2+ [shunt] CH2− ──► Batería (+)
Controlador OUT+ ──► CH3+ [shunt] CH3− ──► Carga (+)

Todos los (−): panel, controlador, batería, carga, INA3221 y ESP32-S3, a la misma masa.
```

- La corriente es positiva cuando va de IN+ a IN−. En la batería, `+` = carga y `−` = descarga.
- La tensión se mide en **IN−**, respecto a GND.
- Ningún otro cable debe unir los dos lados de un shunt: la corriente lo esquivaría y el canal marcaría cero.
- Límites por canal: bus de 0 a 26 V y ±1,6 A con shunt de 0,1 Ω.
