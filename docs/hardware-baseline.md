# Base heredada (INA219, 1 canal)

Lo aprendido con el medidor de un canal; aplica igual a cada canal del INA3221.

## Conectar una carga (en serie)

El INA219 mide la corriente que pasa **a través** de VIN+ → VIN−; no mide en paralelo.

```
Fuente (+) ──► VIN+ ┤INA219├ VIN− ──► Carga (+)
Fuente (−) ─────────────┬──────────────► Carga (−)
                        └── GND del INA219 y GND del ESP8266
```

1. Apaga la fuente y desconecta la carga.
2. Une el GND de la fuente, el de la carga, el del INA219 y el GND del ESP8266 (masa común).
3. Conecta fuente(+) a VIN+ y VIN− a carga(+). No pongas la carga entre VIN+ y VIN− ni en paralelo.
4. Alimenta el ESP8266 por USB y el INA219 desde 3V3 (nunca desde la fuente de la carga).
5. Antes de encender, fija la fuente a ≤ 26 V y limita la corriente a < 2 A.
6. Enciende la fuente y comprueba la lectura en `/` o `/nojs`.

Pruebas con resistencia: 5 V sobre 100 Ω → ~5 V, ~50 mA, ~250 mW. Corriente negativa significa carga conectada al revés.

## Validación con multímetro

Material: multímetro con precisión conocida, resistencia de potencia (p. ej. 100 Ω / 1 W y otra de 10 Ω / 5 W), fuente regulable.

| Magnitud | Cómo medir con el multímetro | Criterio |
|---|---|---|
| Voltaje | En paralelo, en los bornes de la carga (lado VIN−) | Diferencia ≤ 2 % |
| Corriente | **En serie**, apagando la fuente y poniendo el multímetro en su rango de corriente (o midiendo la caída en una resistencia conocida: I = V/R) | Diferencia ≤ 2 % |
| Potencia | Calcula V × I con los valores del multímetro | Diferencia ≤ 3 % |

Procedimiento: toma 3 puntos (p. ej. 5 V/100 Ω, 12 V/100 Ω, 5 V/10 Ω), espera 5 s en cada uno y anota ambas lecturas. Registra resultados, errores y la fecha. Si el error pasa del criterio, revisa el shunt real y la calibración (32 V / 2 A) antes de culpar al multímetro.

Notas: el INA219 mide el voltaje de bus en VIN−; la caída del shunt (hasta 0.2 V a 2 A) hace que V en VIN+ y VIN− difiera. No mezcles puntos de medida entre ambos instrumentos.

