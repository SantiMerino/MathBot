# Firmware MathBot · Arduino MEGA 2560

![Diagrama de conexión](diagrama_conexion_mega.svg)

Planos eléctricos (conexión general E-01, diagrama de circuito E-02 y conexión del sensor inductivo E-03):
[`diagramas_electricos/index.html`](diagramas_electricos/index.html). S1, F1 y C1 aparecen como agregados recomendados.

Para desarmar y volver a conectar: [`conexiones/index.html`](conexiones/index.html), checklist cable por cable
del montaje de banco (etapa 1, relé) o del robot completo, con el conector doble del Mega resaltado.

La CNC Shield V3 se monta sobre el Mega igual que sobre el UNO: los pines D2–D13 y A0–A3 coinciden,
así que motores y finales de carrera quedan como en el artículo de HowToMechatronics. Lo que agrega
el cabezal de disco va a los pines que solo tiene el Mega.

| Función | Pin | Notas |
|---|---|---|
| J1 · J2 · J3 · Z (STEP / DIR) | 2/5 · 3/6 · 4/7 · 12/13 | ranuras X, Y, Z, A (eje A clonado en D12/D13) |
| Enable de los 4 drivers | D8 | LOW = energizados |
| Finales SW1 J1 · SW2 J2 · SW3 J3 · SW4 Z | D11 · D10 · D9 · A3 | NC a GND, como HTM |
| Sensor inductivo (vía PC817) | D22 | LOW = metal |
| Electroimán (módulo MOSFET D4184) | D24 | diodo 1N5819 en paralelo a la bobina |
| START · PARO | D26 · D28 | NA a GND · hongo NC a GND |
| LED verde · amarillo · rojo | D30 · D32 · D34 | con 220 Ω |
| Buzzer | D36 | |
| Servo SG90 del plumón | D44 | alimentado por el buck a 5.5–6 V, no por el Mega |
| Monitor de 12 V | A8 | divisor 10 kΩ / 3.3 kΩ |
| Libres | Serial1–3, I2C 20/21, A9–A15, impares D23–D53 | HC-05, STS3215, AS5600, LCD |

Microstepping: jumper **solo en MS2** de cada driver (1/4 de paso, el que usa `python/scara_modelo.py`).

## Versiones por etapa

El robot se arma por partes, así que el firmware también: cada etapa tiene su sketch y solo pide el
hardware que ya está montado. No hay que pasar a la siguiente hasta que la anterior funcione.

| Etapa | Sketch | Qué necesita montado | Qué comprueba |
|---|---|---|---|
| 1 · Motores | `prueba_nema/prueba_nema_90deg/` | Mega + shield + drivers + NEMA sueltos sobre la mesa, 12 V. Opcional: relé, sensor y electroimán | Cada joint ~90° ida y vuelta, luego X+Y+Z juntos, jog y la rosa. Relé sensor/imán con `e` `a` `m`. Sin bibliotecas, finales ni PARO. Ajusta Vref antes |
| 2 · Preliminar | `prueba_componentes/` y `prueba_servo/` | Lo anterior + finales, sensor, electroimán, botones, LED, buzzer, divisor de 12 V, servo | Menú uno por uno: sentido de giro (`INVERTIR_DIR`), finales, sensor, imán, 12 V. `prueba_servo` da los ángulos ARRIBA/ABAJO |
| 2b · Sensor | `prueba_sensor/` | Sensor LJ18A3 con su PC817; para el paso de ruido, electroimán y servo | Asistente de 6 pasos (`a`): reposo, detección, distancia con calzas, las 4 piezas de la misión a 3 mm, ruido con imán y servo, rebotes. Repetirlo con el sensor ya montado |
| 3 · Disco | `prueba_cabezal/` | Brazo 2 + J3 + cabezal v3 con sus tres herramientas en un soporte | Homing de J3 y dónde dispara su final, cambio de herramienta, 18 mm de levante del plumón (`c 20`), agarre del imán, distancia de detección del sensor, que nada roce al girar |
| 4 · Robot completo | `mathbot_mega/` (v3.0) | Todo el SCARA | Homing, jog, puntos, rosa y misión; se maneja desde el [panel de operario](../panel/README.md) o el Monitor Serie |

