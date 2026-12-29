# Instalar Corintia en el Fosi DAP Neo

> **Estado.** Corintia se cargó por primera vez en un DAP Neo el 28 de diciembre de 2026,
> por el modo de recuperación: arranca, lee la tarjeta y reproduce música. La instalación
> copiando el archivo al almacenamiento interno sigue sin probarse. Corintia no es de Fosi
> Audio ni tiene su respaldo; instalarlo es bajo tu responsabilidad.

## Antes de empezar: cómo se vuelve atrás

El chip del reproductor tiene un modo de recuperación que no se puede sobrescribir, así que
siempre se puede volver a escribir un firmware. La guía completa (cómo entrar en ese modo,
la herramienta `rkdeveloptool` parcheada y el firmware oficial de Fosi) está en
[NeoDial/docs/going-back-to-stock.md](../NeoDial/docs/going-back-to-stock.md). Léela antes
de instalar nada. El firmware oficial de Fosi Audio se puede descargar, y las versiones de
NeoDial desde la 1.2.0 lo incluyen para emergencias.

## Preparar la herramienta de rescate (Linux)

```
tools/rescate.sh     # compila rkdeveloptool parcheado en .toolchain/rkdeveloptool/
```

No pide permisos de administrador para compilar. Para **usarla** sí hace falta acceso al
puerto USB: o se ejecuta con `sudo`, o se añade una regla de udev para el identificador
`2207:262d`. Con el Neo en modo de recuperación, `rkdeveloptool ld` debe listarlo y
`rkdeveloptool td` debe decir `Test Device OK.`; si no, no sigas.

## Descargar la imagen

Cada versión publicada trae los archivos ya compilados en
[Releases](https://github.com/gaiado/corintia-dap/releases/latest): `neo_slot.bin` para el
modo de recuperación, `DP3_Vnnn.IMG` para instalar desde el propio reproductor y
`SHA256SUMS.txt` para comprobarlos (`sha256sum -c SHA256SUMS.txt`). Con ellos no hace falta
compilar; la herramienta de rescate de arriba sí hace falta. En los comandos de más abajo,
cambia `build/corintia/neo_slot.bin` por donde hayas dejado el archivo descargado.

## Generar la imagen (si prefieres compilarla)

```
tools/toolchain.sh   # una vez: compilador ARM en .toolchain/ (Ubuntu/Debian, sin sudo)
./firmware.sh        # deja la imagen en build/corintia/
```

| Archivo | Para qué sirve |
|---|---|
| `build/corintia/DP3_Vnnn.IMG` | La imagen que instala el propio reproductor |
| `build/corintia/neo_slot.bin` | La misma imagen para escribirla en modo de recuperación |
| `build/corintia/SHA256SUMS.txt` | Sumas para comprobar que la copia llegó entera |

## Instalar

1. Conecta el Neo por USB con el firmware que tenga funcionando.
2. Copia `DP3_Vnnn.IMG` a la raíz del **almacenamiento interno** (no a la tarjeta microSD).
3. Expulsa la unidad, desenchufa, y apaga y enciende el Neo. El firmware lo instala y
   arranca Corintia.

Para actualizar desde Corintia se hace igual: al enchufarlo elige «Pasar archivos», copia la
imagen nueva, expulsa y desenchufa.

## Qué comprobar después

- Arranca y, la primera vez, pregunta el idioma y enseña los gestos.
- Con tarjeta, lee la música y aparece Inicio con el número de pistas.
- La rueda, OK, Vol + y −, y Power hacen lo que dice la bienvenida.
- Suena por la salida de 3,5 mm (la única del Neo).
- Al enchufarlo al ordenador aparece «Ordenador conectado».

## Instalar por el modo de recuperación (probado)

1. Apaga el Neo del todo con el botón RST (el del agujero, con una aguja). Con solo Power
   arranca normal.
2. Mantén Vol +, Vol − y OK, enchufa el cable y suelta a los 2 o 3 segundos. La pantalla
   se queda negra.
3. Comprueba la conexión, guarda lo que tiene el aparato y escribe las dos copias:

```
sudo .toolchain/rkdeveloptool/rkdeveloptool ld      # debe decir Maskrom
sudo .toolchain/rkdeveloptool/rkdeveloptool td      # debe decir Test Device OK.
sudo .toolchain/rkdeveloptool/rkdeveloptool rl 0 26624 neo_copia1.bin
sudo .toolchain/rkdeveloptool/rkdeveloptool rl 30720 26624 neo_copia2.bin
sudo .toolchain/rkdeveloptool/rkdeveloptool wl 30720 build/corintia/neo_slot.bin
sudo .toolchain/rkdeveloptool/rkdeveloptool wl 0 build/corintia/neo_slot.bin
sudo .toolchain/rkdeveloptool/rkdeveloptool rd
```

Si un `wl` se queda en `(0%)` y dice `Write LBA failed!`, la sesión se ha bloqueado:
desenchufa, pulsa RST, vuelve a entrar y repite ese mismo comando. Pasó en la primera
carga, tras dos lecturas largas en la misma sesión.

## Si no arranca

Entra en modo de recuperación (apagado, mantén Vol +, Vol − y OK y enchufa el cable) y
escribe `neo_slot.bin`, o el firmware de fábrica, en las dos copias, como explica la guía
de NeoDial enlazada arriba. Usa solo los comandos que da esa guía.
