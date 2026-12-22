# Cableado y validación (INA3221)

Aplica igual a cada uno de los tres canales. Pines y conexiones: [pinout.md](pinout.md).

## Conectar una carga (en serie)

El INA3221 mide la corriente que pasa **a través** de IN+ → IN− de cada canal; no mide en paralelo.

```
Fuente (+) ──► IN+ ┤INA3221├ IN− ──► Carga (+)
Fuente (−) ─────────────┬──────────────► Carga (−)
                        └── GND del INA3221 y GND del ESP32-S3
```

1. Apaga la fuente y desconecta la carga.
2. Une el GND de la fuente, el de la carga, el del INA3221 y el GND del ESP32-S3 (masa común).
3. Conecta fuente(+) a IN+ e IN− a carga(+). No pongas la carga entre IN+ e IN− ni en paralelo.
4. Alimenta el ESP32-S3 por USB y el INA3221 desde 3V3 (nunca desde la fuente de la carga).
5. Antes de encender, fija la fuente a ≤ 26 V y limita la corriente a < 1,6 A.
6. Enciende la fuente y comprueba la lectura en `/` o `/nojs`.

Pruebas con resistencia: 5 V sobre 100 Ω → ~5 V, ~50 mA, ~250 mW. Corriente negativa significa carga conectada al revés.

## Validación con multímetro

Material: multímetro con precisión conocida, resistencia de potencia (p. ej. 100 Ω / 2 W y otra de 10 Ω / 5 W), fuente regulable.

| Magnitud | Cómo medir con el multímetro | Criterio |
|---|---|---|
| Voltaje | En paralelo, en los bornes de la carga (lado IN−) | Diferencia ≤ 2 % |
| Corriente | **En serie**, apagando la fuente y poniendo el multímetro en su rango de corriente (o midiendo la caída en una resistencia conocida: I = V/R) | Diferencia ≤ 2 % |
| Potencia | Calcula V × I con los valores del multímetro | Diferencia ≤ 3 % |

Procedimiento: toma 3 puntos (p. ej. 5 V/100 Ω, 12 V/100 Ω, 5 V/10 Ω), espera 5 s en cada uno y anota ambas lecturas. Registra resultados, errores y la fecha. Si el error pasa del criterio, revisa el valor real del shunt (0,1 Ω) antes de culpar al multímetro.

Notas: el INA3221 mide el voltaje de bus en IN−; la caída del shunt (hasta 0.16 V a 1.6 A) hace que V en IN+ y IN− difiera. No mezcles puntos de medida entre ambos instrumentos.

