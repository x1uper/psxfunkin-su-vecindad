# Port de El Chavo del 8 (Su Vecindad) para nocturnalprotocol-psxfunkin

Hecho sobre el estado actual de `x1uper/nocturnalprotocol-psxfunkin` (con el Bad Bunny nuevo).
**Solo agrega o modifica lo necesario; no toca Bad Bunny, Nocturnal ni Silly Billy.**

## Como subirlo
1. Copia esta carpeta encima de la raiz de tu repo (donde esta `funkin.xml`) y acepta reemplazar.
2. Sube con GitHub (Add file -> Upload files) o `git add . && git commit`. No hace falta subir `.tim`,
   `.arc`, `.chr`, `.cht` ni `.xa`: `Makefile.every` los genera.
3. `chavo_port.patch` es el mismo cambio en texto (`git apply chavo_port.patch`), por si prefieres revisarlo.

Archivos existentes modificados: `funkin.xml`, `Makefile.tim`, `src/menu/menu.c`, `src/psx/audio.h`,
`src/psx/audio_def.h`, `src/psx/stage.h`, `src/psx/stagedef_disc1.h`, `iso/images/hud1.png`,
`iso/images/menu/hud1.png` (solo se agregan iconos nuevos en la fila 3: Chavo=6, Luigi=7, Quico=8).

## Su Vecindad: linea de tiempo (steps del chart)
| Step | Que pasa |
|---|---|
| 640 | flash, fondo POV, BF se oculta, Chavo -> **Chavo2** (primer plano), camara fija |
| 895 | flash, vuelve el patio, vuelve BF y Chavo, aparece **GF** (antes oculta), entran barras de cine |
| 896 | BF -> **BF Asustado** |
| 899 | icono/barra de Chavo pasan a **Quico** ("ChavoQ") |
| 1439-1440 | flash, salen las barras, BF Asustado -> BF, icono vuelve a Chavo |
| 1504-1751 | el icono alterna Chavo/Quico (8 tramos, igual que el mod) |
| 1759-1776 | Chavo -> **Chavo Toma** (animacion de beber) |
| 1764 | GF -> **Quico** (animacion "mami" y se queda tumbado) |
| 1776-1782 | ultimo tramo de icono Quico |
| 1954 | pantalla en negro |

"ChavoQ" en el mod original es el mismo sprite de Chavo con el icono y color de Quico, asi que se
resolvio cambiando icono y color de la barra, sin sprites extra.

## Fondo
`back0.png` ahora muestra el patio alejado: desde el poster de BF (izquierda) hasta la puerta 14 y la planta
(derecha), como en el mod original. El tamano y la posicion en pantalla estan en `Back_Vecindad_DrawBG`
(`bg_dst`: x -180, y -144, 392x294). El POV usa un dst fijo aparte. El fondo ocupa 256x192 px, asi que al
alejarlo se ve algo mas suave; el sprite animado de Quico sobre el barril no esta portado.

## Interruptores (inicio de `src/stages/vecindad.c`)
`VEC_CHAVO2`, `VEC_ASUSTADO`, `VEC_TOMA`, `VEC_GF`, `VEC_QUICO_ICON`, `VEC_HIDE_BF`, `VEC_BAR_H`,
`VEC_FREE_UNUSED`. Ponlos en 0 para quitar una parte. Posiciones de GF/Quico: `VEC_GF_X`, `VEC_GFCHAVO_Y`,
`VEC_QUICO_Y`.

## Memoria (importante, sin probar)
Todos los personajes se precargan al cargar la cancion (leer el CD durante la musica cortaria el XA).
Pico aproximado de personajes: Chavo2 296 KB + Asustado 131 KB + Toma 131 KB + Quico 98 KB + GF 126 KB
+ Chavo 99 KB + Luigi 66 KB ~ 950 KB, con un heap de 1.77 MB. Chavo2, Asustado y GF se liberan al dejar
de usarse. Si el juego se queda sin memoria, pon en 0 `VEC_TOMA` y/o `VEC_GF` (los mas prescindibles).
- Chavo2/GF/Quico usan el slot de VRAM de GF (512,0), Toma el (512,256) y Asustado el (576,0): no chocan
  con nada que cargue este stage.

## Verificado / no verificado
Verificado: las herramientas del repo convierten todos los assets sin errores; `vecindad.c` compila
(solo sintaxis, con cabeceras de prueba) con cada interruptor encendido o apagado; las firmas y campos
usados existen en tus cabeceras; el parche aplica limpio sobre el repo.
**NO** se compilo el juego (falta el SDK PSn00b) ni se probo en emulador/consola.

## Todavia no portado
Animaciones de miss y muerte de los personajes nuevos, emotes ("Play Animation emote"), los sprites animados
del fondo (Quico_Background y GF de fondo), zoom por eventos "Set Cam Zoom" y el fundido del HUD final.
