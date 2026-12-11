# Su Vecindad (El Chavo del 8) para x1uper/psxfunkin-su-vecindad

Basado en el commit 6dad1ee del repo ("improved some code"). Descomprime en la RAIZ del repo
(donde estan Makefile.every y funkin.xml) y sobrescribe. Compila: make -f Makefile.every

## Que agrega
- Story Mode: semana "2" EL CHAVO -> SU VECINDAD.   Freeplay: SU VECINDAD.
- Audio: iso/songs/suvecindad/ (Inst.ogg, Voices.ogg y suvecindad.txt) -> se convierte a .mus con el sistema del repo.
- Chart (iso/data/songs/suvecindad/suvecindad.json): 1113 notas, BPM 172 -> 185 -> 174, cambios de velocidad.
- Personajes: Chavo, BF Luigi, Chavo2, Chavo Toma, BF Asustado, Quico y Quico Mami + iconos de vida.
- Fondo de la vecindad y escena POV (src/stages/vecindad.c).

## Cambios de personaje en la cancion
Eventos "Change Character", "Set Property (visible)" y "XD" de Psych. Las variantes se cargan junto con el
nivel (antes de la musica) y se cambian sin leer el CD.
Archivos del motor que se reemplazan: src/psx/{stage.c,stage.h,stagedef_disc1.h,character.c,character.h,
events.c,events.h,audio.c}, src/menu/menu.c, tools/funkinchtpak/funkinchtpak.cpp, Makefile.tim, funkin.xml,
iso/images/hud1.png, iso/images/menu/hud1.png. Archivos nuevos: src/stages/vecindad.*, iso/**.

## Notas
- Chavo2 (escena POV) queda centrado en el escenario y la camara se queda fija en el durante esa escena (stage.c).
- audio.c: Audio_GetLength() devolvia siempre 1 (no estaba terminado en el repo); ahora calcula la duracion real
  del .mus, asi el temporizador marca bien (Su Vecindad = 167 s).
- funkinchtpak ahora posiciona bien los eventos en canciones con cambios de BPM.
- funkin.xml pide licensea.dat (licencia PSX) para armar el ISO, como en el repo original.
- No se compilo el juego ni se probo en emulador. Validado: chtpak/chrpak/timpak/arcpak/muspak ejecutados
  sobre estos assets y chequeo de sintaxis de los .c modificados con cabeceras simuladas.
- No se portaron: animaciones de miss/muerte/emote, camara/zoom/flashes, barras cinematicas, QuicoDown (usa Quico Mami).
