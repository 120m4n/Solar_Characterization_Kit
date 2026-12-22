# Solar Characterization Kit

Kit barato para decidir si un **panel solar** o una **placa controladora de carga comercial** (CN3791, TP4056…) sirve o se descarta.

Un **INA3221** (3 canales, I2C) mide tensión, corriente y potencia en el panel, la batería y la carga a la vez. Un **ESP32-S3** sirve los datos por WiFi y una interfaz web calcula energía, eficiencia y un veredicto **PASS / FAIL / INCONCLUSO**. Funciona sin internet: tras flashear, todo va por WiFi.

```
Panel ──[ch1]──► Controlador ──[ch2]──► Batería
                      └──────[ch3]──► Carga
```

## Interfaz

> Capturas con **datos simulados** (no son mediciones reales).

### En vivo
A dónde va la potencia del panel (batería, carga, pérdida), lecturas por canal y energía de la sesión.

![Vista En vivo](docs/img/en-vivo.png)

### Curvas
Una gráfica por elemento (panel, batería, carga), cada una con su selector de potencia, tensión o corriente. Cursor sincronizado, pausa, ventana de tiempo, curvas I-V y P-V del panel, resistencia interna, energía acumulada y eficiencia. Cada gráfica se exporta a PNG.

![Vista Curvas](docs/img/curvas.png)

### Descarga de la batería
Pensado para consumos con picos muy breves. Con la capacidad anotada proyecta hasta la tensión de corte del BMS tres escenarios: **optimista** (consumo base), **probable** (consumo medio con los picos) y **pesimista** (consumo máximo sostenido).

![Análisis de descarga](docs/img/descarga.png)

### Ajustes y validación
Presets de ensayo, datos del panel, criterios PASS/FAIL, contraste con un multímetro e informe descargable.

![Vista Ajustes y validación](docs/img/ajustes.png)

## Hardware

| Pieza | Detalle |
|---|---|
| Microcontrolador | ESP32-S3 (perfil DevKitC-1), **SDA = GPIO4, SCL = GPIO5** |
| Sensor | INA3221, dirección I2C 0x40–0x43 autodetectada (`/api/diag` la muestra) |
| Shunt | 0,1 Ω por canal: ±1,6 A máx., resolución 0,4 mA, bus 0–26 V |
| Alimentación | USB al ESP32-S3; el INA3221 desde 3V3 |

Signo de la corriente: en el panel, `+` = entrega; en la batería, `+` = carga y `−` = descarga; en la carga, `+` = consumo. Conexiones: [docs/pinout.md](docs/pinout.md). Cableado en serie y masa común: [docs/hardware-baseline.md](docs/hardware-baseline.md).

**Límites:** por debajo de ~2 mA la corriente no es fiable, por lo que la cosecha de µW (BQ25570) queda fuera. Si un ensayo supera 1,6 A, hay que cambiar el shunt a 0,05 Ω.

## Puesta en marcha

