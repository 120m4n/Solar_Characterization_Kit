# Especificación: Solar Characterization Kit (borrador v1)

> Semilla escrita a partir del resumen de `Solar_Characterization_Kit_Spec.md`. Si tienes el documento completo, sustitúyelo aquí. Lo marcado **(por definir)** no estaba en el resumen.

## Objetivo
Medir y registrar potencia en un sistema solar pequeño para decidir, con datos, si un panel o un controlador de carga comercial es descartable.

## Arquitectura
- ESP8266 (D1 mini) + INA3221 por I2C (3 canales, shunt por canal).
- Canales: **panel**, **batería**, **carga**.
- Datos por WiFi (JSON y CSV), sin depender de internet.

## Telemetría
Por canal: tensión (V), corriente (mA), potencia (mW). Más marca de tiempo y estado (`ok`, `out_of_range`, `unavailable`, como en el firmware base).

## CSV
Una fila por muestra: `t_ms, panel_v, panel_ma, panel_mw, bat_v, bat_ma, bat_mw, load_v, load_ma, load_mw` **(columnas exactas por definir)**.

## Energía
Wh = ∫ P dt, integrada por trapecios sobre las muestras; Ah análogo con la corriente.

## Métricas de eficiencia
- Eficiencia del controlador = potencia que entra a la batería y la carga / potencia del panel.
- Eficiencia de seguimiento del panel respecto a su potencia nominal **(por definir)**.

## Criterios PASS/FAIL
Para panel y controlador. **Umbrales por definir** (ejemplos a decidir: eficiencia mínima, tensión de corte de carga, corriente de reposo).

## Requisitos para el agente de programación
1. Firmware que muestree los 3 canales y sirva JSON/CSV.
2. Script de análisis que calcule Wh, eficiencia y el veredicto.
3. Pruebas de la lógica pura en el host.

## Referencias
INA3221, ESP8266, CN3791, TP4056, Waveshare (hojas de datos).

## Iteración v2 recomendada
Esquema eléctrico con shunts, rangos de corriente por canal, resolución y error del INA3221, calibración, JSON completo, integración Wh/Ah, dashboard Grafana/InfluxDB y casos de prueba para CN3791, TP4056 y BQ25570.
