# Corintia

Firmware alternativo para el reproductor **Fosi Audio DAP Neo**: un reproductor de música
directo, pensado para moverse rápido por bibliotecas grandes con una rueda y un botón.

![Capturas del simulador](docs/capturas/todas.png)

> Estado: en desarrollo. Funciona en el simulador; **todavía no se ha probado en el aparato**.

## Sitio web

La página de presentación está en [`web/`](web/) (español e inglés, sin dependencias):
`python3 -m http.server --directory web` la sirve en local. `tools/web.sh` saca sus capturas
del simulador con una biblioteca de muestra propia (`tools/web_muestra.py`), ampliadas cuatro
veces y en los dos esquemas de color (la página tiene modo claro y oscuro), y le pone la
versión de `CMakeLists.txt`. Los renders de la funda impresa en 3D (`web/img/funda/`) salen de sus
dos STL con `tools/web_funda.py`; los STL no están en el repositorio, se descargan de MakerWorld.

## Cómo se usa

| Gesto | Qué hace |
|---|---|
| Girar la rueda | Mueve el cursor |
| Girar rápido | Abre el índice de letras (en listas ordenadas por nombre) |
| OK | Abre o reproduce; en Reproduciendo, pausa |
| Mantener OK | Acciones para la fila elegida; con el aviso «Cola nueva» a la vista, deshace |
| Power | Atrás; en Inicio apaga la pantalla |
| Mantener Power | Menú de energía |
| Vol+ / Vol− | Volumen; mantenidos, pista siguiente o anterior |

## Probarlo en Linux

```bash
./sim.sh            # biblioteca de demostración (no suena)
./sim.sh grande     # 1200 pistas de prueba que sí suenan
./sim.sh ~/Música   # tu propia música
```

Hace falta `cmake`, un compilador de C y SDL2. En el simulador: flechas o rueda del ratón
para girar, Intro para OK, P para Power, + y − para el volumen.

## Compilar el firmware

```
tools/toolchain.sh   # una vez: deja el compilador ARM en .toolchain/ (Ubuntu/Debian, sin sudo)
./firmware.sh        # compila y deja la imagen en build/corintia/
```

Al terminar imprime cuánto ocupa cada zona de memoria del reproductor. Con GCC 14.2 el
código ocupa unos 143 KB de 157,3 KB. El firmware **no se ha probado todavía en el aparato**;
cómo instalarlo y cómo volver atrás está en [docs/instalar.md](docs/instalar.md).

La línea «scenes after np_faces … OVER» de ese informe se refiere a las escenas de los
temas del motor, que Corintia no usa.

## Cómo está hecho

Corintia es una interfaz sobre el motor de [NeoDial](https://github.com/BasilSkyWalk/NeoDial)
(EchoPod), que va como submódulo de git y no se modifica. El motor pone el sonido, la
biblioteca y el acceso al aparato; `src/corintia` pone todo lo que se ve.

| Pieza | Archivos | Para qué |
|---|---|---|
| Aplicación | `app.c` | Arranque, reparto de gestos, cuándo se repinta |
| Servicios | `services.c`, `media.c` | Única puerta al motor: ajustes, biblioteca, reproductor, carátulas |
| Almacén | `store.c` | Archivo propio en la tarjeta: bienvenida vista, anclados a Inicio, recientes y pistas favoritas |
| Navegación | `nav.c`, `page.h` | Pila de páginas y hoja superpuesta; cada nivel recuerda su cursor |
| Páginas | `page_*.c` | Inicio, buscar, listas de la biblioteca, favoritas y recientes, Reproduciendo, información de pista, Configurar, ecualizador, Bluetooth, fecha y hora, bienvenida, reposo |
| Hojas | `sheet*.c` | Acciones, índice de letras, ir a una posición, energía |
| Componentes | `list.c`, `chrome.c`, `notice.c` | Lista, cabecera y pie, avisos y volumen |
| Dibujo | `draw.c`, `theme.c` | Primitivas, el sistema de medidas y los esquemas oscuro y claro |
| USB | `usb.c` | Pantalla para elegir qué hacer al enchufarlo al ordenador y controles como tarjeta de sonido |
| Idioma | `lang.c`, `strings_keys.c` | Los textos están en español en el código y pasan por `tr()`; cada idioma es un paquete de la imagen (`assets/lang/`) que `tools/build_strings.py` genera desde `assets/strings_<idioma>.json` |
| Generado | `fonts.c`, `icons.c` | Tipografía Inter e iconos; salen de `tools/build_assets.py` |

Dos reglas sostienen el diseño:

- **Preparar y luego pintar.** La pantalla se pinta por tiras de 16 filas, así que cada
  página lee del motor una vez por fotograma (`prepare`) y pinta solo desde esa copia (`draw`).
- **Sin memoria dinámica.** Todo el estado es estático y de tamaño fijo.

El diseño de las pantallas está en [diseno/pantallas.html](diseno/pantallas.html).

## Herramientas

```bash
python3 -m venv .venv && .venv/bin/pip install fonttools pillow
.venv/bin/python tools/build_assets.py   # regenera fuentes e iconos
python3 tools/build_strings.py           # regenera la tabla de traducciones (--check la comprueba)
tools/comprobar.sh                       # todo lo que debe pasar antes de subir un cambio
tools/rescate.sh                         # compila la herramienta de rescate (rkdeveloptool)
tools/capturas.sh                        # regenera docs/capturas
```

## Licencia

GPL-3.0-or-later, como el motor en el que se apoya. Ver [LICENSE](LICENSE).
Proyecto independiente, sin relación con Fosi Audio.
