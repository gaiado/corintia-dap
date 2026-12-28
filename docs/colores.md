# Colores

Corintia usa los esquemas **Breeze Dark** y **Breeze Light** de KDE. Los valores se
contrastaron el 28 de diciembre de 2026 con los archivos oficiales
(`colors/BreezeDark.colors` y `colors/BreezeLight.colors` del repositorio `plasma/breeze`).
Están en `src/corintia/theme.c`.

| Papel en Corintia | Papel en Breeze | Oscuro | Claro |
|---|---|---|---|
| Fondo de las listas (`view`) | View · BackgroundNormal | `#141618` | `#ffffff` |
| Cabecera y pie (`header`) | Header · BackgroundNormal | `#292c30` | `#dee0e2` |
| Hojas y paneles (`panel`) | Window · BackgroundNormal | `#202326` | `#eff0f1` |
| Texto (`text`) | ForegroundNormal | `#fcfcfc` | `#232629` |
| Texto secundario (`dim`) | ForegroundInactive | `#a1a9b1` | `#5d646b` * |
| Selección y progreso (`accent`) | DecorationFocus | `#3daee9` | `#1d8fd1` * |
| Aviso (`warning`) | ForegroundNeutral | `#f67400` | `#c35a00` * |
| Error (`error`) | ForegroundNegative | `#da4453` | `#c02b3b` * |

\* **Desviaciones a propósito, solo en el esquema claro.** Breeze Light da `#707d8a` para el
texto secundario y los mismos azul, naranja y rojo que el oscuro. Sobre blanco, en una
pantalla de 2 pulgadas y con letra de 12 px, esos tonos quedan flojos, así que Corintia los
oscurece un paso. Hay que confirmarlo con el aparato en la mano (FND-19).

Las líneas (`line`) y lo apagado (`off`) no tienen equivalente directo en Breeze: son
mezclas entre el fondo y el texto secundario.

Hasta esta revisión el esquema oscuro usaba los valores de una versión anterior de Breeze
(`#1b1e20`, `#31363b`, `#2a2e32`), algo más claros.
