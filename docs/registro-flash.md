# Registro en la flash interna

Sustituye al plan de micro SD (`plan-respaldo-sd.md`, descartado). Sin cableado adicional.

## Uso
1. Cablear y comprobar las lecturas en **En vivo**.
2. Elegir intervalo y pulsar **Iniciar grabación**. La hora la envía el navegador.
3. **Detener** y descargar el CSV, o cargarlo en **Curvas**.

La placa **nunca graba al arrancar**. Tras un reinicio o corte de luz queda detenida.

## Diseño
- LittleFS en la partición `large_spiffs_16MB` (~6,9 MB): unos 5 días a 1 s.
- 16 bytes por muestra: `t_ms` y los registros crudos de tensión y shunt de los 3 canales. Binario, sin base64.
- Cada fila es el **promedio** de las lecturas (cada 250 ms) del intervalo; a 250 ms es la lectura tal cual. Si una lectura sale de rango, se guarda esa, sin promediar.
- Se escribe cada 60 s: un corte pierde como mucho ese minuto.
- Un archivo por inicio (`<epoch>.bin`), y otro cada 24 h o 86 400 muestras.
- Memoria llena: se borra la grabación más antigua. No hay borrado manual.
- Las muestras sin lectura del sensor no se guardan; quedan como hueco en `t_ms`.
- Sin autenticación: cualquiera en la red puede iniciar, detener o descargar.

## Desgaste
Estimado para 100 000 ciclos por sector (valor habitual, no verificado en este chip): con escritura cada 60 s, más de 100 años de uso continuo.

## Filtro de Kalman (aprobado, pendiente)
Opción elegida: grabar sin filtrar y filtrar al ver o descargar. PASS/FAIL y energía usan datos sin filtrar.
- [ ] Fase 0: medir el ruido real (10 min a 250 ms, testbed estable y con un cambio de carga) y decidir si hace falta.
- [ ] Fase 1: función pura en la página, con pruebas.
- [ ] Fase 2: casilla "Suavizado (Kalman)" en Curvas, apagada por defecto.
- [ ] Fase 3: descarga aparte del CSV filtrado (`filtro=kalman`).

## Por verificar en la placa
- [x] Montaje y espacio (`/api/log`).
- [x] Grabar, detener y descargar; pasar el CSV por `analysis/analyze.py`.
- [ ] Reiniciar durante la grabación.
- [ ] 1 h seguida, y memoria llena.
