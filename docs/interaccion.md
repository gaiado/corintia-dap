# Interacción: gestos y manejo a una mano

Análisis hecho tras la primera prueba en el aparato (28 de diciembre de 2026). El problema de
partida: **volver atrás estaba en Power, y Power no se alcanza con la mano que sostiene el
reproductor.** Cada «atrás» pedía la otra mano.

## Lo que hay para pulsar

| Control | Dónde cae | ¿Con el pulgar de la mano que sostiene? |
|---|---|---|
| Rueda | Frente | Sí |
| OK | Centro de la rueda | Sí |
| Vol + y Vol − | Lateral | Con otro dedo de la misma mano, sin mirar |
| Power | Borde | No sin recolocar la mano |

Conclusión: todo lo que se usa a menudo tiene que salir de **la rueda y OK**. Power queda
para lo que se hace pocas veces (apagar, menú de energía) y como segunda vía.

## Qué gestos da un solo botón

Con OK se pueden distinguir, sin ambigüedad, estos gestos:

| Gesto | Coste | Veredicto |
|---|---|---|
| Toque | Inmediato | Abrir o reproducir. No se toca. |
| Mantener (≈0,4 s) | Media pausa | Cómodo y difícil de hacer sin querer. |
| Seguir manteniendo (≈1,8 s) | Casi dos segundos | Aceptable para algo menos frecuente. |
| Doble toque | Retrasa **todos** los toques ≈0,25 s, porque hay que esperar por si llega el segundo | Descartado: OK es el botón más usado y se sentiría lento. |
| Toque + giro | Hay que aprenderlo y no se descubre solo | Descartado. |

La rueda da dos: giro normal y giro rápido.

## Qué acciones hay que repartir

Por frecuencia de uso, de más a menos:

1. Mover el cursor — rueda.
2. Abrir o reproducir — toque de OK.
3. **Volver atrás** — se usa casi tanto como abrir.
4. Volumen — Vol + y −.
5. Cambiar de pista — mantener Vol.
6. Más acciones (cola, favoritas, ir al álbum…) — de vez en cuando.
7. Energía — rara vez.

La regla: cuanto más frecuente, más barato el gesto. Antes, «atrás» (frecuente) tenía el
gesto más caro (otra mano) y «acciones» (ocasional) tenía el segundo más barato. Estaban
cambiados.

## Esquemas considerados

| Esquema | Atrás | Acciones | Problema |
|---|---|---|---|
| A. El original | Toque de Power | Mantener OK | Dos manos para lo que más se repite |
| B. Atrás en doble toque | Doble OK | Mantener OK | Todos los toques de OK se retrasan |
| C. Fila «‹ Atrás» en cada lista | Ir arriba y pulsar | Mantener OK | En una lista de 2.500 filas no hay «arriba» cerca |
| D. **Escalera de OK** | Mantener OK y soltar | Seguir manteniendo | Hay que enseñar el segundo escalón |

Se elige **D**. Su único inconveniente se resuelve en pantalla: al llegar al primer escalón
el pie dice **«Suelta: atrás · Sigue: acciones»**. No hay que recordar nada; el aparato
dice qué va a pasar antes de que pase, y se puede elegir en ese momento.

## El esquema nuevo («una mano», de fábrica)

| Gesto | Qué hace |
|---|---|
| Rueda | Mueve el cursor |
| Giro rápido | Índice de letras, o salto de letra en letra (a elegir) |
| OK | Abre o reproduce; en Reproduciendo, pausa |
| Mantener OK y soltar | Atrás |
| Seguir manteniendo OK | Acciones |
| Vol + y − | Volumen, también con la pantalla apagada |
| Mantener Vol | Pista siguiente o anterior |
| Power | Atrás (segunda vía); en Inicio, apaga la pantalla |
| Mantener Power | Menú de energía |

Detalles que importan:

- **Atrás se decide al soltar**, no al llegar al tiempo. Así el mismo gesto puede seguir
  hasta «acciones» y no hay que acertar con una duración exacta.
- **En Inicio, atrás con OK no hace nada.** Apagar la pantalla sin querer por mantener un
  poco de más sería una sorpresa; eso sigue en Power.
- **Deshacer la cola** («Mantén OK: deshacer») usa el segundo escalón y la pista no lo
  tapa.
- **Quitar una favorita u olvidar un dispositivo Bluetooth** pasan también al segundo
  escalón. Son acciones que conviene que cuesten un poco.
- **Con la pantalla apagada** el primer gesto solo la enciende, como antes.

## Lo que se puede configurar

En Configurar → Listas y controles:

| Opción | De fábrica | Para qué |
|---|---|---|
| Atrás manteniendo OK | Sí | Apagado vuelve al esquema original: mantener OK = acciones, atrás solo en Power |
| Acciones más rápidas | No | Las acciones salen a 1,1 s en vez de 1,8 s; queda menos margen para soltar y volver atrás |
| Índice al girar rápido | Sí | Apagado: el giro rápido salta de letra en letra y la dice en el pie |
| Giro rápido más fácil | No | El giro cuenta como rápido con 5 pasos seguidos en 0,35 s (como antes) en vez de 8 en 0,45 s |
| Rueda quieta a oscuras | No | Para el bolsillo |
| OK pausa a oscuras | No | Pausar sin encender la pantalla |
| Listas circulares | Sí | El cursor da la vuelta en los extremos |

En la primera prueba en el aparato los dos escalones estaban a 0,45 s y 1 s y costaba
acertar: medio segundo no da para leer la pista y soltar. Ahora están a 0,4 s y 1,8 s, con
más de un segundo de margen para atrás. Las acciones cuestan más, pero son lo menos
frecuente.

## Qué queda sin resolver

- **Los tiempos y el umbral del giro rápido se eligieron sin el aparato en la mano.** El
  giro rápido pasó de 5 pasos seguidos en 0,35 s a 8 en 0,45 s: ahora hay que sostener la
  velocidad un tercio de vuelta y un acelerón corto no cuenta. Puede que ahora cueste
  demasiado; hay que probarlo. En el simulador las teclas del guion van demasiado
  despacio para dispararlo, así que el umbral no se ha podido medir.
- **No sé cómo lo hace Hydos exactamente.** El esquema sale del análisis de arriba y de
  la descripción «mantener un instante para ir atrás». Si Hydos tiene algún detalle que se
  echa de menos, se añade.
- **Volumen con una mano**: depende de si los botones laterales caen bajo el índice. Si
  no, una alternativa es «mantener OK y girar» para el volumen; no está hecha.
- **Pausar desde cualquier pantalla** sigue pidiendo ir a Reproduciendo (o usar «OK pausa
  a oscuras»). No hay gesto global de pausa.
