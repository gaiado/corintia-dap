# Opciones que el motor ya soporta

Inventario de los ajustes que guarda y aplica el motor (`settings/settings.h`,
`engine/settings_store.c`) y qué hace Corintia con cada uno. Sirve para saber qué se puede
ofrecer sin escribir código nuevo en el motor.

## Las que Corintia ofrece

| Ajuste del motor | Dónde está en Corintia |
|---|---|
| `shuffle`, `repeat` | Configurar → Reproducción, y acciones de Reproduciendo |
| `gain` (baja, alta) | Configurar → Sonido → Ganancia |
| `options[OPTION_REPLAY_GAIN]` (no, pista, álbum) | Sonido → Igualar volumen |
| `balance` (25 pasos) | Sonido → Balance |
| `filter` (5 filtros del DAC) | Sonido → Filtro del DAC |
| Ecualizador (`equalizer_store`) | Sonido → Ecualizador |
| Bluetooth (`bluetooth_link`) | Sonido → Bluetooth |
| `language` | Pantalla y energía → Idioma (español, inglés, portugués, francés, alemán, italiano y chino simplificado) |
| `options[OPTION_THEME]` (solo oscuro y claro) | Esquema claro |
| `brightness` (1 a 10) | Brillo |
| `screen_timeout` (7 valores) | Apagar la pantalla |
| `auto_off` (4 valores) | Apagado automático |
| Reloj (`clock_store`) | Fecha y hora |
| `volume` | Vol + y − |
| `options[OPTION_TIME_ZONE]` (106 zonas, de cuarto en cuarto de hora) | Sistema → Fecha y hora → Zona horaria |
| `options[OPTION_USB_PROMPT]` | Sistema → Preguntar al conectar USB |
| `options[OPTION_POWER_ON]` | Sistema → Encender manteniendo |
| `start_screen` (solo Inicio y Reproduciendo) | Sistema → Al encender |
| `usb_mode`, `dac_volume` | Los guarda el motor al elegir en «Ordenador conectado» |

## Las que el motor tiene y Corintia no ofrece todavía

| Ajuste | Qué haría | Por qué no está |
|---|---|---|
| `options[OPTION_BLUETOOTH_LEVEL]` | Nivel de salida por Bluetooth | Sin aparato no se puede valorar |
| `options[OPTION_LISTEN_HISTORY]` | Historial de escucha del motor | Leerlo obliga a parar la música; Corintia cuenta las escuchas por su cuenta (`plays.c`) |
| `output` (automática, 3,5 mm, 4,4 mm) | Elegir la salida | El Neo solo tiene 3,5 mm: se deja en automática |
| `options[OPTION_LYRICS]` | Letras sí o no | Corintia lo guarda por su cuenta, activado de fábrica: el valor del motor podía venir apagado de un firmware anterior |
| `orientation` | Girar la pantalla | La interfaz es solo vertical |
| Más idiomas (`LANGUAGE_*`) | Otros idiomas | Falta traducir los textos de Corintia: un `assets/strings_<idioma>.json` y su entrada en `lang.c` y `tools/build_strings.py` |

## Las que son de la interfaz de NeoDial y no aplican

Acento, resalte, caras de Reproduciendo, Cover Flow, vista de artistas y carpetas, barra de
estado grande, velocidad de animación, teclas de volumen intercambiadas y tecla de menú:
describen la interfaz de NeoDial, no el motor.

## Lo que Corintia guarda por su cuenta

En `/.echo/corintia.bin` (`store.c`): bienvenida vista, listas circulares, carátulas en las
listas, letra en Reproduciendo, anclados a Inicio, álbumes recientes y pistas favoritas.

En `/.echo/corintia-plays.bin` (`plays.c`): cuántas veces se ha escuchado cada pista.
