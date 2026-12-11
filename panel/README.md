# Panel de operario MathBot

Control del robot desde la PC: conexión USB con el Mega (`firmware/mathbot_mega`, v3.0), jog, home,
puntos de análisis, rosa y misión, con el robot dibujado en vivo. El mismo panel trae un **robot
virtual** que responde el mismo protocolo, para practicar y probar todo sin hardware.

## Abrir

```bash
python panel/servir.py
```

`servir.py` es un `http.server` que manda `Cache-Control: no-store`, para que el navegador no siga usando
los módulos JS viejos después de editar. Luego <http://localhost:8770> en **Chrome o Edge** (Web Serial no existe en Firefox ni Safari, y solo
funciona desde `localhost` o https). En Claude Code está como la configuración `panel` de `.claude/launch.json`.
Las vistas 3D cargan three.js desde un CDN: la primera vez hace falta internet.

## Uso

La consola imita un tablero físico negro: palancas, perillas selectoras, teclas, lámparas y ventanas
de fósforo. Los colores significan siempre lo mismo: **rojo** peligro (paro, choque, fuera de alcance),
**ámbar** precaución (sin home, motores sueltos, 12 V bajos), **verde** listo, **cian** en movimiento.
Cada control lleva un sticker con lo que hace y el comando que manda (palanca **STICKERS** para ocultarlos).

1. Palanca **VIRTUAL / USB** y tecla **CONECTAR**. Con USB el navegador pide el puerto; el Mega se
   reinicia al abrirlo (ver limitaciones en `firmware/README.md`).
2. El **anunciador** de arriba dice el estado; las lámparas HOME, MOTORES, MOVIENDO, METAL y PARO, los
   12 V y los finales de carrera completan la lectura.
3. **Home**: **HOMING** (`H`) o **HOME A MANO**: suelta los motores, alinea los brazos con sus marcas y
   pulsa *Esta pose es el home* (`O 1` + `S`).
4. **Mover**: perilla de herramienta (`T`), palancas de plumón (`P`) e imán (`E`), jog manteniendo pulsado
   (o flechas y RePág/AvPág) con perillas de modo y paso.
5. **Clic en mesa**: la perilla del bisel decide qué hace un clic en la pantalla: nada, IR (`M x y`),
   agregar un PUNTO o mover el centro de la ROSA.
6. **Puntos**, **Rosa** (faders de giro y velocidad, vista previa verde o roja) y **Misión** (`R`, con una
   lámpara por fase). **FÁBRICA** está bajo una tapa transparente: hay que levantarla primero.
7. **PARO** (o Esc) manda `!` en cualquier momento. El robot sostiene la posición; `C` lo limpia y pide home.

**Con `firmware/prueba_nema` cargado** (sin finales ni paro cableados) el panel lo reconoce al conectar y entra en
modo **PRUEBA NEMA**: en MOVER aparece un módulo con la prueba de ½ vuelta y regreso (`1`–`4`, `12`, `t`) y un
control por joint: mantener ◀/▶ (o ←→ J1, ↑↓ J2, Q/E J3, RePág/AvPág Z) mueve ese motor sin parar a la
velocidad elegida. El panel repite `+N v` cada 150 ms y manda `xN` al soltar; si deja de llegar, el Mega frena
solo a los 400 ms. Las posiciones se cuentan desde que se conectó (no hay home). PARO/Esc frena el jog, pero no
una prueba de ½ vuelta en curso. En la terminal también pasan las órdenes del cabezal (`e [s]`, `a`, `m`):
relé del electroimán y sensor inductivo, ver [firmware/README.md](../firmware/README.md#cabezal-en-prueba_nema-relé-sensor--imán).
Debajo está **ROSA · CALIBRACIÓN**: muestra el centro y la altura del plumón guardados en el Mega (línea `NCFG`,
tecla LEER), la rutina de cada sesión (CERO → IR AL CENTRO → bajar hasta el papel → ALTURA = AQUÍ → TRAZAR ROSA,
con PAUSA / SEGUIR mientras traza: `pa`, `co`), un ajuste fino por pasos de 0.5/1/5 (`g1`, `g2`, `g4`), el
recalibrado del centro (`rc`, fábrica) y el tamaño y ancho de los pétalos (`rs h v`, `ra h v`, MEDIR, 1 · 1). La vista de la mesa dibuja la rosa en el
centro guardado. Ver [firmware/README.md](../firmware/README.md#rosa-calibrada-en-prueba_nema).

Debajo está **IMANTACIÓN**: la calibración que el Mega guarda (alturas de barrido y de agarre, arco y
destino), los pasos de cada sesión, el botón de barrer y la lista de waypoints que encontró el sensor, cada
uno con su botón RECOGER. La fila **CABEZAL AL FRENTE** gira solo J3 para poner el plumón, el imán o el
sensor delante, y el bloque **CALIBRAR EL GIRO** es para lo que J3 pierde por fricción: mide el giro con
MEDIR ±240° (del sensor al imán hay 240°, el recorrido más largo), corrige los tres ángulos (hasta ±360°) y
ajusta los dos topes de tiempo del imán, el de `e` y el de la recogida. Ver
[firmware/README.md](../firmware/README.md#imantación-en-prueba_nema-barrido-con-el-sensor--recogida-con-el-imán).

**Reposo** (`CFG reposo n`, en AJUSTES): tras n s sin órdenes el Mega apaga los drivers para que no zumben ni se
calienten (lámpara MOTORES en ámbar, anunciador «· reposo»). La siguiente orden de movimiento los vuelve a encender
y J1-J3 conservan su cuenta si nadie movió los brazos a mano. Z puede bajar por su peso: fuera de EN SECO hay que
repetir el home antes de usar Z.

Palanca **GEMELO / SOLO MANDO**: con el gemelo, pantalla grande (Mesa, Robot 3D, Cabezal con despiece)
y bahía de módulos por sección; en solo mando, todos los módulos a lo ancho con la mesa en una pantalla
chica y la terminal fija abajo. **COMANDOS** (o F1) abre el menú de todos los comandos del firmware:
un clic deja el comando escrito en la terminal.

La posición que se muestra es la que **cuenta** el Mega, no una medición: si un motor salta pasos, la
pantalla no se entera hasta el siguiente homing.

## Archivos

| Archivo | Qué es |
|---|---|
| `index.html`, `estilo.css` | la interfaz |
| `js/app.js` | une todo: palancas, perillas, lámparas, paneles, teclado |
| `js/comandos.js` | lista de comandos del firmware (menú y sugerencias de la terminal) |
| `js/robot.js` | enlace serie (Web Serial) y virtual, cola de órdenes con `#n` / `ok n` |
| `js/virtual.js` | robot virtual: mismo protocolo que el firmware, mundo con piezas, tinta y choques |
| `js/geometria.js` | FK/IK, límites, rosa y obstáculos (mismas constantes que el firmware) |
| `js/vista2d.js`, `js/vista3d.js` | mesa 2D y escena three.js |
| `modelos.js` | mallas del robot y del cabezal empaquetadas (generado) |
| `construir_modelos.py` | genera `modelos.js` |

Si cambia el CAD del cabezal: `python "BRAZO SCARA/DISEÑO FINAL/Cabezal disco/fuente/construir.py"`
(exporta `ensamble/stl/` y `meta.json`) y luego `python panel/construir_modelos.py`.

Si cambia la geometría o el protocolo del firmware, cambia también `js/geometria.js` y `js/virtual.js`.
