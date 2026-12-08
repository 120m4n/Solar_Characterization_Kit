# Plan: respaldo en micro SD (Waveshare Micro SD Storage Board)

**Estado: plan aprobado, sin implementar.** Se aprobaron las opciones recomendadas de la tabla de decisiones. Para continuar en otra sesión, empieza por la **Fase 0** y marca cada casilla al terminarla.

## Objetivo

Desde la interfaz gráfica, el usuario puede activar la micro SD como **sistema de respaldo**. Los datos vivos y el CSV **siguen viviendo en el navegador como origen principal**: si la SD falla o no existe, la interfaz funciona exactamente igual.

## Reglas del proyecto que aplican (ver `CLAUDE.md`)

- Antes de flashear, pedir al usuario que pulse FLASH y esperar su confirmación.
- Verificar por WiFi (`/api/sd`, `/api/diag`, `/api/readings`). **Nada de USB serie**: el usuario lo descartó.
- Repo público: no subir claves WiFi ni datos personales.
- Probar la lógica pura en el host antes de grabar: `pio test -e native`, `node test_js/*.test.js`, `python3 -m pytest analysis`.
- Si se van a lanzar más de dos agentes en paralelo, avisar antes.
- Edge en macOS necesita permiso de *Red local*; probar la interfaz en Safari.

## Decisiones aprobadas

| | Decisión |
|---|---|
| **A. Pin CS** | **D4 (GPIO2)**. D8 (GPIO15) debe estar a 0 al arrancar y un pull-up del módulo en CS impediría el arranque. Efecto secundario: el LED azul parpadea al escribir. |
| **B. Quién escribe** | **El firmware por su cuenta.** El respaldo sigue aunque se cierre o recargue la página. |
| **C. Persistencia** | **El interruptor se guarda en EEPROM**, para que el respaldo se reanude tras un corte de luz. Cada arranque crea un archivo nuevo. |
| **D. Intervalo** | **1 s por defecto**, con opciones de 250 ms, 500 ms, 1 s y 5 s. Los picos de menos de 1 s solo se ven con 250 ms. |
| **E. CSV** | **El CSV del navegador usa las columnas de la SPEC**, incluidas las `*_st`. Cierra la discrepancia anotada en el TODO del README. |
| **F. Borrar archivos** | **No en la primera versión.** Es irreversible; si se añade, con confirmación explícita. |

Requisitos de la tarjeta: **FAT32, 32 GB como máximo**, formateada por el usuario. Si no se puede montar, la interfaz lo avisa.

## Conexión

| Módulo SD | D1 mini | GPIO | Nota |
|---|---|---|---|
| VCC | 3V3 | — | El módulo admite 3,3 V o 5 V; con 3V3 el nivel lógico es seguro |
| GND | G | — | Masa común con el INA3221 |
| SCLK | D5 | 14 | SPI por hardware |
| MISO | D6 | 12 | SPI por hardware |
| MOSI | D7 | 13 | SPI por hardware |
| CS | D4 | 2 | Ver decisión A |

- El I2C del INA3221 (D2 = GPIO4, D1 = GPIO5) no cambia ni choca con nada.
- **Pendiente de confirmar:** los nombres de pines (VCC, GND, MISO, MOSI, SCLK, CS) los di por la documentación habitual de Waveshare. Compruébalos contra la serigrafía de la placa antes de cablear.
- La SD escribe con picos de unos 100 mA sobre el mismo 3V3 del INA3221. Poner un condensador de 100 µF cerca del módulo.

## Datos de partida (medidos antes de planificar)

- Firmware en la rama `feat/ina3221-3-canales`: RAM 39,0 % (31 980 de 81 920 bytes), flash 40,8 % (426 027 de 1 044 464 bytes).
- El core del ESP8266 ya incluye `SD`, `SPI`, `EEPROM` y `LittleFS`: **no hace falta ninguna dependencia nueva** en `platformio.ini`.
- `firmware/src/main.cpp`: muestreo cada `SAMPLE_MS = 250`, `snapshot()` devuelve las lecturas actuales, endpoints `/`, `/nojs`, `/api/readings`, `/api/readings.txt`, `/api/diag`.
- `firmware/lib/meter_logic/meter_logic.h`: `csv_row()` y `CSV_HEADER` (columnas de la SPEC con estado). La SD debe reutilizarlos.
- El CSV que descarga la interfaz hoy no incluye las columnas `*_st` (se corrige en la fase 3).
- La sesión del navegador (`log`, energía, gráficas) vive solo en la página y se pierde al recargar.

## Plan de codificación (firmware)

### Fase 0: comprobación de hardware
- [ ] Confirmar la serigrafía del módulo y cablear según la tabla.
- [ ] Montar la SD con `SD.begin(CS)` y exponer `GET /api/sd` con `present`, `mounted`, `total_mb` y `free_mb`.
- [ ] Medir el consumo real de RAM y flash con la SD (mi estimación provisional: +25–35 KB de flash y +3–5 KB de RAM).
- [ ] Verificar por WiFi. Flashear **sin** `erase`, para conservar la WiFi `APTO1005`.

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

## Estado del repositorio al escribir este plan

- Rama `feat/ina3221-3-canales`, con el PR #1 abierto hacia `main`.
- Último commit subido: `9746914` (README con capturas y TODO).
- **Sin commitear:** `analysis/` (script de análisis y pytest), los cambios de `README.md` que lo documentan y `.gitignore`. Conviene commitearlos antes de empezar la fase 0.