`prueba_cabezal` tiene además `x`, un chequeo guiado de 9 pasos que termina imprimiendo los `CFG` a copiar.
Guía visual de las etapas 2b y 3 (cableado del sensor, montaje, servo y chequeo): [`guia_cabezal/index.html`](guia_cabezal/index.html).

El electroimán de laboratorio del MiniPBL2 (perno 3/8" y AWG 16, relé T73 en D24, fuente de 12 V limitada a 2 A) se prueba aparte, con [`prueba_electroiman/`](prueba_electroiman/): pulsos de máximo 10 s (`e`, `e 5`, `a`) y la prueba oficial (`p`). Construcción y cálculos en [`guia_electroiman/index.html`](guia_electroiman/index.html). El imán del robot sigue siendo el KK-P20/15 con el módulo D4184.

## Rosa calibrada en `prueba_nema`

El centro de la rosa y la altura del plumón quedan en la EEPROM del Mega (no se borran al apagar ni al volver a
subir el sketch). Los valores de fábrica son la calibración del 27/11/2026: centro **(234.3, −16.2) mm** y plumón
**23.50 mm** bajo el cero (en este Z, `g4` positivo baja).

La forma ya no sale de la ecuación: se traza desde una tabla de 815 puntos a 1 mm, ajustada el 02/12/2026 a la
rosa del papel milimetrado (a = 102.48 mm, estiramiento vertical 1.362). El centro (`rc`) y el giro siguen igual.
Si un pétalo trazado no coincide con el del papel, mide los dos y corrige con `rs` (tamaño) o `ra` (ancho):
factor nuevo = factor actual × medida del papel / medida trazada. Ambos quedan en la EEPROM (direcciones 168 y 180).

| Orden | Qué hace |
|---|---|
| `g N grados` | gira el joint N esos grados (mm en Z) y se queda: `g1 0.5`, `g4 -5.5` |
| `k N valor` · `k` | cambia los pasos por grado del joint N hasta reiniciar · los muestra |
| `r [v]` | rosa a v mm/s: sube Z, va al centro, baja, traza, sube y vuelve al cero |
| `pa` · `co` | mientras traza: pausa (el plumón sube, J1 y J2 quietos y energizados) · sigue en el mismo punto |
| `rs h v` · `rs` · `rs0` | tamaño (largo y ancho juntos) del pétalo horizontal (h) y de los dos verticales (v), 0.5 a 1.5, guardado · muestra largo y ancho en mm · 1 1 |
| `ra h v` · `ra` · `ra0` | ancho de los pétalos sin cambiar su largo (h horizontal, v verticales), 0.5 a 2, guardado · igual que `rs` · 1 1 |
| `rv` | lleva el plumón (levantado) al centro guardado |
| `rc` · `rc x y` · `rc0` | guarda el centro donde está el plumón · a mano · de fábrica |
| `zp` · `z` · `z0` | guarda la altura actual de Z como altura de pintar · la muestra · de fábrica |
| `cfg` | todo en una línea: `NCFG k1 k2 k3 kz zp_mm cx cy` (el panel la lee) |

## Sentidos de giro y calibración de pasos en `prueba_nema`

Convención: en J1, J2 y J3 un ángulo **positivo gira a la izquierda** (antihorario visto desde arriba) y
uno negativo a la derecha; en Z positivo **baja** la plataforma. Antes, el motor que fuera al revés se
corregía recompilando (`INVERTIR[]`); ahora se cambia en vivo y queda en la EEPROM, igual que los pasos
por grado.

| Orden | Qué hace |
|---|---|
| `d` | lista los 4 motores con su ranura, sus pines STEP/DIR y su sentido; manda `NDIR i1 i2 i3 i4` |
| `d N` · `d N 0\|1` | invierte el sentido del motor N · lo pone explícito (0 normal, 1 invertido) |
| `k N valor` · `k` · `k0` | pasos por grado del joint N, **ya se guardan** · los muestra · de fábrica |
| `g N grados` | gira el joint N esos grados y se queda; dice a qué lado va y cuántos pasos manda |

### Diagnosticar J3 (el eje del cabezal)

J3 es el **motor 3**, en la **ranura Z** de la shield: `STEP D4`, `DIR D7`. Es el único eje que las rutinas
viejas no movían (la rosa lo deja en 0), así que un fallo suyo no se notaba hasta la imantación.

1. `d` — comprueba que la ranura y los pines son esos.
2. `g3 90` — el disco debe girar 90° **a la izquierda**. Mira la línea `P j1 j2 j3 z` mientras gira.
   * **`P` cuenta los 90° y el disco no se mueve** → el programa hizo su parte. El fallo está en el
     A4988 de la ranura Z (ausente, sin los 12 V, o con el Vref a cero) o en el cable del motor.
   * **Gira a la derecha** → `d3` y vuelve a probar.
   * **Gira G grados en vez de 90** → `k3 <actual × 90 / G>`.
   * **`P` no cambia** → el fallo es del programa; avisa.
3. `g3 -90` vuelve. `h` dice qué herramienta quedó al frente y `hp` devuelve el plumón.

El panel trae esto en el módulo PRUEBA NEMA: la fila **CABEZAL AL FRENTE** (`hp`/`hi`/`hs`), el bloque
**CALIBRAR EL GIRO** (medir ±240°, los tres ángulos y los dos topes del imán), el
**DIAGNÓSTICO DE J3** con los giros de ±90°, el botón de invertir el sentido y el campo de pasos/grado,
y J3 añadido al ajuste fino.

**Cada sesión**: hoja en sus marcas, brazo recto sobre la cinta con el plumón arriba, `c`, `rv`, bajar con `g4`
hasta tocar el papel, `zp` y `r`. La altura se mide así cada vez, en el centro y sobre el papel, porque el brazo
se cuelga distinto estirado que doblado y el cero de Z depende de dónde quedó el plumón al mandar `c`. El centro
solo se recalibra (`rv` → ajustar con `g1`/`g2` → `rc`) si se movió la hoja o el robot. El panel trae todo esto
en el módulo PRUEBA NEMA.

## Imantación en `prueba_nema` (barrido con el sensor + recogida con el imán)

La trayectoria de imantación de Física, sin finales de carrera: el brazo recorre un **arco exploratorio**
con el sensor inductivo, guarda dónde encontró metal y después baja el **electroimán** sobre cada objeto y
lo lleva a un punto de descarga.

**Por qué el arco sale con solo J1.** Si J2 se queda quieto y gira únicamente J1, la punta describe un
círculo centrado en el eje de la base: no hace falta interpolar nada. El barrido va de `−ba` a `+ba`
grados **de mesa** (medidos desde +X, la dirección del cero) sobre un radio fijo, y ese radio lo fija J2
una sola vez al principio. Ojo: J1 **no** es el rumbo de la herramienta —con el codo doblado hay un desfase
fijo (a r = 250 son −48.9°)— y el firmware lo resta, así que `ba 60` barre de −60° a +60° de mesa, que con
`br 250` va de (125, −217) a (125, +217) pasando por (250, 0). Si el arco pedido sacaría a J1 de ±150°, la
orden avisa y no mueve nada.

**Por qué el objeto que ve el sensor se recoge sin recalcular.** Las tres herramientas están a 55 mm del
eje de J3 (plumón en φ 0°, imán en 120°, sensor en 240°). Poniendo `J3 = −φ` la herramienta queda sobre la
línea del brazo 2, así que la IK es la misma que la del plumón (`le = L2 + 55`): para un (x, y) dado **J1 y
J2 no cambian al cambiar de herramienta, solo gira J3**. El barrido usa `J3 = +120°` (sensor al frente) y
la recogida `J3 = −120°` (imán al frente), así que **del sensor al imán hay 240° de giro**: el recorrido
más largo de toda la secuencia, y donde J3 pierde más grados.

### Calibrar el giro del cabezal

J3 arrastra mucha fricción y no siempre llega a los grados que se le piden. Los tres ángulos ya no están
clavados en el código: se ajustan en vivo y quedan guardados (EEPROM 140), para compensar lo que se pierde.

| Orden | Qué hace |
|---|---|
| `hc` | muestra los tres ángulos y los dos topes del imán: `NHCFG plumon sensor iman tope_e tope_pick` |
| `hcs G` | grados de J3 para el **sensor** al frente (fábrica +120) |
| `hci G` | para el **electroimán** (fábrica −120) |
| `hcp G` | para el **plumón** (fábrica 0; también es el J3 con el que se traza la rosa) |
| `hc0` | vuelve a 0 / +120 / −120 |

Los tres admiten hasta **±360°**, y `g3` también llega a 360 (J1, J2 y Z siguen en 180) para medir el giro
a mano antes de empezar: `g3 240`, mira cuánto giró de verdad el disco, y sube el ángulo que se quedó corto.
Si pides 120 y el disco solo da 110, `hcs 131`.

Dos cosas que hay que tener claras al compensar:

- **La cuenta de J3 deja de coincidir con el disco.** Es justo lo que se busca, pero el tercer número de la
  línea `P` ya no es el ángulo real del cabezal. `h` sigue acertando porque compara contra los ángulos
  calibrados, no contra los nominales.
- **Un giro de 360° tuerce el cable del sensor y del imán.** Ningún giro de J3 pasa de 360° de una vez: si
  la calibración pidiera más, la orden avisa y no mueve nada.
- Compensar no arregla la causa. Si J3 pierde grados de forma **irregular**, no es calibración: son pasos
  perdidos, y lo que toca es bajar `v3` y `ac 3` con `pr3`, y revisar el Vref del driver y la mecánica.

| Orden | Qué hace |
|---|---|
| `b [v]` | barrido a v °/s (por defecto 8, máximo 30): sensor al frente, al radio guardado, baja a la altura de barrido y gira J1 de −`ba` a +`ba` |
| `w` · `w0` | lista los waypoints · los borra |
| `i [n]` | recoge el waypoint n (por defecto el 1) y lo lleva al destino |
| `bi` | barre y después recoge todos los waypoints, uno por uno |
| `ic` · `bc` | guarda la Z actual como altura de **agarre** del imán · como altura de **barrido** del sensor |
| `br mm` · `ba grados` | radio del arco (fábrica 250) · medio barrido (fábrica 60, o sea 120° en total) |
| `pd x y` · `pd` · `pdc` | destino donde se suelta (fábrica **(95, 265)**, la bandeja) · lo muestra · lo pone donde esté la herramienta |
| `b0` | arco, destino y alturas de fábrica |
| `pcfg` | todo en una línea: `NPCFG ziman_mm zexpl_mm radio semiang destx desty` (el panel la lee) |

Todo queda en la EEPROM del Mega (dirección 32), como el centro de la rosa.

**Waypoints.** Cada vez que el sensor entra y sale del metal, el firmware guarda el **punto medio** de los
dos flancos: ese es el centro del objeto en la dirección del barrido, no su borde. La posición de J1 se
toma en el instante del flanco *crudo*, así que los 50 ms de filtro no desplazan el punto. Caben 6 y cada
barrido borra la lista anterior. Salen como `NWP n x y` (y `NWP0` cuando se vacía).

**Cada sesión**

1. Brazo recto con el plumón arriba y `c` (ese cero es la única referencia). Gira J3 con el jog hasta tener
   la herramienta al frente.
2. Baja con `g4` hasta que el electroimán toque el objeto → `ic`.
3. Sube unos 5 mm con `g4` (el LJ18A3 detecta a 8 mm) → `bc`.
4. `br 250`, `ba 60` y `pd x y` si hace falta cambiarlos.
5. Pon el objeto metálico sobre el arco, despeja lo demás y manda `b`. Si lo vio, `i 1` lo lleva al destino.

**Verlo antes de probarlo.** `simulador_scara/simulador_scara.html` trae el modo **Imantación: barrido +
recogida**, que reproduce esta rutina con las piezas sembradas en puntos **aleatorios** del arco (botón
*Nuevas piezas* para volver a sembrar): dibuja el arco, enciende el LED del sensor solo sobre el metal,
marca cada waypoint con un anillo y después recoge. Grabación de ejemplo en `output/imantacion_barrido.webm`.

**Avisos**

- El arco barre un área grande y no hay finales de carrera: despeja todo lo que no sea el objeto.
- Imán y sensor comparten el relé. Mientras el imán carga el objeto el sensor se queda sin energía, y hay
  un tope duro, **25 s de fábrica y ajustable con `ep N`** (hasta 300): si la rutina tarda más, el imán se
  apaga y el objeto se suelta donde esté. Si el recorrido hasta el destino es largo, súbelo **antes** de
  mandar `i`. Por eso además Z se mueve a 700 pasos/s (7 mm/s) en esta rutina, en vez de los 200 del resto.
- `!` para todo y apaga el imán; si iba cargando, el objeto se cae.
- Si el destino o el radio quedan fuera de alcance, la orden no mueve nada y avisa.

## Cabezal en `prueba_nema` (relé sensor / imán)

`prueba_nema_90deg` maneja también el sensor inductivo y el electroimán con el mismo relé del montaje del
Nano del MiniPBL2: **nunca están los dos con energía**. En reposo el relé alimenta al sensor (NC); al
encender el imán pasa al NO y el sensor se queda sin energía. Solo usa D22 y D24, que la CNC Shield no
tapa, así que funciona con el shield puesto y sin sus 12 V (Mega por USB y la fuente del imán).

| Orden | Qué hace |
|---|---|
| `e` · `e s` | enciende el electroimán hasta el tope · s segundos y se apaga solo |
| `et N` | tope de la orden `e`, en segundos (fábrica 10, hasta 180; se guarda) |
| `ep N` | tope duro del imán mientras carga el objeto en `i` (fábrica 25, hasta 300; se guarda) |
| `a` | apaga el electroimán ya (`!` también) |
| `m` | estado: imán ON/OFF con su tiempo, sensor METAL / sin metal / sin energía / arrancando |

- El sensor avisa solo al cambiar (`L sensor: METAL`, `L sensor: sin metal`), con 50 ms de filtro.
- Tras arrancar o apagar el imán, el sensor recién reconectado se ignora 2 s.
- El tope del imán sale de fábrica en 10 s, con 3 s de descanso obligatorio entre pulsos (calentamiento y
  fuente de 2 A). `et` lo sube hasta 180 s y `ep` el de la recogida hasta 300, porque mover una pieza de un
  lado a otro tarda más de 10 s. El tope existe para que la bobina no se caliente: usa el menor que sirva.
- Durante una ida y vuelta solo se atiende `!`, y durante la rosa `!`, `pa` y `co` (lo demás se ignora): manda
  `e` antes o usa el jog, que no bloquea.
  El corte por tiempo del imán se cumple igual mientras los motores giran.
- Ajustes al inicio del sketch: `RELE_ACTIVO_LOW` (true para el JQC3F; false con 2N2222 + T73 o D4184) y
  `SENSOR_POR_NC` (true con este cableado; false si el café del sensor va directo a la fuente).

**Mega y CNC Shield**

| Función | Ranura | Pines |
|---|---|---|
| J1 · J2 · J3 (STEP / DIR) | X · Y · Z | 2/5 · 3/6 · 4/7 |
| Z de la plataforma (STEP / DIR) | A (jumpers del clon) | 12/13 |
| Enable de los 4 drivers | — | D8 (LOW = energizados) |
| Potencia de motores | borne de 12 V del shield | Fuente 1 |

**Módulo relé JQC3F** (optoacoplado, se activa con LOW, jumper JD-VCC ↔ VCC puesto)

| Módulo | Mega |
|---|---|
| IN | D24 |
| VCC | 5V del conector doble (arriba, junto a D22/D23) |
| GND | GND del conector doble (abajo, junto a D52/D53) |

**Potencia del cabezal** (Fuente 2: 12 V, límite 2 A)

| Desde | Hasta |
|---|---|
| Fuente 2 (+) | COM del relé |
| NC | café del sensor (+) |
| NO | electroimán → Fuente 2 (−) |
| 1N4007 | en paralelo al electroimán, franja hacia el NO |
| Azul del sensor | Fuente 2 (−) y GND del Mega (tierra común obligatoria) |
| Negro del sensor | diodo 1N4148/1N4007 (franja hacia el sensor) → D22 |

La Fuente 1 (−) ya queda unida al GND del Mega a través del shield.

| Estado | Relé (IN) | Sensor | Electroimán |
|---|---|---|---|
| Reposo / arranque | HIGH | con energía, se lee | apagado |
| `e` | LOW | sin energía | encendido (hasta el tope de `et`, 10 s de fábrica) |
| Tiempo, `a` o `!` | HIGH | se reconecta, 2 s ignorado | apagado, 3 s de descanso |

**Si el sensor no responde**: con acero a 4–8 mm su LED trasero debe prender. Sin LED, falta energía
(¿café en NC y no en NO?, 12 V entre café y azul con el relé en reposo). Con LED pero sin aviso, mide D22:
debe ser ~5 V sin metal y < 1 V con metal. Si se queda en 5 V: diodo al revés, cable en D23 o falta la
tierra común. Si con metal queda en 1.3–2 V, la caída del diodo deja el LOW en el límite: usa un Schottky
1N5819 o el PC817. El sensor debe ser **NPN NO**; con uno PNP el diodo bloquea la señal. No quites el
diodo: si el sensor trae resistencia interna a 12 V, entrarían a D22.

Lo que sale de cada etapa se pasa a la siguiente por `CFG` (sin recompilar): `home3` (ángulo donde
dispara el final de J3, etapa 3), `servoup` / `servodn` (etapas 2–3), `inv` (bits de sentido, etapa 2).

Necesitan la biblioteca **AccelStepper** (Gestor de bibliotecas). Placa: *Arduino Mega or Mega 2560*.
Monitor Serie a 115200 con fin de línea "Nueva línea".

## Protocolo de `mathbot_mega` (v3.0)

Una orden por línea, en ASCII. El panel antepone `#n ` y el Mega contesta con el mismo número:
`ok n` o `err n motivo`. Escrito a mano en el Monitor Serie funciona igual sin el prefijo.

| Orden | Qué hace |
|---|---|
| `?` | identificación `I MATHBOT 3.0 ...` (geometría y límites), configuración `C ...` y puntos |
| `H [j1\|j2\|j3\|z]` | homing con finales (todos: Z, J3, J2, J1; o un eje). Si ya había home, avisa `E DERIVA eje mm/°` |
| `S [t1 t2 phi z]` | home manual: la pose actual pasa a ser esa (sin números: J1–J3 = 0 y Z la que tenía, o `home4` si no la sabía) |
| `O 0` / `O 1` | soltar / energizar los drivers (los 4 a la vez: EN es común en D8) |
| `J eje d` | jog: `1..4` (J1–J3 en °, Z en mm) o `x` `y` `z` (punta, mm). Sin home solo el articular, sin límites |
| `T p\|i\|s` | herramienta activa: plumón, electroimán, sensor (gira J3) |
| `M x y` · `L x y` | mover la herramienta a (x, y) en articular · en línea recta a la velocidad de trazo |
| `Z z` · `ZT h` | altura de la plataforma · punta de la herramienta a h mm sobre la mesa |
| `A t1 t2 phi z` | ángulos directos |
| `P 1\|0` · `E 1\|0` · `V v` | plumón abajo/arriba · electroimán · velocidad de trazo (mm/s) |
| `PT` · `PT n x y h` · `PT n` · `PTB n` · `G n` | listar · guardar punto (o la punta actual) · borrar · ir al punto |
| `X` · `K` · `D` · `D?` · `R` | escanear puntos · recoger metálicas · trazar la rosa · comprobar la rosa · misión completa |
| `CFG [clave valor]` | ver / cambiar: `home1..4 zmesa rosax rosay rosaa binx biny binh vel servoup servodn inv finales cabezal` |
| `GUARDAR` · `CARGAR` · `FABRICA` | EEPROM: guardar la configuración y los puntos · releer · valores de fábrica |
| `C` | limpiar el paro (obliga a repetir el home) |
| `!` | paro inmediato, en cualquier momento, incluso a mitad de otra orden |

Lo que manda el Mega sin que se lo pidan:

- `S est t1 t2 phi z herr pluma iman metal 12V finales`, 5 Hz moviéndose y 2 Hz quieto. `est`: `R` listo,
  `H` listo con home manual, `N` sin home, `M` moviéndose, `L` motores sueltos, `P` en paro.
- `E FASE escaneo|recoleccion|rosa|regreso`, `E METAL n 0|1`, `E DERIVA eje d`, `E FIN segundos`, `E PARO motivo`.
- `L texto`: mensajes para el registro.

## Limitaciones a tener en cuenta al probar

- **Abrir el puerto reinicia el Mega** (DTR). Conectar el panel a mitad de una misión la corta. Durante
  el reinicio (~1 s) D8 queda flotando y los drivers se sueltan: el firmware los energiza en la primera
  línea de `setup()`, pero **la plataforma Z baja un poco cada vez**. Antes de conectar, Z arriba o sobre algo.
- **Z cae con los motores sueltos**: el husillo Tr8×8 no es autobloqueante. `O 0` y el home manual la dejan
  caer; el paro por software la sostiene. Un corte de 12 V también la suelta: deja un tope o un bloque bajo
  la plataforma en las pruebas.
- **El hongo de PARO solo es software**: si el Mega se cuelga no detiene nada. Para la versión final, que el
  hongo corte los 12 V de los drivers con un relé o contactor (y aceptar que Z baje).
- **Posición estimada**: el Mega cuenta pasos, no los mide. Si un motor salta pasos la posición mostrada
  miente hasta el próximo `H`; `E DERIVA` dice cuánto se había perdido.
- **CPU**: AccelStepper da ~4000 pasos/s en total en el Mega. Por eso las velocidades son modestas y el
  estado sale a 5 Hz como máximo; el panel interpola entre lecturas.
- **Serie**: 64 bytes de buffer. El panel manda una orden y espera su `ok` antes de la siguiente; no
  pegues varias líneas de golpe en el Monitor Serie.
- **EEPROM**: ~100 000 escrituras. `CFG` y `PT` cambian la RAM; solo `GUARDAR` escribe.
- **12 V**: el estado los reporta (divisor en A8) y el homing avisa si no los detecta (< 10.5 V): sin ellos
  el Mega cuenta pasos que los motores no dan.

## Simular en Wokwi

1. Abre <https://wokwi.com/projects/new/arduino-mega>.
2. Pestaña `diagram.json`: reemplaza todo por `wokwi/diagram.json`.
3. Library Manager → agrega **AccelStepper** (o crea `libraries.txt` con el de `wokwi/`).
4. Pestaña `sketch.ino`: pega el sketch que quieras probar y cambia `SIMULACION = true`
   (en Wokwi los finales de carrera son pulsadores NA).
5. Play. Comandos útiles en `mathbot_mega`: `S` (home manual), `?`, `T s`, `M 200 -100`, `D?`, `D`, `R`.
   Para probar el homing con `H`, pulsa SW4, SW3, SW2 y SW1 en ese orden mientras cada motor gira.

En la simulación el electroimán es el LED morado, el sensor es el pulsador azul "Sensor: metal"
(mantenlo apretado durante el escaneo para marcar una pieza como metálica), el PARO es el interruptor
deslizante y el potenciómetro hace de divisor de 12 V. El servo se alimenta del 5 V solo en Wokwi.
