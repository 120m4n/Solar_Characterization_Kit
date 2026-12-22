# Especificación: Solar Characterization Kit (v2)

> Los valores marcados **[propuesta]** son decisiones por defecto a confirmar con las medidas reales; cámbialos aquí y el resto del kit (`plan.md`, `tasks.md`) los hereda.

## Objetivo
Medir y registrar potencia en un sistema solar pequeño para decidir, con datos, si un panel o un controlador de carga comercial es descartable.

## Arquitectura
ESP32-S3 (SDA=GPIO4, SCL=GPIO5) + INA3221 (I2C 0x40–0x43 autodetectado; tu placa responde en 0x41). Datos por WiFi (JSON y CSV), sin internet.

```
Panel ──[ch1]──► Controlador ──[ch2]──► Batería
                      └──────[ch3]──► Carga
```

## Canales, shunts y rangos [propuesta]
| Ch | Punto | Signo de corriente | Rango esperado |
|---|---|---|---|
| 1 | panel | + = el panel entrega | 0–22 V, 0–1.6 A |
| 2 | batería | + = carga, − = descarga | 2.5–4.5 V (1S), ±1.6 A |
| 3 | carga | + = consumo | 0–6 V, 0–1.6 A |

- Shunt 0.1 Ω por canal (el de las placas comunes) → ±163.8 mV ⇒ **±1.638 A máx.**, resolución 40 µV/0.1 Ω = **0.4 mA**. Tensión de bus 0–26 V, 8 mV/LSB.
- Si un ensayo supera 1.6 A, cambiar el shunt a 0.05 Ω (3.2 A, 0.8 mA) y declararlo en la cabecera del CSV.
- Muestreo 1 Hz, promediado interno 16 muestras, conversión 1.1 ms. Ver `hardware-baseline.md` para cableado en serie y masa común.
- Error objetivo tras validar con multímetro: V ≤ 2 %, I ≤ 2 %, P ≤ 3 % (procedimiento de `hardware-baseline.md`).
- **Límite del sensor:** por debajo de ~2 mA (5 LSB) la corriente no es fiable. Por tanto **BQ25570 y cosecha de µW quedan fuera del MVP** (fase posterior con otro sensor).

## Telemetría
Por canal: `v` (V), `ma` (mA, con signo), `mw` (mW), `st` ∈ {`ok`, `out_of_range`, `unavailable`}. Más `t_ms` (ms desde arranque, monótono). El script de análisis añade hora de pared al descargar.

## CSV [propuesta]
UTF-8, separador `,`, punto decimal, `\n`. Primera línea de comentario `# shunt_ohm=0.1,fw=<ver>`; segunda, cabecera:

`t_ms,panel_v,panel_ma,panel_mw,panel_st,bat_v,bat_ma,bat_mw,bat_st,load_v,load_ma,load_mw,load_st`

Tensiones con 3 decimales, corrientes y potencias con 1. Una fila por muestra; `st != ok` ⇒ el análisis descarta la fila y la cuenta.

Registro en la placa: bajo orden explícita (nunca al arrancar), en flash interna, descargable como este mismo CSV con `t0` en el comentario. Ver `registro-flash.md`.

## Energía
Wh = ∫P dt por trapecios sobre filas válidas (mW·h/1000); Ah análogo con mA. Huecos > 5 s no se integran (se reportan como `gap_s`).

## Eficiencia
- η_ctrl = (Wh_bat_carga + Wh_load) / Wh_panel, con Wh_bat_carga = ∫max(P_bat,0)dt. Las tres energías se integran **solo en los tramos sin aporte de la batería** (P_panel > 50 mW e I_bat ≥ −2 mA): si la batería alimenta la carga, dividir entre el panel da más del 100 %. Solo se calcula el veredicto si Wh_panel de esos tramos ≥ 0.2 Wh.
- η_panel = P_max medida / P_nominal (solo con irradiancia ≥ ~800 W/m², ver abajo).

## Dispositivos bajo prueba [propuesta]
Batería de referencia: **Li-ion/LiPo 1S**, 4.2 V de corte, ≥ 1000 mAh. Panel de referencia: el que se ensaye, 5–6 V nominal.
| DUT | Tipo | Notas |
|---|---|---|
| CN3791 | MPPT, 1S | En alcance |
| TP4056 | lineal, 1S | En alcance; η teórica ≈ Vbat/Vpanel |
| BQ25570 | cosecha µW | Fuera de MVP (límite 2 mA) |
| Panel solo | — | Curva P(V) con carga variable |

Ensayo: mínimo **30 min a 1 Hz** a pleno sol (o lámpara fija), batería entre 3.3 y 4.0 V al inicio, carga constante conectada en ch3 (p. ej. resistencia 100 Ω).

## Criterios PASS/FAIL [propuesta]
Un DUT es **PASS** solo si cumple todos; si no, **FAIL** con el criterio que falló. Si hay datos insuficientes, **INCONCLUSO**.
| Criterio | Controlador (CN3791) | Controlador (TP4056) | Panel |
|---|---|---|---|
| Eficiencia η_ctrl | ≥ 85 % | ≥ 0.9 × (Vbat/Vpanel) medio | — |
| Tensión de corte batería | 4.20 ± 0.05 V | 4.20 ± 0.05 V | — |
| Corriente de reposo (panel a 0 V, bat→ctrl) | ≤ 2 mA (límite medible) | ≤ 2 mA | — |
| Estabilidad (sin reinicios ni `out_of_range`) | 0 eventos | 0 eventos | — |
| P_max / P_nominal | — | — | ≥ 70 % |
| Voc vs ficha | — | — | ± 10 % |
Irradiancia: sin piranómetro, el criterio de panel solo se aplica a mediodía solar con cielo despejado (±2 h) o con celda de referencia; si no, INCONCLUSO.

## Requisitos para el agente de programación
1. Firmware: muestrear 3 canales, JSON (`/api/readings`) y CSV (`/api/readings.txt`).
2. `analysis/`: script que lee el CSV, calcula Wh/Ah, η y el veredicto con la tabla anterior.
3. Pruebas de lógica pura en host (Unity en firmware, pytest en análisis).

## Referencias
INA3221, ESP32-S3, CN3791, TP4056, BQ25570, Waveshare (hojas de datos).