Requiere [PlatformIO](https://platformio.org/).

```
cd firmware
pio run -t upload        # compilar y grabar (si no entra sola: mantén BOOT, pulsa RESET y suelta BOOT)
```

1. En el primer arranque, la placa crea la red WiFi **`PowerMeter-Setup`** (portal WiFiManager). Conéctate, abre `192.168.4.1`, elige tu red e introduce la clave. Se guarda en la flash de la placa, **no en el repositorio**.
   Si nadie usa el portal durante 3 minutos, la placa se reinicia y reintenta la red guardada.
   Para cambiar de red: con la placa ya arrancada, mantén **BOOT** (GPIO0) 3 s hasta que se encienda el LED y suéltalo. Se borra la red guardada y vuelve `PowerMeter-Setup`. No lo pulses mientras enciendes o reinicias: la placa entra en modo grabación.
2. El ESP32-S3 solo usa **2,4 GHz**. Con una red de 5 GHz no se conecta.
   La placa mantiene la radio siempre activa (`WIFI_NONE_SLEEP`) y envía un datagrama UDP a la puerta de enlace cada 12 s. Así un punto de acceso móvil, como un iPhone, no la da de baja por inactividad. Esto sube el consumo de la radio.
3. Abre **http://powermeter.local/** (mDNS) o la IP que le dé tu router.

Si la página no carga desde un ordenador pero la placa responde a `ping`, en macOS comprueba que el navegador tenga permiso en *Ajustes del Sistema → Privacidad y seguridad → Red local*.

### Encontrar la placa en la red

**Con un script** (imprime la URL de la placa). Barre solo redes tuyas o donde tengas permiso.

```
tools/find_board.sh                                              # macOS
powershell -ExecutionPolicy Bypass -File tools\find_board.ps1    # Windows
```

Si ya sabes la red, pásala: `tools/find_board.sh 192.168.1` o `-Prefix 192.168.1`.

**A mano:**

Desde un equipo en la misma WiFi. En los ejemplos, cambia `192.168.1` y `192.168.1.50` por tu red y la IP de tu placa.

1. **Por nombre** (lo más rápido). La IP aparece entre corchetes, aunque el ping agote el tiempo de espera.
   ```powershell
   ping -4 powermeter.local
   ```
2. **Por la MAC** de tu placa (la ves en la lista de dispositivos del router). `arp -a` solo muestra equipos con los que tu PC ya habló; si no sale, haz el paso 3.
   ```powershell
   arp -a | findstr /i "aa-bb-cc-dd-ee-ff"
   ```
3. **Barrer la red** (PowerShell 7). Mira tu IP con `ipconfig`: si es `192.168.1.23`, la red es `192.168.1`. Hazlo solo en una red tuya o donde tengas permiso: en redes de empresa un barrido puede disparar alertas.
   ```powershell
   $red = "192.168.1"
   1..254 | ForEach-Object -Parallel { Test-Connection "$using:red.$_" -Count 1 -Quiet -TimeoutSeconds 1 | Out-Null } -ThrottleLimit 50
   arp -a | findstr /i "aa-bb-cc-dd-ee-ff"
   ```
4. **Confirmar que es la placa.** Debe responder con el campo `"fw"`; después abre `http://192.168.1.50/` en el navegador.
   ```powershell
   curl.exe http://192.168.1.50/api/diag
   ```

`tracert` no sirve aquí: muestra la ruta hacia una IP que ya conoces, no encuentra equipos.

En macOS o Linux: `ping powermeter.local` y luego `arp -a` (filtra por tu MAC con `grep -i`).

## API

| Ruta | Devuelve |
|---|---|
| `/` | Interfaz web (las tres vistas) |
| `/nojs` | Lecturas en HTML sin JavaScript, se refresca sola |
| `/api/readings` | JSON: `t_ms`, `age_ms` y, por canal (`panel`, `bat`, `load`), `voltage_v`, `current_ma`, `power_mw`, `status` |
| `/api/readings.txt` | CSV con la cabecera `# shunt_ohm=…,fw=…` y la fila actual |
| `/api/log` | Estado del registro en flash: `logging`, `interval_ms`, `rows`, `total`, `free`, `error` |
| `/api/log/start?epoch=…&interval=…` | `POST`. Inicia la grabación (`epoch` en segundos; intervalo 250, 500, 1000 o 5000 ms) |
| `/api/log/stop` | `POST`. Detiene la grabación |
| `/api/log/files` | Grabaciones guardadas: `f`, `t0`, `rows` |
| `/api/log/get?f=…` | Descarga una grabación como CSV |
| `/api/diag` | Estado del INA3221: versión, dirección, ID, errores y escaneo I2C |

`status` ∈ `ok`, `out_of_range`, `unavailable`. La sesión (gráficas, energía, CSV, informe) vive en el navegador: al recargar la página se pierde.

## Registro en la placa

En **En vivo → Grabar en la placa**. La placa **no graba al arrancar**: revisa el cableado y las lecturas y pulsa «Iniciar grabación». Detalles en `docs/registro-flash.md`.

## Análisis offline

`analysis/analyze.py` (Python estándar, sin dependencias) lee el CSV que descarga la interfaz, o las filas de `/api/readings.txt` concatenadas, y calcula **Wh y Ah por canal**, la **eficiencia** y el **veredicto**. Aplica los mismos criterios que la interfaz y se comprueba contra su `validate()` real.

```
python3 analysis/analyze.py solar.csv --preset cn3791
python3 analysis/analyze.py solar.csv --preset panel --voc 6.5 --pnom 3 --irr
python3 analysis/analyze.py solar.csv --preset tp4056 --off idle --json
```

- `--preset`: `cn3791`, `tp4056`, `panel` o `custom`; `--on` / `--off` activan o desactivan criterios (`eff,cut,idle,stab,pmax,voc`) y hay una opción por cada umbral (`--eff-min`, `--cut-v`, …).
- Una fila con algún `*_st` distinto de `ok` se descarta y cuenta como evento de estabilidad; un hueco de más de 5 s no se integra.
- Si el CSV no trae columnas `*_st` (exportaciones antiguas), la estabilidad queda inconclusa, salvo que haya huecos.
- Código de salida: `0` PASS, `1` FAIL, `3` INCONCLUSO (`2` para errores de uso), útil en scripts.

## Pruebas

```
cd firmware
pio test -e native                 # lógica pura en C++ (Unity, requiere gcc)
for f in test_js/*.test.js; do node $f; done   # validación, estimación de descarga, curvas
cd .. && python3 -m pytest analysis             # análisis offline (la paridad con la interfaz necesita node)
```

## Estructura

```
firmware/src/main.cpp            muestreo, WiFi, endpoints
firmware/src/page.h              interfaz web completa (HTML + JS embebido)
firmware/lib/meter_logic/        conversiones y formato JSON/CSV, probado en el host
firmware/test/                   pruebas Unity
firmware/test_js/                pruebas de la lógica JS de la interfaz
analysis/analyze.py               análisis offline del CSV (Wh/Ah, η, veredicto)
analysis/test_analyze.py         pytest, con comparación contra el validate() de la interfaz
docs/SPEC.md                     especificación, canales, CSV, criterios PASS/FAIL
docs/pinout.md                   conexiones ESP32-S3 ↔ INA3221
docs/hardware-baseline.md        cableado y validación con multímetro
```

Origen del firmware base: https://github.com/120m4n/ina_esp8266_meter (privado).

## TODO

**Validación con datos reales**
- [ ] Probar con una descarga real: toque en móvil, teclado, botones PNG, informe con gráficas, resistencia interna (necesita variar la corriente de la batería más de 20 mA) y análisis de descarga de más de 1 min.
- [ ] Validar el INA3221 con multímetro (objetivo: V ≤ 2 %, I ≤ 2 %, P ≤ 3 %) con el procedimiento de `docs/hardware-baseline.md`.
- [ ] Ensayos de referencia de 30 min a 1 Hz a pleno sol: CN3791, TP4056 y panel solo.
- [ ] Confirmar con esas medidas los umbrales PASS/FAIL de `docs/SPEC.md`, hoy marcados como **[propuesta]**.

**Análisis**
- [x] Script `analysis/` (Python) que lee el CSV y calcula Wh/Ah, η y el veredicto, con pytest (requisito 2 de la SPEC).
- [ ] Probar `analysis/analyze.py` con un CSV real de un ensayo (hoy solo con datos sintéticos).
- [ ] Curva tensión → carga restante específica de la celda en vez de la genérica Li-ion 1S.
- [ ] Hacer el escenario pesimista robusto a un pico espurio de una sola muestra.

**Firmware y datos**
- [x] Guardar los datos en la flash de la placa, a petición desde la interfaz (`docs/registro-flash.md`).
- [ ] Probar el registro en la placa: 1 h seguida, corte de luz y memoria llena.
- [ ] Alinear la SPEC con la implementación: el firmware muestrea cada 250 ms (la SPEC dice 1 Hz).
- [ ] Declarar el shunt usado en la cabecera del CSV descargado si se cambia a 0,05 Ω.

**Más adelante**
- [ ] Cosecha de µW (BQ25570) con otro sensor de menor corriente mínima.
- [ ] Pruebas automáticas de la interfaz en un navegador (hoy solo está cubierta la lógica pura).

## Reglas del repositorio

Repo público: no subir claves WiFi ni datos personales. Las credenciales de la red se guardan solo en la flash de la placa.
