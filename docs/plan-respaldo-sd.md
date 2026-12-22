# Plan: respaldo en micro SD (Waveshare Micro SD Storage Board)

**Estado: DESCARTADO. La fase 0 falló (la tarjeta no montó; demasiadas conexiones y puntos de fallo). Sustituido por `registro-flash.md`.** Se aprobaron las opciones recomendadas de la tabla de decisiones. Para continuar en otra sesión, empieza por la **Fase 0** y marca cada casilla al terminarla.

## Objetivo

Desde la interfaz gráfica, el usuario puede activar la micro SD como **sistema de respaldo**. Los datos vivos y el CSV **siguen viviendo en el navegador como origen principal**: si la SD falla o no existe, la interfaz funciona exactamente igual.

## Reglas del proyecto que aplican (ver `CLAUDE.md`)

- Antes de flashear, pedir al usuario que pulse BOOT y esperar su confirmación.
- Verificar por WiFi (`/api/sd`, `/api/diag`, `/api/readings`). **Nada de USB serie**: el usuario lo descartó.
- Repo público: no subir claves WiFi ni datos personales.
- Probar la lógica pura en el host antes de grabar: `pio test -e native`, `node test_js/*.test.js`, `python3 -m pytest analysis`.
- Si se van a lanzar más de dos agentes en paralelo, avisar antes.
- Edge en macOS necesita permiso de *Red local*; probar la interfaz en Safari.

## Decisiones aprobadas

| | Decisión |
|---|---|
| **A. Pin CS** | **GPIO10** (bus SPI por defecto del ESP32-S3; no es pin de arranque). |
| **B. Quién escribe** | **El firmware por su cuenta.** El respaldo sigue aunque se cierre o recargue la página. |
| **C. Persistencia** | **El interruptor se guarda en EEPROM**, para que el respaldo se reanude tras un corte de luz. Cada arranque crea un archivo nuevo. |
| **D. Intervalo** | **1 s por defecto**, con opciones de 250 ms, 500 ms, 1 s y 5 s. Los picos de menos de 1 s solo se ven con 250 ms. |
| **E. CSV** | **El CSV del navegador usa las columnas de la SPEC**, incluidas las `*_st`. Cierra la discrepancia anotada en el TODO del README. |
| **F. Borrar archivos** | **No en la primera versión.** Es irreversible; si se añade, con confirmación explícita. |

Requisitos de la tarjeta: **FAT32, 32 GB como máximo**, formateada por el usuario. Si no se puede montar, la interfaz lo avisa.

## Conexión

