# Instalar Corintia en el Fosi DAP Neo

> **Estado.** La instalación copiando el archivo al reproductor se probó el 30 de diciembre
> de 2026 sobre el firmware oficial de Fosi (V162): se instala sola y arranca Corintia. El
> modo de recuperación, desde Linux, está probado desde el 28 de diciembre. Corintia no es
> de Fosi Audio ni tiene su respaldo; instalarlo es bajo tu responsabilidad.

## Instalar (Windows, macOS o Linux, sin programas)

1. Descarga `DP3_Vnnn.IMG` de la
   [última versión](https://github.com/gaiado/corintia-dap/releases/latest).
2. Enciende el Neo y conéctalo al ordenador con un cable de datos. Aparecen dos unidades:
   una pequeña, de 40 MB, llamada **DAP Sys**, y la de tu tarjeta microSD.
3. Copia el archivo a la raíz de **DAP Sys**, sin meterlo en carpetas. No a la tarjeta: ahí
   no se instala.
4. Expulsa las unidades desde el ordenador y desenchufa el cable.
5. Apaga el Neo y enciéndelo. Se instala solo y arranca Corintia. No lo apagues mientras
   instala.

Notas:

- Si el ordenador no ve el Neo, apágalo y enciéndelo y vuelve a enchufarlo, mejor en un
  puerto del propio ordenador que en un concentrador.
- En macOS, el Finder deja junto al archivo otro oculto llamado `._DP3_Vnnn.IMG`. Si lo
  ves, bórralo.
- La música y la tarjeta no se tocan. Corintia guarda sus ajustes en la carpeta oculta
  `.echo` de la microSD.

Para actualizar desde Corintia el motor prevé lo mismo: al enchufarlo elige «Pasar
archivos», copia la imagen nueva a DAP Sys, expulsa y desenchufa. Ese paso de versión a
versión **aún no se ha probado** con Corintia.

## Qué comprobar después

- Arranca y, la primera vez, pregunta el idioma y enseña los gestos.
- Con tarjeta, lee la música y aparece Inicio con el número de pistas.
- La rueda, OK, Vol + y −, y Power hacen lo que dice la bienvenida.
- Suena por la salida de 3,5 mm (la única del Neo).
- Al enchufarlo al ordenador aparece «Ordenador conectado».

## Cómo se vuelve atrás

El chip del reproductor tiene un modo de recuperación que no se puede sobrescribir, así que
siempre se puede volver a escribir un firmware. La guía completa (cómo entrar en ese modo,
la herramienta `rkdeveloptool` parcheada y el firmware oficial de Fosi) está en
[NeoDial/docs/going-back-to-stock.md](../NeoDial/docs/going-back-to-stock.md). El firmware
oficial de Fosi Audio se puede descargar, y las versiones de NeoDial desde la 1.2.0 lo
incluyen para emergencias. Tras volver al firmware oficial, apaga y enciende el Neo una vez
antes de conectarlo al ordenador.

Lo que sigue solo hace falta para rescatar un aparato que no arranca, o si prefieres cargar
Corintia por el modo de recuperación.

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
[Releases](https://github.com/gaiado/corintia-dap/releases/latest): `DP3_Vnnn.IMG` para
instalar desde el propio reproductor, `neo_slot.bin` para el modo de recuperación y
`SHA256SUMS.txt` para comprobarlos (`sha256sum -c SHA256SUMS.txt`). Con ellos no hace falta
compilar. En los comandos de más abajo,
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
