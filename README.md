# Corintia

Firmware libre para el reproductor **Fosi Audio DAP Neo**, hecho para una cosa: llegar rápido
a lo que quieres oír, aunque tengas miles de pistas, y con una sola mano.

**[Sitio web](https://gaiado.github.io/corintia-dap/)** ·
**[Descargar](https://github.com/gaiado/corintia-dap/releases/latest)** ·
[English](README.en.md)

![Capturas de Corintia](docs/capturas/todas.png)

> Corintia funciona en el aparato: arranca, lee la tarjeta y reproduce. Es un proyecto
> independiente, sin relación con Fosi Audio ni su respaldo; instalarlo es bajo tu
> responsabilidad. El modo de recuperación del Neo no se puede sobrescribir, así que siempre
> se puede volver al firmware oficial.

## Qué ofrece

- **Listas largas sin sufrir.** Índice de letras (y segunda letra), búsqueda con la rueda sin
  distinguir acentos, listas que dan la vuelta y un pie que dice dónde estás.
- **Reproduciendo, de un vistazo.** Carátula grande, etiqueta de formato que cambia de color
  según la calidad (alta resolución, sin pérdida, comprimido) y los controles a mano.
- **Letras sincronizadas** con un archivo `.lrc` junto a la pista; se encienden en las
  acciones de Reproduciendo.
- **El sonido, explicado.** Los cinco filtros del DAC CS43198 con su efecto en palabras,
  ecualizador de siete bandas y curvas paramétricas de AutoEQ desde la tarjeta
  (carpeta `EQ`), ReplayGain, ganancia, balance y volumen máximo. La pantalla **Señal**
  reúne lo que suena y lo que se le hace, con el voltaje real de la batería.
- **Gestos a tu gusto**, sin poder dejar el aparato inmanejable.
- **Menú rápido**: mantén Power y cambia la ganancia, el ecualizador, el brillo o el
  Bluetooth sin salir de la canción.
- **Siete idiomas**: español, inglés, portugués, francés, alemán, italiano y chino
  simplificado. Tema oscuro y claro.
- Reproducción sin cortes, cola, favoritas, anclados a Inicio, recientes, temporizador,
  pantalla de reposo con la hora,
  auriculares Bluetooth y modo tarjeta de sonido USB.

Reproduce FLAC, ALAC, MP3, AAC, Opus, Ogg Vorbis y WAV. **No reproduce DSD ni APE**, que el
firmware de fábrica sí admite.

## Cómo se usa

Así viene de fábrica; casi todo se puede cambiar en Configurar → Controles
([docs/interaccion.md](docs/interaccion.md)).

| Gesto | Qué hace |
|---|---|
| Girar la rueda | Mueve el cursor; en Reproduciendo, elige un control |
| OK | Abre o reproduce; en Reproduciendo, pausa |
| Mantener OK y soltar | Atrás |
| Seguir manteniendo OK | Acciones para lo elegido (se pueden quitar) |
| Power | Apaga la pantalla |
| Mantener Power | Menú rápido: ganancia, ecualizador, brillo, Bluetooth, temporizador y apagar |
| Vol + y − | Volumen |
| Mantener Vol | Pista siguiente o anterior; o volumen seguido, a elegir |

## Instalar

Sin programas ni comandos, desde Windows, macOS o Linux:

1. Descarga `DP3_Vnnn.IMG` de la
   [última versión](https://github.com/gaiado/corintia-dap/releases/latest).
2. Conecta el Neo al ordenador y copia el archivo a la raíz de la unidad pequeña, **DAP Sys**
   (40 MB). No a la tarjeta microSD.
3. Expulsa, desenchufa, y apaga y enciende el Neo. Se instala solo y arranca Corintia.

Probado sobre el firmware oficial de Fosi (V162). Los detalles, cómo volver atrás y la carga
por el modo de recuperación están en [docs/instalar.md](docs/instalar.md).

## Sitio web

La página de presentación está en [`web/`](web/) (español e inglés, sin dependencias) y se
publica sola en GitHub Pages al subir cambios a `main`. `tools/web.sh` saca sus capturas del
simulador con una biblioteca de muestra propia (`tools/web_muestra.py`), en los dos esquemas
de color, y le pone la versión de `CMakeLists.txt`. Los renders de la funda impresa en 3D
(`web/img/funda/`) salen de sus dos STL con `tools/web_funda.py`; los STL no están en el
repositorio, se descargan de
[MakerWorld](https://makerworld.com/es/models/3842763-fosi-audio-dap-neo-sliding-case).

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

Al terminar imprime cuánto ocupa cada zona de memoria del reproductor: el código ocupa unos
152 KB de 157,3 KB. Cómo instalarlo y cómo volver atrás está en
[docs/instalar.md](docs/instalar.md). La compilación es local: en GitHub solo se publica el sitio.

La línea «scenes after np_faces … OVER» de ese informe se refiere a las escenas de los
temas del motor, que Corintia no usa.

## Cómo está hecho

Corintia es una interfaz sobre el motor de [NeoDial](https://github.com/BasilSkyWalk/NeoDial)
(EchoPod), que va como submódulo de git desde [un fork](https://github.com/gaiado/NeoDial) con
dos cambios pequeños (carátulas de 144 px y la espera de la pregunta de USB). El motor pone el sonido, la
biblioteca y el acceso al aparato; `src/corintia` pone todo lo que se ve.

| Pieza | Archivos | Para qué |
|---|---|---|
| Aplicación | `app.c` | Arranque, reparto de gestos, cuándo se repinta |
| Servicios | `services.c`, `media.c` | Única puerta al motor: ajustes, biblioteca, reproductor, carátulas |
| Almacén | `store.c` | Archivo propio en la tarjeta: bienvenida vista, anclados a Inicio, recientes y pistas favoritas |
| Navegación | `nav.c`, `page.h` | Pila de páginas y hoja superpuesta; cada nivel recuerda su cursor |
| Páginas | `page_*.c` | Inicio, buscar, listas de la biblioteca, favoritas y recientes, Reproduciendo, información de pista, Configurar, ecualizador, Bluetooth, fecha y hora, bienvenida, reposo |
| Hojas | `sheet*.c` | Acciones, índice de letras, ir a una posición, menú rápido |
| Controles | `controls.c`, `input.c` | Qué gesto hace qué, según lo elegido en Configurar |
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
python3 tools/build_strings.py           # regenera los paquetes de idioma (--check los comprueba)
tools/comprobar.sh                       # todo lo que debe pasar antes de subir un cambio
tools/regresion.sh                       # pruebas de regresión en el simulador (--actualizar)
tools/rescate.sh                         # compila la herramienta de rescate (rkdeveloptool)
tools/capturas.sh                        # regenera docs/capturas
tools/web.sh                             # regenera las capturas del sitio
```

## Licencia

GPL-3.0-or-later, como el motor en el que se apoya. Ver [LICENSE](LICENSE).
Proyecto independiente, sin relación con Fosi Audio.