Cabecera de 9 pines según el [esquemático de Waveshare](https://files.waveshare.com/upload/8/83/Micro-SD-Storage-Board-Schematic.pdf). La placa **no tiene regulador ni adaptador de nivel: solo 3,3 V**.

| Pin | Módulo SD | Señal SPI | ESP32-S3 |
|---|---|---|---|
| 9 | 3.3V | alimentación | 3V3 |
| 8 | GND | masa | GND |
| 7 | D0 | MISO | GPIO13 |
| 6 | CMD | MOSI | GPIO11 |
| 5 | CLK | SCK | GPIO12 |
| 4 | D3 | CS | GPIO10 |
| 3 | D2 | — | sin conectar |
| 2 | D1 | — | sin conectar |
| 1 | CD | detección de tarjeta | GPIO14 |

- El I2C del INA3221 (GPIO4, GPIO5) no cambia.
- Las líneas SD ya llevan pull-ups de 10 kΩ en el módulo.
- La SD escribe con picos de unos 100 mA sobre el mismo 3V3 del INA3221. Poner un condensador de 100 µF cerca del módulo.

## Datos de partida

- ESP32-S3 (16 MB de flash; perfil DevKitC-1 de 8 MB). Sin SD: RAM 48 004 bytes, flash 924 105 bytes.
- El core del ESP32 incluye `SD`, `SPI`, `EEPROM` y `LittleFS`: sin dependencias nuevas.
- `meter_logic.h`: `csv_row()` y `CSV_HEADER` (columnas de la SPEC con estado). La SD debe reutilizarlos.
- La sesión del navegador vive solo en la página y se pierde al recargar.

## Plan de codificación (firmware)

### Fase 0: comprobación de hardware
- [ ] Confirmar la serigrafía del módulo y cablear según la tabla.
- [ ] Montar la SD con `SD.begin(CS)` y exponer `GET /api/sd` con `present`, `mounted`, `total_mb` y `free_mb`.
- [ ] Medir el consumo real de RAM y flash con la SD (mi estimación provisional: +25–35 KB de flash y +3–5 KB de RAM).
- [ ] Verificar por WiFi. Flashear **sin** `erase`, para conservar la WiFi guardada.

### Fase 1: lógica pura, probada en el host (`meter_logic`)
- [ ] Nombre de archivo: `/sck/AAAAMMDD-HHMMSS.csv` si el navegador envía la hora, o `/sck/b0001.csv` si no.
- [ ] Validación de nombres: solo se sirven archivos de `/sck/*.csv`; rechazar `..` y subcarpetas.
- [ ] Búfer de filas que vuelca cada N filas o cada 5 s.
- [ ] Cabecera igual que `/api/readings.txt`, más `start_epoch_ms`.
- [ ] Pruebas Unity en `firmware/test/test_meter_logic`.

### Fase 2: módulo SD (`firmware/src/sd_backup.h`)
- [ ] Máquina de estados: `off → mounting → logging → error` (sin tarjeta, llena, fallo de escritura).
- [ ] Reintento de montaje cada 5 s, para cuando se reinserta la tarjeta.
- [ ] Escritura por bloques, sin detener el muestreo a 250 ms ni el servidor web.
- [ ] Contador de filas perdidas.
- [ ] Interruptor e intervalo en EEPROM (1 byte de versión más los valores).

### Fase 3: endpoints
- [ ] `GET /api/sd`: estado completo (archivo actual, filas, bytes, espacio libre, error, intervalo, filas perdidas).
- [ ] `POST /api/sd/enable?epoch=…&interval=…` y `POST /api/sd/disable`.
- [ ] `GET /api/sd/files`: lista con tamaños.
- [ ] `GET /api/sd/get?f=…`: descarga el CSV en streaming.
- [ ] Todo en red local y sin autenticación, igual que el resto de la placa. Documentarlo como límite.

## Plan de cambios del frontend (`firmware/src/page.h`)

Principio: **el navegador sigue siendo el origen principal.** Gráficas, energía y descarga de CSV no dependen de la SD.

- [ ] **Indicador en la cabecera**, junto a "conectado": `SD: respaldando`, `SD: sin tarjeta`, `SD: apagada` o `SD: error`. Con icono y texto, no solo color.
- [ ] **Sección "Respaldo en micro SD" en Ajustes y validación:**
  - Interruptor "Usar la micro SD como respaldo" (`aria-pressed`).
  - Selector de intervalo (250 ms, 500 ms, 1 s, 5 s).
  - Línea de estado: archivo actual, filas escritas, MB libres, filas perdidas.
  - Avisos claros: sin tarjeta, tarjeta llena, formato no soportado.
  - Texto de ayuda: "El navegador guarda lo principal; la SD es una copia por si se pierde la página".
- [ ] **Archivos de la SD** (botón "Ver archivos"): tabla con nombre y tamaño y dos acciones:
  - **Descargar** el CSV.
  - **Cargar en la sesión**: lo lee y lo fusiona con el registro del navegador, para recuperar la sesión tras recargar. Necesita un lector de CSV en JS dentro de un bloque marcado y probado con node (como `ESTIMATE` y `CURVES`).
- [ ] **Hora:** al activar el respaldo, enviar `Date.now()` a la placa (no tiene reloj).
- [ ] **CSV del navegador** con las columnas de la SPEC, incluidas `*_st` (decisión E).
- [ ] **Sondeo** de `GET /api/sd` cada 5 s con la sección visible y cada 15 s en otras vistas.
- [ ] **Accesibilidad:** actualizar el estado con `setText` (patrón existente), `role=status`, sin color como único canal, controles con etiqueta.

## Pruebas

- **Host:** Unity para nombres, validación de rutas, búfer y cabecera. Node para el lector de CSV y el estado del panel.
- **Paridad:** `analysis/analyze.py` debe aceptar el CSV de la SD y el del navegador, y dar el mismo resultado. Añadir un caso a `analysis/test_analyze.py`.
- **Hardware, sin serie** (todo por `/api/sd`):
  - sin tarjeta;
  - tarjeta quitada durante la escritura;
  - tarjeta llena;
  - tarjeta sin FAT32;
  - corte de luz y reanudación;
  - 1 h de registro a 250 ms, comprobando que el muestreo y la web no se ralentizan.
- **Interfaz:** captura en navegador con un servidor simulado: servir `page.h` en local con un servidor simulado que responda `/api/readings` y `/api/sd` con datos sintéticos, y capturar con Edge en modo headless (así se hicieron las de `docs/img/`). El servidor de la sesión anterior no se guardó; hay que recrearlo.

## Riesgos

- **Brown-out** al escribir, por compartir 3V3 con el INA3221. Mitigación: condensador y estado `error` si falla.
- **RAM:** margen amplio, pero se mide en la fase 0 antes de seguir.
- **Hora:** si nadie abre la interfaz, los archivos llevan `b0001` y no fecha real.
- **Desgaste de la tarjeta:** mitigado con escritura por bloques.
- **Sin autenticación:** cualquiera en la red puede activar el respaldo o descargar los CSV. Coherente con el resto de la placa, pero queda documentado.

## Cierre

- [ ] Actualizar `README.md` (sección de hardware, API y TODO), `docs/SPEC.md` y las capturas de `docs/img/`.
- [ ] Commit y push a la rama; actualizar la descripción del PR #1 si sigue abierto.
