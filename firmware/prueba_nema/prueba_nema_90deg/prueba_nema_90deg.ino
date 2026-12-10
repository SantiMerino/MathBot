/*
  MathBot · prueba mínima de los NEMA 17 (sin bibliotecas, sin finales de carrera ni PARO físico)
  Arduino MEGA 2560 + CNC Shield V3 + A4988 con 1/4 de micropaso (jumper solo en MS2) -> 800 pasos/vuelta.

  Monitor Serie a 115200 con "New Line" (o el panel: panel/, modo PRUEBA NEMA). Escribe y Enter:

  Prueba de ida y vuelta (bloquea hasta terminar):
    1  motor X (J1)    2  motor Y (J2)    3  motor Z (J3)    4  motor A (Z, solo con los jumpers D12/D13)
    varios números juntos mueven esos motores a la vez: 12, 13, 123, 1234...
    t  X, Y y Z a la vez (igual que 123)
  Cada prueba gira el joint ~90° hacia adelante (Z sube/baja ~4 mm), espera 1 s y regresa al mismo
  punto, con rampa de aceleración al arrancar y al frenar. Si van varios motores juntos, salen y
  llegan al mismo tiempo. Al terminar suelta los drivers (EN en HIGH).
  OJO: sin finales de carrera nada detiene el brazo; deja 90° libres hacia adelante antes de probar.

  Prueba de la rosa (solo J1 y J2; Z y J3 no se mueven). Se traza desde una TABLA de 815 puntos (1 mm entre
  puntos, ajustada a la rosa del papel milimetrado: a = 102.48 mm, estiramiento vertical 1.362), ya no desde
  la ecuacion; el giro (ROSA_ALFA) y el centro guardado (rc) funcionan igual que antes:
    r [v]   traza la rosa a v mm/s (por defecto 25, máximo 60): va al centro, recorre los 3 pétalos
            y regresa al cero. "!" la detiene en seco (los drivers siguen energizados).
    pa      (mientras traza) PAUSA: J1 y J2 se quedan quietos y energizados y el plumón sube.
    co      sigue: el plumón baja en el mismo punto y el trazo continúa. "!" también para en la pausa.
            Mientras traza, cualquier otra orden se ignora (antes quedaba en cola para después).
  Escala de los pétalos (queda guardada aunque se apague), para acercarla a la rosa del papel sin tocar
  la tabla. Cada pétalo se agranda o achica desde el centro de la rosa, conservando su forma:
    rs h v      h = multiplicador del pétalo HORIZONTAL (el distinto), v = el de los dos VERTICALES
                (0.5 a 1.5). Ej.: "rs 1 1.2" deja el horizontal igual y los verticales 20 % más grandes.
                Si el trazado mide M mm y el del papel P mm, el factor es actual × P / M.
    rs          muestra los factores, el largo y el ancho de cada pétalo en mm      rs0  vuelve a 1 1
  Ancho de los pétalos (también guardado): ensancha o adelgaza cada pétalo SIN cambiar su largo. Solo
  mueve los puntos de lado, perpendicular al eje del pétalo; los puntos sobre el eje no se mueven:
    ra h v      h = ancho del pétalo HORIZONTAL, v = el de los dos VERTICALES (0.5 a 2).
                Ej.: "ra 1 1.15" deja el horizontal igual y los verticales 15 % más anchos.
                Igual que con rs: factor nuevo = actual × ancho del papel / ancho trazado ("ra" los da en mm).
    ra          igual que rs (muestra todo)      ra0  vuelve a 1 1
  ANTES: pon el brazo recto a mano (J1 = J2 = J3 = 0, todo estirado sobre +X, plumón al frente)
  con el plumón LEVANTADO y manda "c". Ese cero es la única referencia: si no está bien alineado,
  la rosa sale corrida. La rosa viaja con Z en 0 (levantado), al llegar al centro baja Z a la altura
  de pintar, traza, sube a 0 y regresa.
  Altura de pintar (una vez; queda guardada aunque se apague):
    con el brazo en cero y "c" hecho, baja con g4 hasta que el plumón toque la mesa y manda "zp".
    Luego regresa a 0 con el g4 contrario. "z" muestra la altura guardada; "z0" vuelve a la de fábrica.
  Centro de la rosa (queda guardado aunque se apague):
    rv          lleva el plumón (levantado) al centro guardado
    g1 / g2     ajusta poco a poco hasta que el plumón quede sobre la marca de la hoja
    rc          guarda esa posición como nuevo centro (J3 debe estar en 0)
    rc x y      pone el centro en x, y mm a mano      rc0  vuelve al de fábrica
  cfg           muestra toda la configuración en una línea: "NCFG k1 k2 k3 kz zp_mm cx cy"
  Valores de fábrica = calibración del 27/11/2026: centro (234.3, -16.2) mm, plumón 23.50 mm.
  Rutina de cada sesión: hoja en sus marcas, brazo recto sobre la cinta con el plumón arriba, "c", "rv",
  baja con g4 hasta tocar el papel, "zp", "r". El centro solo se recalibra si se movió la hoja o el robot.

  Imantacion: barrido exploratorio con el sensor + recogida con el electroiman (J1, J2, J3 y Z).
    hp / hi / hs   gira SOLO el cabezal (J3) para poner el plumon, el electroiman o el sensor al
            frente, con el cabezal arriba. "h" dice cual esta al frente ahora.
            El cero deja el PLUMON al frente, asi que el sensor pide +120 (giro a la IZQUIERDA) y el
            electroiman -120 (a la derecha). Del SENSOR AL IMAN hay 240 grados de giro, que es el
            recorrido mas largo de la secuencia y donde J3 pierde mas grados. Cada giro imprime
            "P j1 j2 j3 z": si J3 cuenta el giro y el disco no se mueve, es el driver del slot Z o su
            cableado, no el programa.
  Calibracion del giro del cabezal (queda guardada; "hc" la muestra: NHCFG plumon sensor iman tope pick):
            J3 arrastra mucha friccion y PIERDE grados, asi que los tres angulos se ajustan a mano:
    hc      muestra los tres angulos y los dos topes del iman
    hcs G   grados de J3 para el SENSOR al frente (fabrica +120). Si pides 120 y el disco solo gira
            110, pon "hcs 131" y el sensor llegara al frente.
    hci G   lo mismo para el ELECTROIMAN (fabrica -120)       hcp G  para el PLUMON (fabrica 0)
    hc0     vuelve a 0 / +120 / -120
  Se admite hasta +-360 en los tres, y "g3" tambien llega a 360 (J1, J2 y Z siguen en 180), para que
  puedas medir el giro a mano antes de empezar: "g3 240", mira cuanto giro de verdad, y ajusta.
  OJO: en cuanto compensas, la cuenta de J3 ya NO coincide con el disco. Eso es justo lo que se busca,
  pero el tercer numero de "P" deja de ser el angulo real del cabezal, y un giro de 360 grados TUERCE
  el cable del sensor y del iman. Ningun giro de J3 pasa de 360 de una vez.
    b [v]   barrido: primero gira el cabezal al SENSOR (paso aparte, para verlo), lleva el brazo al
            altura de barrido y gira SOLO J1 para barrer de -ba a +ba grados DE MESA (medidos desde +X,
            la direccion del cero) a v grados/s (por defecto 8, maximo 30). J1 no es el rumbo de la
            herramienta: con el codo doblado hay un desfase fijo que el firmware resta.
            Con J2 quieto la punta describe un arco de radio constante centrado en la base: ese es el
            semicirculo. Cada vez que el sensor entra y sale del metal guarda el PUNTO MEDIO como
            waypoint y lo manda: "NWP n x y" (hasta 6). Cada barrido borra la lista anterior.
    w       lista los waypoints      w0  los borra
    i [n]   recoge el waypoint n (por defecto el 1): pone el ELECTROIMAN al frente (J3 = -120) sobre
            el mismo punto (J1 y J2 no cambian: las tres herramientas estan a 55 mm de J3, asi que al
            poner J3 = -phi la herramienta cae en la linea del brazo 2 y la IK es la misma), baja a la
            altura de agarre, enciende el iman, sube, va al destino, baja, lo suelta y sube.
  Al terminar "b" y "i" el cabezal vuelve solo al PLUMON (J3 = 0), que es la pose de partida.
  "bi" no lo devuelve entre pieza y pieza: solo al final.
    bi      barrido y luego recoge todos los waypoints, uno por uno.
  Calibracion (queda guardada aunque se apague; "pcfg" la muestra: NPCFG ziman zexpl radio ang dx dy):
    ic      con el brazo en cero y "c" hecho, baja con g4 hasta que el iman toque el objeto y manda ic
    bc      igual pero ~5 mm mas arriba: es la altura a la que barre el sensor (detecta a 8 mm)
    br mm   radio del arco (fabrica 250)        ba grados  medio barrido (fabrica 60, o sea 120 en total)
    pd x y  donde se suelta el objeto (fabrica 95, 265: la bandeja; CALIBRENLO)  pdc  usa donde este
    b0      vuelve todo a fabrica
  Rutina: "c" con el brazo recto, comprueba el giro de J3 con "g3 120" / "g3 -120" y ajustalo con hcs y
  hci, calibra ic y bc una vez, pon el objeto metalico dentro del arco y manda "b". Si el sensor lo vio,
  "i 1" lo lleva al destino. "!" para todo y apaga el iman (el objeto se cae).
  OJO: el iman y el sensor comparten el rele (nunca los dos a la vez). Mientras el iman carga el objeto
  tiene el tope de "ep" (25 s de fabrica); si la rutina tarda mas, se apaga sola y el objeto se suelta
  donde este. Si el recorrido al destino es largo, sube ese tope ANTES de mandar "i".
  El arco barre un area grande: despeja todo lo que no sea el objeto antes de mandar "b".

  Jog por joint (como un control: se mueve mientras sigas mandando la orden):
    +N [v]  /  -N [v]   mueve el motor N (1-4) hacia + o - a v pasos/s (por defecto 400, máximo 3000).
                        Hay que repetirla cada < 400 ms; si deja de llegar, el motor frena solo.
    xN                  frena el motor N          s   frena todos
    !                   paro inmediato de todos (sin rampa; los drivers siguen energizados)
    c                   pone en cero los contadores     p   imprime la posición
    l                   suelta los drivers (también se sueltan solos tras 30 s quietos)
  Mientras algo se mueve imprime "P j1 j2 j3 z" (grados y mm desde el arranque) 5 veces por segundo,
  y una vez más al detenerse. Es lo que se contó, no una medición: sin finales de carrera no hay home.

  Calibración de pasos y de sentidos (sin volver a subir el código; todo queda en la EEPROM):
    g N grados   gira el joint N exactamente esos grados (mm en Z) y se queda ahí: g1 30, g1 -30
                 máximo 180, salvo g3 que llega a 360 (el cabezal da la vuelta entera)
    k N valor    cambia los pasos por grado del joint N y lo GUARDA: k3 10.0
    k            muestra los valores actuales      k0   vuelve a los de fábrica
  Si pides g1 30 y el brazo gira G grados reales: nuevo = actual × 30 / G.
    d            lista los 4 motores con su ranura, sus pines STEP/DIR y su sentido
    d N          invierte el sentido del motor N y lo guarda       d N 0|1   lo pone explícito
  Convención: en J1, J2 y J3 un ángulo POSITIVO gira a la IZQUIERDA (antihorario visto desde arriba)
  y uno negativo a la DERECHA; en Z positivo BAJA la plataforma. Si un motor va al revés, "d N" lo
  arregla sin tocar el cableado ni recompilar.

  Si un eje PIERDE PASOS (no llega a los grados pedidos, salta o zumba):
    v            velocidad y aceleración de cada eje, y la de arranque
    v N valor    pasos/s de crucero del eje N (se guarda): v3 200 deja a J3 a 20 grados/s
    ac N valor   pasos/s² del eje N (se guarda): ac 3 400 le da una rampa más larga y suave
    v0 valor     pasos/s del PRIMER paso (se guarda). El motor salta de 0 a este valor de golpe:
                 si al eje le cuesta arrancar por fricción estática, bájalo (v0 60) antes que nada.
    v00          todo a los valores de fábrica
    pr N [n]     prueba de repetibilidad: n ciclos (5 por defecto) de ±90° en el joint N (±5 mm en Z).
                 La cuenta vuelve al punto de partida, así que MARCA la pieza antes: si la marca no
                 vuelve a su sitio, ese eje perdió pasos. Es la forma de encontrar la velocidad buena.
  De fábrica J3 va más lento que los demás (300 pasos/s, ac 800) porque es el que más fricción arrastra.
  El par de un paso a paso CAE con la velocidad, así que bajar v y ac es lo único que el programa puede
  hacer. Si aun al mínimo pierde pasos, es corriente del driver (Vref) o mecánica, no software.

  Diagnóstico de J3 (el eje del cabezal):
    d            comprueba que J3 es el motor 3, ranura Z, STEP D4 y DIR D7
    g3 90        debe girar el disco 90° a la IZQUIERDA. Si la línea "P" cuenta el giro en su tercer
                 número y el disco NO se mueve, el programa hizo su parte: el fallo está en el driver
                 de la ranura Z (ausente, sin 12 V o con el Vref a cero) o en el cable del motor.
                 Si gira a la derecha: "d3". Si gira G grados en vez de 90: k3 = actual × 90 / G.
                 Si unas veces llega y otras no, no es calibración: son pasos perdidos. Baja v3 y ac 3
                 (y v0) con "pr3" hasta que la marca cierre, y revisa el Vref y la fricción.
    g3 -90       vuelve. "h" dice qué herramienta quedó al frente y "hp" devuelve el plumón.

  Cabezal: sensor inductivo y electroimán con relé (solo D22 y D24, que la CNC Shield no usa).
  Funciona aunque la shield no tenga los 12 V: basta el Mega por USB y la fuente del imán.
    e [s]   enciende el electroimán s segundos y se apaga solo (por defecto, el tope de abajo)
    et N    tope de la orden "e", en segundos (fábrica 10, hasta 180; queda guardado)
    ep N    tope duro del imán mientras carga el objeto en "i" (fábrica 25, hasta 300; guardado)
    a       apaga el electroimán ya          m   estado del imán y del sensor
    !       también apaga el electroimán
  Los topes están para que la bobina no se caliente: súbelos a lo que necesites el transporte y no
  dejes el imán encendido sin necesidad. "hc" muestra los dos.
  El sensor está encendido por defecto y avisa solo cada cambio: "L sensor: METAL" / "L sensor: sin metal".
  Con el imán encendido el sensor queda sin energía (nunca los dos a la vez); al apagar el imán
  se reconecta y su lectura se ignora 2 s mientras arranca.
  Entre pulsos del imán hay 3 s de descanso obligatorio.
  Mientras corre una prueba de ida y vuelta o la rosa solo se atiende "!": manda "e" antes,
  o usa el jog (+N / -N), que no bloquea, para probar motores e imán a la vez.

  Cableado con una fuente de 12 V (el relé conmuta entre sensor e imán, como el del Nano):
    Fuente (+) -> COM del relé
    NC -> sensor café (+)              relé en reposo: el sensor tiene energía
    NO -> electroimán -> Fuente (−)    relé activo: el imán tiene energía y el sensor no
    1N4007 en paralelo al electroimán (franja hacia el lado del NO)
    Sensor azul -> Fuente (−) y GND del Mega    negro -> diodo -> D22 (franja al sensor)
    Módulo relé JQC3F: VCC -> 5V, GND -> GND, IN -> D24 (se activa con LOW)
  Con dos fuentes, sus (−) y el GND del Mega van unidos.
*/

#include <EEPROM.h>

const int EN = 8;  // LOW = drivers energizados
const int STEP[4] = { 2, 3, 4, 12 };
const int DIR[4] = { 5, 6, 7, 13 };
const char *NOMBRE[4] = { "X (J1)", "Y (J2)", "Z (J3)", "A (Z)" };

// Convención de signos: en J1, J2 y J3 un ángulo POSITIVO gira a la IZQUIERDA (antihorario visto
// desde arriba) y uno negativo a la derecha; en Z (motor 4) positivo BAJA la plataforma y negativo sube.
// INVERTIR marca el motor que va al revés de esa convención. Se cambia en vivo con "d N" y se guarda
// en la EEPROM, así que para corregir un sentido ya no hay que recompilar.
bool INVERTIR[4] = { false, false, false, false };
void dir(int i, bool positivo) { digitalWrite(DIR[i], positivo != INVERTIR[i] ? HIGH : LOW); }
// Cómo se llama el lado al que va este movimiento, para los mensajes.
const __FlashStringHelper *lado(int i, bool positivo) {
  if (i == 3) return positivo ? F("BAJA") : F("SUBE");
  return positivo ? F("IZQUIERDA (antihorario)") : F("DERECHA (horario)");
}

const int PASOS_VUELTA = 800;          // 200 sin jumpers, 3200 con MS1+MS2+MS3
const float GRADOS_PRUEBA = 90;        // recorrido de la prueba en J1-J3 (grados del joint, no del motor)
const float MM_PRUEBA_Z = 4;           // recorrido de la prueba en Z (mm)
// Velocidad del primer paso: el motor salta de 0 a este valor de golpe. Si al eje le cuesta
// arrancar (friccion estatica), bajarlo es lo primero que hay que probar: "v0 60".
float vArranque = 120;                 // pasos/s al arrancar y al terminar de frenar
const float V_MAX = 800;               // pasos/s de crucero (800 = 1 vuelta/s = 60 rpm)
const float V_MAX_Z = 200;             // pasos/s del eje Z (motor 4) cuando se prueba solo; más bajo = más lento
const float ACEL = 2000;               // pasos/s²; más bajo = rampa más suave y larga

// Pasos por grado en J1-J3 y por mm en Z. Se pueden cambiar en vivo con "k N valor" para calibrar.
float PASOS_UNIDAD[4] = { 44.4444, 35.5556, 10.0, 100.0 };
// Pasos de la prueba para el motor i: J1 4000, J2 3200, J3 900, Z 400.
long pasosPrueba(int i) {
  return lround((i < 3 ? GRADOS_PRUEBA : MM_PRUEBA_Z) * PASOS_UNIDAD[i]);
}
const float ACEL_JOG[4] = { 2000, 2000, 1500, 3000 };   // pasos/s²

// Velocidad de crucero y aceleracion de CADA eje en los movimientos de colocacion (ir a un punto,
// girar el cabezal, subir y bajar Z). Se cambian en vivo con "v N valor" / "ac N valor" y se guardan.
// El par de un paso a paso cae con la velocidad: si un eje pierde pasos, bajar su v y su ac es lo
// que el programa puede hacer; el resto es corriente del driver (Vref) y mecanica.
// J3 (el cabezal) sale de fabrica mas lento que los demas: es el que mas friccion arrastra.
const float V_EJE_DEF[4] = { 600, 600, 300, 700 };
const float A_EJE_DEF[4] = { 2000, 2000, 800, 3000 };
const float V_ARRANQUE_DEF = 120;
float V_EJE[4] = { 600, 600, 300, 700 };
float A_EJE[4] = { 2000, 2000, 800, 3000 };
const float V_JOG_DEF = 400, V_JOG_MAX = 3000;          // pasos/s
const unsigned long VIVO_MS = 400;        // sin noticias del panel en este tiempo -> frena
const unsigned long SOLTAR_MS = 30000;    // quietos este tiempo -> drivers libres
const unsigned long REPORTE_MS = 200;

struct Eje {
  int8_t sentido;          // hacia dónde se mueve ahora (0 = quieto)
  int8_t objetivo;         // hacia dónde lo piden (0 = frenar)
  float vel, vObj;         // pasos/s
  unsigned long proximo;   // micros() del siguiente paso
  unsigned long tVivo;     // millis() de la última orden de jog
  long pos;                // pasos contados desde el arranque
};
Eje eje[4];
bool energizados = false;
bool reportar = false;
unsigned long tQuieto = 0, tReporte = 0;

// ---------------------------------------------------------------- cabezal: sensor inductivo + relé del imán
const int PIN_SENSOR = 22;                 // negro del sensor vía diodo (o salida del PC817): LOW = metal
const int PIN_RELE = 24;                   // IN del módulo relé
const bool RELE_ACTIVO_LOW = true;         // JQC3F optoacoplado; false para el 2N2222 + T73 o el D4184
const bool SENSOR_POR_NC = true;           // café del sensor en el NC: sin energía con el imán ON.
                                           // false solo si el café va directo a la fuente (+)
// Tope de tiempo del iman. Era fijo en 10 s (la regla del MiniPBL2); ahora se ajusta en vivo con
// "et N" porque mover una pieza de un lado a otro tarda mas que eso. El tope esta para que la bobina
// no se caliente: usa el menor que te sirva y no dejes el iman encendido sin necesidad.
const long IMAN_TOPE_DEF = 10;             // s, lo que admitia "e" antes
const long IMAN_TOPE_MAX = 180;            // s, tope del tope
const long IMAN_PICK_DEF = 25;             // s, tope duro mientras el iman carga el objeto en "i"
const long IMAN_PICK_MAX = 300;            // s
long imanTopeS = IMAN_TOPE_DEF;            // "e [s]" no pasa de aqui
long imanPickS = IMAN_PICK_DEF;            // la rutina de recogida no pasa de aqui
const unsigned long IMAN_DESCANSO_MS = 3000;
const unsigned long SENSOR_FILTRO_MS = 50;    // mismo nivel este tiempo = cambio real
const unsigned long SENSOR_ARRANQUE_MS = 2000; // solo con SENSOR_POR_NC: sensor recién reconectado

bool imanOn = false;
unsigned long tImanOn = 0, tImanDur = 0, tImanOff = 0;
int sensorCrudo = HIGH, sensorEstable = HIGH;
unsigned long tSensorCambio = 0;
long sensorPosFlanco = 0;    // eje[0].pos (pasos de J1) en el instante del flanco CRUDO: el filtro no desplaza el punto
bool sensorFlanco = false;   // hay un cambio estable sin atender (lo consume el barrido)

void rele(bool on) { digitalWrite(PIN_RELE, on == RELE_ACTIVO_LOW ? LOW : HIGH); }

void imanApagar(const __FlashStringHelper *por) {
  rele(false);
  if (!imanOn) return;
  imanOn = false;
  tImanOff = millis();
  Serial.print(F("L iman OFF tras "));
  Serial.print((tImanOff - tImanOn) / 1000.0, 1);
  Serial.print(F(" s ("));
  Serial.print(por);
  Serial.println(')');
}

bool imanEncenderT(unsigned long ms, unsigned long tope) {
  if (imanOn) { Serial.println(F("L iman ya encendido (a para apagar)")); return false; }
  unsigned long desde = millis() - tImanOff;
  if (tImanOff && desde < IMAN_DESCANSO_MS) {
    Serial.print(F("L iman: espera "));
    Serial.print((IMAN_DESCANSO_MS - desde) / 1000.0, 1);
    Serial.println(F(" s de descanso"));
    return false;
  }
  tImanDur = min(ms, tope);
  rele(true);
  imanOn = true;
  tImanOn = millis();
  Serial.print(F("L iman ON "));
  Serial.print(tImanDur / 1000.0, 1);
  Serial.println(SENSOR_POR_NC ? F(" s (sensor sin energia)") : F(" s"));
  return true;
}

void imanEncender(unsigned long ms) { imanEncenderT(ms, imanTopeS * 1000UL); }

bool sensorAlimentado() {
  return !SENSOR_POR_NC || (!imanOn && millis() - tImanOff >= SENSOR_ARRANQUE_MS);
}

// Corte del imán por tiempo y lectura filtrada del sensor. Se llama en loop() y dentro de los movimientos.
void atenderCabezal() {
  if (imanOn && millis() - tImanOn >= tImanDur) imanApagar(F("tiempo"));
  int l = digitalRead(PIN_SENSOR);
  if (l != sensorCrudo) { sensorCrudo = l; tSensorCambio = millis(); sensorPosFlanco = eje[0].pos; }
  if (!sensorAlimentado()) return;  // sin energía o arrancando: su lectura no vale
  if (sensorCrudo != sensorEstable && millis() - tSensorCambio >= SENSOR_FILTRO_MS) {
    sensorEstable = sensorCrudo;
    sensorFlanco = true;
    Serial.println(sensorEstable == LOW ? F("L sensor: METAL") : F("L sensor: sin metal"));
  }
}

void estadoCabezal() {
  Serial.print(F("L iman "));
  if (imanOn) {
    Serial.print(F("ON "));
    Serial.print((millis() - tImanOn) / 1000.0, 1);
    Serial.print('/');
    Serial.print(tImanDur / 1000.0, 1);
    Serial.print(F(" s"));
  } else Serial.print(F("OFF"));
  Serial.print(F(" | sensor "));
  if (imanOn && SENSOR_POR_NC) Serial.println(F("sin energia (iman ON)"));
  else if (!sensorAlimentado()) Serial.println(F("arrancando"));
  else Serial.println(sensorEstable == LOW ? F("METAL") : F("sin metal"));
}

// ---------------------------------------------------------------- prueba de ida y vuelta (bloqueante)
// Velocidad en el paso p de 'total': sube con 'acel' desde vArranque, se queda en vMax y frena igual.
float velocidadA(long p, long total, float vMax, float acel) {
  long cerca = min(p, total - p);  // pasos al extremo más cercano del recorrido
  float v = sqrt(vArranque * vArranque + 2.0 * acel * cerca);
  return min(v, vMax);
}
float velocidad(long p, long total, float vMax) { return velocidadA(p, total, vMax, ACEL); }

// Mueve a la vez los motores marcados en 'mascara' (bit 0 = X, bit 1 = Y, bit 2 = Z, bit 3 = A).
// El motor con más pasos marca el ritmo (rampa y V_MAX); los demás reparten sus pasos
// a lo largo del mismo tiempo, así todos arrancan y terminan juntos.
void mover(byte mascara, bool adelante) {
  long pasos[4], acum[4], total = 0;
  for (int i = 0; i < 4; i++) {
    pasos[i] = (mascara & (1 << i)) ? pasosPrueba(i) : 0;
    acum[i] = 0;
    if (pasos[i] > total) total = pasos[i];
    if (pasos[i]) dir(i, adelante);
  }
  delayMicroseconds(5);
  for (long p = 0; p < total; p++) {
    if ((p & 31) == 0) abortar();   // no se detiene: solo atiende el imán y el sensor ("!" apaga el imán)
    float vMax = (mascara == 8) ? V_MAX_Z : V_MAX;   // 8 = solo el motor 4
    unsigned int medioPeriodo = 500000.0 / velocidad(p, total, vMax);  // µs en HIGH y en LOW
    bool da[4];
    for (int i = 0; i < 4; i++) {
      acum[i] += pasos[i];
      da[i] = acum[i] >= total;
      if (da[i]) { acum[i] -= total; digitalWrite(STEP[i], HIGH); }
    }
    delayMicroseconds(medioPeriodo);
    for (int i = 0; i < 4; i++)
      if (da[i]) digitalWrite(STEP[i], LOW);
    delayMicroseconds(medioPeriodo);
  }
}

void prueba(byte mascara) {
  digitalWrite(EN, LOW);
  delay(100);
  Serial.println(F("   ida..."));
  mover(mascara, true);
  esperar(1000);
  Serial.println(F("   regreso..."));
  mover(mascara, false);
  delay(300);
  digitalWrite(EN, HIGH);
  energizados = false;
  Serial.println(F("   listo, drivers libres"));
}

// ---------------------------------------------------------------- calibración: mover un joint N grados exactos
// Mueve solo el motor i 'u' grados (mm en Z) según PASOS_UNIDAD y se queda ahí, energizado.
void girarJoint(int i, float u) {
  long pasos = lround(u * PASOS_UNIDAD[i]);
  if (!pasos) return;
  digitalWrite(EN, LOW);
  energizados = true;
  delay(20);
  dir(i, pasos > 0);
  delayMicroseconds(5);
  long total = labs(pasos);
  int8_t s = pasos > 0 ? 1 : -1;
  Serial.print(F("   "));
  Serial.print(NOMBRE[i]);
  Serial.print(F(": "));
  if (u > 0) Serial.print('+');
  Serial.print(u, 1);
  Serial.print(i < 3 ? F(" grados -> ") : F(" mm -> "));
  Serial.print(lado(i, pasos > 0));
  Serial.print(F(", "));
  Serial.print(pasos);
  Serial.print(F(" pasos, sentido "));
  Serial.println(INVERTIR[i] ? F("INVERTIDO") : F("normal"));
  for (long p = 0; p < total; p++) {
    unsigned int medio = 500000.0 / velocidadA(p, total, V_EJE[i], A_EJE[i]);
    digitalWrite(STEP[i], HIGH);
    delayMicroseconds(medio);
    digitalWrite(STEP[i], LOW);
    delayMicroseconds(medio);
    eje[i].pos += s;
    if ((p & 31) == 0 && abortar()) { Serial.println(F("L PARO")); break; }
  }
  imprimirPosicion();
  if (i == 2) imprimirCabezal();   // en J3 interesa saber con que herramienta quedo
  tQuieto = millis();
}

// ---------------------------------------------------------------- sentidos y pasos por unidad, guardados
// Bloque en la EEPROM (direccion 64): PASOS_UNIDAD[4] + INVERTIR[4] + firma.
const int EEPROM_EJES = 64;
const long FIRMA_E = 0x454A;
const float PASOS_UNIDAD_DEF[4] = { 44.4444, 35.5556, 10.0, 100.0 };

void guardarEjes() {
  int d = EEPROM_EJES;
  for (int i = 0; i < 4; i++) { EEPROM.put(d, PASOS_UNIDAD[i]); d += sizeof(float); }
  for (int i = 0; i < 4; i++) { EEPROM.put(d, (uint8_t)(INVERTIR[i] ? 1 : 0)); d += 1; }
  EEPROM.put(d, FIRMA_E);
}

void cargarEjes() {
  long firma;
  EEPROM.get(EEPROM_EJES + 4 * (int)sizeof(float) + 4, firma);
  if (firma != FIRMA_E) {
    for (int i = 0; i < 4; i++) { PASOS_UNIDAD[i] = PASOS_UNIDAD_DEF[i]; INVERTIR[i] = false; }
    return;
  }
  int d = EEPROM_EJES;
  for (int i = 0; i < 4; i++) { EEPROM.get(d, PASOS_UNIDAD[i]); d += sizeof(float); }
  for (int i = 0; i < 4; i++) { uint8_t v; EEPROM.get(d, v); INVERTIR[i] = v != 0; d += 1; }
}

// Bloque 2 de la EEPROM (direccion 96): V_EJE[4], A_EJE[4] y vArranque.
const int EEPROM_VEL = 96;
const long FIRMA_V = 0x5645;

void guardarVel() {
  int d = EEPROM_VEL;
  for (int i = 0; i < 4; i++) { EEPROM.put(d, V_EJE[i]); d += sizeof(float); }
  for (int i = 0; i < 4; i++) { EEPROM.put(d, A_EJE[i]); d += sizeof(float); }
  EEPROM.put(d, vArranque); d += sizeof(float);
  EEPROM.put(d, FIRMA_V);
}

void valoresVelFabrica() {
  for (int i = 0; i < 4; i++) { V_EJE[i] = V_EJE_DEF[i]; A_EJE[i] = A_EJE_DEF[i]; }
  vArranque = V_ARRANQUE_DEF;
}

void cargarVel() {
  long firma;
  EEPROM.get(EEPROM_VEL + 9 * (int)sizeof(float), firma);
  if (firma != FIRMA_V) { valoresVelFabrica(); return; }
  int d = EEPROM_VEL;
  for (int i = 0; i < 4; i++) { EEPROM.get(d, V_EJE[i]); d += sizeof(float); }
  for (int i = 0; i < 4; i++) { EEPROM.get(d, A_EJE[i]); d += sizeof(float); }
  EEPROM.get(d, vArranque);
}

// "NVEL v1..v4 a1..a4 v0" para el panel, mas una linea legible por eje.
void imprimirVelocidades() {
  for (int i = 0; i < 4; i++) {
    Serial.print(F("L "));
    Serial.print(NOMBRE[i]);
    Serial.print(F(": v "));
    Serial.print(V_EJE[i], 0);
    Serial.print(F(" pasos/s = "));
    Serial.print(V_EJE[i] / PASOS_UNIDAD[i], 1);
    Serial.print(i < 3 ? F(" grados/s, ac ") : F(" mm/s, ac "));
    Serial.print(A_EJE[i], 0);
    Serial.println(F(" pasos/s2"));
  }
  Serial.print(F("L arranque: "));
  Serial.print(vArranque, 0);
  Serial.println(F(" pasos/s (el primer paso sale de golpe a esta velocidad)"));
  Serial.print(F("NVEL"));
  for (int i = 0; i < 4; i++) { Serial.print(' '); Serial.print(V_EJE[i], 0); }
  for (int i = 0; i < 4; i++) { Serial.print(' '); Serial.print(A_EJE[i], 0); }
  Serial.print(' '); Serial.println(vArranque, 0);
}

// Ida y vuelta repetida sobre un eje: la cuenta vuelve al punto de partida, asi que si la MARCA
// fisica no vuelve, ese eje esta perdiendo pasos. Es la forma de encontrar la velocidad a la que
// deja de perderlos: baja v con "v N valor" y repite hasta que la marca cierre.
void pruebaRepetibilidad(int i, int n, float u) {
  Serial.print(F("   repetibilidad "));
  Serial.print(NOMBRE[i]);
  Serial.print(F(": "));
  Serial.print(n);
  Serial.print(F(" ciclos de +-"));
  Serial.print(u, 1);
  Serial.print(i < 3 ? F(" grados a v ") : F(" mm a v "));
  Serial.print(V_EJE[i], 0);
  Serial.println(F(" pasos/s. Marca la pieza antes de empezar."));
  long inicio = eje[i].pos;
  digitalWrite(EN, LOW);
  energizados = true;
  delay(50);
  for (int c = 1; c <= n; c++) {
    girarJoint(i, u);
    if (!esperar(250)) break;
    girarJoint(i, -u);
    if (!esperar(250)) break;
    Serial.print(F("   ciclo "));
    Serial.print(c);
    Serial.print('/');
    Serial.println(n);
  }
  Serial.print(F("   fin: la cuenta volvio a "));
  Serial.print(eje[i].pos / PASOS_UNIDAD[i], 2);
  Serial.println(eje[i].pos == inicio ? F(" (como al empezar)") : F(" (OJO: no cerro la cuenta)"));
  Serial.println(F("L si la MARCA no volvio a su sitio, ese eje perdio pasos: baja su v (v N valor),"));
  Serial.println(F("L luego su ac, luego el arranque (v0), y revisa el Vref del driver y la friccion"));
  tQuieto = millis();
  reportar = true;
}

// Los 4 motores con su ranura, sus pines y su sentido. "NDIR i1 i2 i3 i4" la lee el panel.
void imprimirSentidos() {
  for (int i = 0; i < 4; i++) {
    Serial.print(F("L motor "));
    Serial.print(i + 1);
    Serial.print(F(" = "));
    Serial.print(NOMBRE[i]);
    Serial.print(F(": STEP D"));
    Serial.print(STEP[i]);
    Serial.print(F(" DIR D"));
    Serial.print(DIR[i]);
    Serial.print(F(", + va a "));
    Serial.print(lado(i, true));
    Serial.println(INVERTIR[i] ? F(", sentido INVERTIDO") : F(", sentido normal"));
  }
  Serial.print(F("NDIR"));
  for (int i = 0; i < 4; i++) { Serial.print(' '); Serial.print(INVERTIR[i] ? 1 : 0); }
  Serial.println();
}

void imprimirPasosUnidad() {
  Serial.print(F("L pasos por unidad: J1 "));
  Serial.print(PASOS_UNIDAD[0], 4);
  Serial.print(F(" | J2 "));
  Serial.print(PASOS_UNIDAD[1], 4);
  Serial.print(F(" | J3 "));
  Serial.print(PASOS_UNIDAD[2], 4);
  Serial.print(F(" | Z "));
  Serial.println(PASOS_UNIDAD[3], 4);
}

// ---------------------------------------------------------------- prueba de la rosa (solo J1 y J2)
// Geometría igual a firmware/mathbot_mega (L1, L2, cabezal con el plumón a 55 mm de J3). La rosa sale de la tabla de abajo.
const float L1 = 228.0, L2 = 144.0;            // mm
const float RADIO_PLUMON = 55.0;               // 0 si el cabezal no está montado

// Los angulos nominales son 0 / -120 / +120, pero J3 arrastra mucha friccion y PIERDE grados, asi
// que los tres son calibrables y se guardan: si pides -120 y el disco solo gira -110, pon "hci -131"
// y el iman llegara al frente. Se admite hasta +-360 porque del sensor (+120) al iman (-120) hay 240
// grados de giro, y con la compensacion puede hacer falta mas.
// OJO: la cuenta de J3 deja de coincidir con el disco en cuanto compensas. Eso es lo que se busca,
// pero significa que "P" miente sobre J3 y que el cabezal solo esta donde crees si la calibracion es
// buena. Y 360 grados de giro TUERCEN el cable del sensor y del iman: vigilalo.
const float PHI_PLUMON_DEF = 0.0;      // J3 que pone el plumon al frente (es el cero del brazo)
const float PHI_SENSOR_DEF = 120.0;    // J3 que pone el sensor al frente (a la izquierda)
const float PHI_IMAN_DEF = -120.0;     // J3 que pone el electroiman al frente (a la derecha)
const float PHI_MAX = 360.0;           // ningun angulo ni giro de J3 pasa de aqui
float phiPlumon = PHI_PLUMON_DEF, phiSensor = PHI_SENSOR_DEF, phiIman = PHI_IMAN_DEF;

// La rosa se traza desde una TABLA de puntos (marco local de la rosa, mm), no desde la ecuacion:
// salen de ajustar r = -a*cos(3t), x = r*cos t, y = K*r*sin t sobre la rosa del papel milimetrado
// (a = 102.48 mm, K = 1.362 de estiramiento vertical, ajuste de 02/12/2026) y se muestrearon a 1 mm de
// arco entre puntos, de modo que la cuerda recta se separa de la curva real menos de 0.015 mm.
// El primer y el ultimo punto son el cruce por el origen (el "centro" de la rosa). Siguen valiendo
// ROSA_ALFA (giro) y rosaX/rosaY (centro guardado con rc): la tabla solo reemplaza la forma.
const int ROSA_NPTS = 815;
const float ROSA_PTS[ROSA_NPTS][2] PROGMEM = {
  {0.000f,0.000f}, {-0.788f,0.615f}, {-1.579f,1.225f}, {-2.375f,1.830f},
  {-3.175f,2.429f}, {-3.979f,3.023f}, {-4.787f,3.611f}, {-5.599f,4.194f},
  {-6.415f,4.771f}, {-7.235f,5.342f}, {-8.059f,5.908f}, {-8.887f,6.468f},
  {-9.718f,7.022f}, {-10.554f,7.570f}, {-11.394f,8.112f}, {-12.237f,8.648f},
  {-13.085f,9.178f}, {-13.936f,9.701f}, {-14.791f,10.218f}, {-15.650f,10.729f},
  {-16.513f,11.234f}, {-17.380f,11.731f}, {-18.250f,12.223f}, {-19.124f,12.707f},
  {-20.002f,13.185f}, {-20.884f,13.655f}, {-21.769f,14.119f}, {-22.658f,14.576f},
  {-23.551f,15.025f}, {-24.447f,15.468f}, {-25.347f,15.902f}, {-26.250f,16.330f},
  {-27.157f,16.750f}, {-28.068f,17.162f}, {-28.982f,17.566f}, {-29.899f,17.962f},
  {-30.820f,18.351f}, {-31.744f,18.731f}, {-32.672f,19.103f}, {-33.603f,19.466f},
  {-34.537f,19.822f}, {-35.475f,20.168f}, {-36.415f,20.506f}, {-37.359f,20.834f},
  {-38.306f,21.154f}, {-39.256f,21.465f}, {-40.209f,21.766f}, {-41.165f,22.058f},
  {-42.124f,22.340f}, {-43.085f,22.612f}, {-44.049f,22.875f}, {-45.016f,23.127f},
  {-45.986f,23.369f}, {-46.958f,23.601f}, {-47.933f,23.822f}, {-48.910f,24.032f},
  {-49.890f,24.231f}, {-50.871f,24.419f}, {-51.855f,24.595f}, {-52.841f,24.760f},
  {-53.828f,24.913f}, {-54.818f,25.055f}, {-55.809f,25.183f}, {-56.801f,25.300f},
  {-57.795f,25.404f}, {-58.791f,25.494f}, {-59.787f,25.572f}, {-60.784f,25.636f},
  {-61.782f,25.686f}, {-62.781f,25.723f}, {-63.780f,25.745f}, {-64.780f,25.753f},
  {-65.779f,25.746f}, {-66.778f,25.723f}, {-67.777f,25.685f}, {-68.775f,25.632f},
  {-69.772f,25.562f}, {-70.768f,25.476f}, {-71.762f,25.374f}, {-72.754f,25.254f},
  {-73.744f,25.116f}, {-74.731f,24.961f}, {-75.715f,24.788f}, {-76.696f,24.596f},
  {-77.673f,24.385f}, {-78.646f,24.154f}, {-79.613f,23.904f}, {-80.575f,23.633f},
  {-81.531f,23.342f}, {-82.481f,23.030f}, {-83.423f,22.696f}, {-84.357f,22.340f},
  {-85.282f,21.962f}, {-86.197f,21.561f}, {-87.102f,21.137f}, {-87.996f,20.689f},
  {-88.876f,20.217f}, {-89.744f,19.721f}, {-90.597f,19.200f}, {-91.433f,18.653f},
  {-92.253f,18.081f}, {-93.054f,17.484f}, {-93.835f,16.860f}, {-94.594f,16.210f},
  {-95.330f,15.535f}, {-96.042f,14.832f}, {-96.726f,14.104f}, {-97.382f,13.350f},
  {-98.007f,12.571f}, {-98.600f,11.766f}, {-99.159f,10.938f}, {-99.680f,10.085f},
  {-100.163f,9.210f}, {-100.606f,8.314f}, {-101.006f,7.399f}, {-101.361f,6.464f},
  {-101.670f,5.514f}, {-101.931f,4.549f}, {-102.142f,3.573f}, {-102.304f,2.587f},
  {-102.413f,1.593f}, {-102.471f,0.596f}, {-102.476f,-0.404f}, {-102.428f,-1.402f},
  {-102.329f,-2.396f}, {-102.177f,-3.384f}, {-101.975f,-4.363f}, {-101.724f,-5.330f},
  {-101.424f,-6.283f}, {-101.077f,-7.220f}, {-100.686f,-8.140f}, {-100.252f,-9.040f},
  {-99.776f,-9.919f}, {-99.262f,-10.776f}, {-98.710f,-11.609f}, {-98.124f,-12.418f},
  {-97.504f,-13.203f}, {-96.854f,-13.961f}, {-96.175f,-14.695f}, {-95.469f,-15.402f},
  {-94.737f,-16.083f}, {-93.982f,-16.737f}, {-93.206f,-17.366f}, {-92.408f,-17.969f},
  {-91.592f,-18.545f}, {-90.759f,-19.097f}, {-89.909f,-19.623f}, {-89.044f,-20.124f},
  {-88.166f,-20.601f}, {-87.275f,-21.053f}, {-86.372f,-21.482f}, {-85.458f,-21.887f},
  {-84.535f,-22.270f}, {-83.603f,-22.630f}, {-82.662f,-22.968f}, {-81.714f,-23.284f},
  {-80.759f,-23.579f}, {-79.798f,-23.854f}, {-78.832f,-24.108f}, {-77.860f,-24.342f},
  {-76.884f,-24.557f}, {-75.904f,-24.752f}, {-74.921f,-24.929f}, {-73.934f,-25.088f},
  {-72.944f,-25.229f}, {-71.953f,-25.352f}, {-70.959f,-25.458f}, {-69.963f,-25.547f},
  {-68.967f,-25.620f}, {-67.969f,-25.676f}, {-66.970f,-25.717f}, {-65.971f,-25.742f},
  {-64.972f,-25.752f}, {-63.972f,-25.748f}, {-62.973f,-25.728f}, {-61.974f,-25.695f},
  {-60.976f,-25.647f}, {-59.978f,-25.585f}, {-58.982f,-25.510f}, {-57.986f,-25.422f},
  {-56.992f,-25.321f}, {-55.999f,-25.207f}, {-55.008f,-25.080f}, {-54.018f,-24.942f},
  {-53.030f,-24.791f}, {-52.044f,-24.628f}, {-51.060f,-24.454f}, {-50.078f,-24.268f},
  {-49.098f,-24.071f}, {-48.121f,-23.863f}, {-47.145f,-23.644f}, {-46.173f,-23.414f},
  {-45.203f,-23.174f}, {-44.235f,-22.924f}, {-43.270f,-22.663f}, {-42.308f,-22.393f},
  {-41.349f,-22.113f}, {-40.392f,-21.823f}, {-39.439f,-21.523f}, {-38.488f,-21.215f},
  {-37.541f,-20.897f}, {-36.596f,-20.570f}, {-35.655f,-20.234f}, {-34.717f,-19.889f},
  {-33.782f,-19.535f}, {-32.851f,-19.173f}, {-31.922f,-18.803f}, {-30.997f,-18.424f},
  {-30.076f,-18.038f}, {-29.158f,-17.643f}, {-28.243f,-17.240f}, {-27.332f,-16.829f},
  {-26.424f,-16.411f}, {-25.520f,-15.985f}, {-24.620f,-15.552f}, {-23.723f,-15.111f},
  {-22.829f,-14.663f}, {-21.940f,-14.208f}, {-21.054f,-13.745f}, {-20.171f,-13.276f},
  {-19.293f,-12.799f}, {-18.418f,-12.316f}, {-17.547f,-11.826f}, {-16.679f,-11.330f},
  {-15.816f,-10.827f}, {-14.956f,-10.317f}, {-14.100f,-9.801f}, {-13.248f,-9.279f},
  {-12.400f,-8.750f}, {-11.556f,-8.215f}, {-10.715f,-7.675f}, {-9.879f,-7.128f},
  {-9.046f,-6.575f}, {-8.217f,-6.016f}, {-7.393f,-5.451f}, {-6.572f,-4.881f},
  {-5.755f,-4.305f}, {-4.943f,-3.723f}, {-4.134f,-3.136f}, {-3.329f,-2.543f},
  {-2.529f,-1.945f}, {-1.732f,-1.342f}, {-0.939f,-0.733f}, {-0.151f,-0.119f},
  {0.633f,0.501f}, {1.414f,1.125f}, {2.190f,1.755f}, {2.962f,2.390f},
  {3.730f,3.029f}, {4.493f,3.674f}, {5.253f,4.323f}, {6.008f,4.978f},
  {6.760f,5.637f}, {7.507f,6.301f}, {8.249f,6.970f}, {8.988f,7.643f},
  {9.722f,8.321f}, {10.452f,9.003f}, {11.178f,9.690f}, {11.900f,10.382f},
  {12.617f,11.078f}, {13.330f,11.778f}, {14.039f,12.483f}, {14.743f,13.192f},
  {15.443f,13.905f}, {16.139f,14.623f}, {16.830f,15.345f}, {17.517f,16.071f},
  {18.199f,16.801f}, {18.877f,17.535f}, {19.551f,18.273f}, {20.220f,19.016f},
  {20.885f,19.762f}, {21.545f,20.512f}, {22.201f,21.267f}, {22.852f,22.025f},
  {23.499f,22.787f}, {24.141f,23.553f}, {24.779f,24.322f}, {25.412f,25.096f},
  {26.040f,25.873f}, {26.664f,26.654f}, {27.283f,27.438f}, {27.897f,28.226f},
  {28.507f,29.018f}, {29.112f,29.814f}, {29.712f,30.613f}, {30.308f,31.415f},
  {30.899f,32.221f}, {31.485f,33.031f}, {32.066f,33.844f}, {32.642f,34.661f},
  {33.214f,35.481f}, {33.780f,36.304f}, {34.342f,37.131f}, {34.898f,37.961f},
  {35.450f,38.794f}, {35.997f,39.631f}, {36.538f,40.471f}, {37.074f,41.314f},
  {37.606f,42.161f}, {38.132f,43.010f}, {38.653f,43.863f}, {39.168f,44.719f},
  {39.679f,45.579f}, {40.184f,46.441f}, {40.684f,47.307f}, {41.178f,48.175f},
  {41.667f,49.047f}, {42.150f,49.922f}, {42.628f,50.799f}, {43.100f,51.680f},
  {43.567f,52.564f}, {44.028f,53.451f}, {44.483f,54.340f}, {44.933f,55.233f},
  {45.376f,56.129f}, {45.814f,57.027f}, {46.246f,57.929f}, {46.671f,58.833f},
  {47.091f,59.740f}, {47.504f,60.650f}, {47.911f,61.563f}, {48.312f,62.478f},
  {48.707f,63.396f}, {49.095f,64.317f}, {49.476f,65.241f}, {49.851f,66.168f},
  {50.219f,67.097f}, {50.580f,68.029f}, {50.934f,68.963f}, {51.281f,69.901f},
  {51.621f,70.841f}, {51.954f,71.783f}, {52.279f,72.728f}, {52.597f,73.675f},
  {52.907f,74.626f}, {53.209f,75.578f}, {53.504f,76.533f}, {53.790f,77.491f},
  {54.068f,78.451f}, {54.338f,79.413f}, {54.599f,80.378f}, {54.852f,81.345f},
  {55.095f,82.314f}, {55.329f,83.286f}, {55.554f,84.259f}, {55.770f,85.235f},
  {55.975f,86.213f}, {56.170f,87.194f}, {56.355f,88.176f}, {56.530f,89.160f},
  {56.693f,90.146f}, {56.845f,91.134f}, {56.985f,92.123f}, {57.113f,93.114f},
  {57.228f,94.107f}, {57.331f,95.101f}, {57.420f,96.097f}, {57.495f,97.093f},
  {57.556f,98.091f}, {57.601f,99.089f}, {57.631f,100.088f}, {57.644f,101.087f},
  {57.640f,102.087f}, {57.618f,103.086f}, {57.577f,104.085f}, {57.515f,105.082f},
  {57.433f,106.078f}, {57.327f,107.072f}, {57.198f,108.063f}, {57.043f,109.050f},
  {56.861f,110.033f}, {56.650f,111.010f}, {56.408f,111.979f}, {56.131f,112.940f},
  {55.818f,113.889f}, {55.466f,114.824f}, {55.071f,115.742f}, {54.630f,116.639f},
  {54.139f,117.509f}, {53.594f,118.346f}, {52.991f,119.144f}, {52.329f,119.891f},
  {51.603f,120.578f}, {50.816f,121.193f}, {49.970f,121.724f}, {49.070f,122.159f},
  {48.128f,122.489f}, {47.154f,122.711f}, {46.161f,122.823f}, {45.162f,122.832f},
  {44.167f,122.743f}, {43.184f,122.567f}, {42.217f,122.312f}, {41.272f,121.989f},
  {40.349f,121.607f}, {39.449f,121.171f}, {38.573f,120.690f}, {37.721f,120.169f},
  {36.890f,119.613f}, {36.082f,119.025f}, {35.295f,118.409f}, {34.528f,117.768f},
  {33.780f,117.106f}, {33.050f,116.423f}, {32.338f,115.722f}, {31.643f,115.004f},
  {30.963f,114.271f}, {30.299f,113.524f}, {29.649f,112.765f}, {29.013f,111.994f},
  {28.391f,111.212f}, {27.782f,110.420f}, {27.185f,109.618f}, {26.600f,108.808f},
  {26.027f,107.989f}, {25.464f,107.163f}, {24.913f,106.329f}, {24.372f,105.489f},
  {23.841f,104.642f}, {23.319f,103.790f}, {22.808f,102.931f}, {22.305f,102.067f},
  {21.812f,101.198f}, {21.327f,100.324f}, {20.851f,99.446f}, {20.383f,98.563f},
  {19.923f,97.675f}, {19.471f,96.784f}, {19.026f,95.889f}, {18.589f,94.990f},
  {18.160f,94.087f}, {17.738f,93.182f}, {17.322f,92.273f}, {16.914f,91.360f},
  {16.512f,90.445f}, {16.118f,89.527f}, {15.729f,88.606f}, {15.347f,87.683f},
  {14.972f,86.756f}, {14.602f,85.828f}, {14.239f,84.897f}, {13.881f,83.964f},
  {13.530f,83.028f}, {13.184f,82.090f}, {12.844f,81.150f}, {12.510f,80.209f},
  {12.181f,79.265f}, {11.857f,78.319f}, {11.539f,77.372f}, {11.227f,76.422f},
  {10.919f,75.471f}, {10.617f,74.519f}, {10.320f,73.565f}, {10.028f,72.609f},
  {9.741f,71.651f}, {9.459f,70.693f}, {9.182f,69.732f}, {8.910f,68.771f},
  {8.642f,67.808f}, {8.379f,66.844f}, {8.121f,65.878f}, {7.868f,64.911f},
  {7.619f,63.943f}, {7.374f,62.974f}, {7.135f,62.004f}, {6.899f,61.033f},
  {6.668f,60.060f}, {6.442f,59.087f}, {6.220f,58.112f}, {6.002f,57.137f},
  {5.788f,56.161f}, {5.579f,55.183f}, {5.374f,54.205f}, {5.173f,53.226f},
  {4.977f,52.246f}, {4.784f,51.266f}, {4.596f,50.284f}, {4.411f,49.302f},
  {4.231f,48.319f}, {4.055f,47.335f}, {3.883f,46.351f}, {3.714f,45.365f},
  {3.550f,44.380f}, {3.390f,43.393f}, {3.233f,42.406f}, {3.081f,41.418f},
  {2.932f,40.430f}, {2.787f,39.441f}, {2.646f,38.452f}, {2.509f,37.462f},
  {2.375f,36.471f}, {2.246f,35.480f}, {2.120f,34.489f}, {1.998f,33.497f},
  {1.880f,32.505f}, {1.765f,31.512f}, {1.654f,30.518f}, {1.547f,29.525f},
  {1.443f,28.531f}, {1.343f,27.536f}, {1.247f,26.542f}, {1.154f,25.546f},
  {1.066f,24.551f}, {0.980f,23.555f}, {0.898f,22.559f}, {0.820f,21.563f},
  {0.746f,20.566f}, {0.675f,19.569f}, {0.608f,18.572f}, {0.544f,17.575f},
  {0.484f,16.577f}, {0.427f,15.579f}, {0.374f,14.581f}, {0.324f,13.583f},
  {0.278f,12.585f}, {0.236f,11.586f}, {0.197f,10.588f}, {0.161f,9.589f},
  {0.130f,8.590f}, {0.101f,7.591f}, {0.076f,6.592f}, {0.055f,5.592f},
  {0.037f,4.593f}, {0.023f,3.594f}, {0.012f,2.595f}, {0.004f,1.595f},
  {0.001f,0.596f}, {0.000f,-0.404f}, {0.003f,-1.403f}, {0.010f,-2.403f},
  {0.020f,-3.402f}, {0.034f,-4.401f}, {0.051f,-5.401f}, {0.072f,-6.400f},
  {0.096f,-7.399f}, {0.124f,-8.398f}, {0.155f,-9.397f}, {0.190f,-10.396f},
  {0.228f,-11.394f}, {0.270f,-12.393f}, {0.315f,-13.391f}, {0.364f,-14.390f},
  {0.416f,-15.388f}, {0.472f,-16.385f}, {0.532f,-17.383f}, {0.595f,-18.380f},
  {0.662f,-19.378f}, {0.732f,-20.375f}, {0.806f,-21.371f}, {0.883f,-22.368f},
  {0.964f,-23.364f}, {1.049f,-24.360f}, {1.137f,-25.355f}, {1.229f,-26.350f},
  {1.325f,-27.345f}, {1.424f,-28.340f}, {1.527f,-29.334f}, {1.633f,-30.328f},
  {1.743f,-31.321f}, {1.857f,-32.314f}, {1.975f,-33.306f}, {2.096f,-34.298f},
  {2.221f,-35.290f}, {2.350f,-36.281f}, {2.483f,-37.272f}, {2.619f,-38.262f},
  {2.760f,-39.251f}, {2.904f,-40.240f}, {3.052f,-41.229f}, {3.204f,-42.216f},
  {3.359f,-43.204f}, {3.519f,-44.190f}, {3.682f,-45.176f}, {3.850f,-46.161f},
  {4.021f,-47.146f}, {4.197f,-48.130f}, {4.376f,-49.113f}, {4.560f,-50.096f},
  {4.748f,-51.077f}, {4.939f,-52.058f}, {5.135f,-53.038f}, {5.335f,-54.017f},
  {5.539f,-54.996f}, {5.748f,-55.973f}, {5.961f,-56.950f}, {6.178f,-57.925f},
  {6.399f,-58.900f}, {6.625f,-59.873f}, {6.855f,-60.846f}, {7.089f,-61.818f},
  {7.328f,-62.788f}, {7.571f,-63.757f}, {7.819f,-64.725f}, {8.072f,-65.692f},
  {8.329f,-66.658f}, {8.591f,-67.623f}, {8.858f,-68.586f}, {9.129f,-69.548f},
  {9.405f,-70.508f}, {9.687f,-71.467f}, {9.973f,-72.425f}, {10.264f,-73.381f},
  {10.560f,-74.336f}, {10.861f,-75.289f}, {11.167f,-76.240f}, {11.479f,-77.189f},
  {11.796f,-78.137f}, {12.118f,-79.083f}, {12.446f,-80.027f}, {12.779f,-80.970f},
  {13.118f,-81.910f}, {13.463f,-82.848f}, {13.813f,-83.784f}, {14.170f,-84.718f},
  {14.532f,-85.649f}, {14.900f,-86.578f}, {15.275f,-87.505f}, {15.655f,-88.429f},
  {16.042f,-89.350f}, {16.436f,-90.269f}, {16.836f,-91.185f}, {17.243f,-92.098f},
  {17.657f,-93.007f}, {18.078f,-93.914f}, {18.506f,-94.817f}, {18.942f,-95.716f},
  {19.385f,-96.612f}, {19.835f,-97.504f}, {20.294f,-98.392f}, {20.760f,-99.276f},
  {21.235f,-100.156f}, {21.718f,-101.031f}, {22.210f,-101.901f}, {22.711f,-102.766f},
  {23.220f,-103.625f}, {23.740f,-104.479f}, {24.269f,-105.327f}, {24.808f,-106.168f},
  {25.357f,-107.003f}, {25.918f,-107.831f}, {26.489f,-108.651f}, {27.072f,-109.463f},
  {27.666f,-110.266f}, {28.273f,-111.060f}, {28.893f,-111.844f}, {29.526f,-112.618f},
  {30.173f,-113.379f}, {30.834f,-114.129f}, {31.511f,-114.864f}, {32.203f,-115.585f},
  {32.912f,-116.289f}, {33.638f,-116.976f}, {34.383f,-117.643f}, {35.146f,-118.288f},
  {35.929f,-118.908f}, {36.734f,-119.502f}, {37.559f,-120.065f}, {38.408f,-120.593f},
  {39.279f,-121.082f}, {40.174f,-121.527f}, {41.093f,-121.920f}, {42.034f,-122.255f},
  {42.997f,-122.523f}, {43.977f,-122.716f}, {44.970f,-122.822f}, {45.969f,-122.833f},
  {46.964f,-122.741f}, {47.943f,-122.540f}, {48.892f,-122.230f}, {49.801f,-121.815f},
  {50.658f,-121.302f}, {51.457f,-120.702f}, {52.194f,-120.028f}, {52.869f,-119.291f},
  {53.483f,-118.503f}, {54.038f,-117.672f}, {54.540f,-116.808f}, {54.990f,-115.916f},
  {55.394f,-115.002f}, {55.754f,-114.070f}, {56.074f,-113.123f}, {56.357f,-112.165f},
  {56.606f,-111.197f}, {56.823f,-110.221f}, {57.011f,-109.239f}, {57.170f,-108.253f},
  {57.304f,-107.263f}, {57.414f,-106.269f}, {57.501f,-105.274f}, {57.567f,-104.276f},
  {57.612f,-103.278f}, {57.637f,-102.279f}, {57.645f,-101.279f}, {57.635f,-100.280f},
  {57.608f,-99.281f}, {57.566f,-98.283f}, {57.508f,-97.285f}, {57.436f,-96.288f},
  {57.349f,-95.292f}, {57.249f,-94.298f}, {57.136f,-93.305f}, {57.010f,-92.313f},
  {56.872f,-91.324f}, {56.723f,-90.335f}, {56.562f,-89.349f}, {56.390f,-88.365f},
  {56.207f,-87.382f}, {56.013f,-86.402f}, {55.810f,-85.423f}, {55.596f,-84.447f},
  {55.373f,-83.472f}, {55.141f,-82.500f}, {54.899f,-81.531f}, {54.648f,-80.563f},
  {54.389f,-79.598f}, {54.121f,-78.635f}, {53.844f,-77.675f}, {53.559f,-76.717f},
  {53.267f,-75.761f}, {52.966f,-74.808f}, {52.657f,-73.858f}, {52.341f,-72.910f},
  {52.017f,-71.964f}, {51.685f,-71.021f}, {51.347f,-70.081f}, {51.001f,-69.143f},
  {50.648f,-68.208f}, {50.288f,-67.276f}, {49.922f,-66.346f}, {49.548f,-65.419f},
  {49.168f,-64.495f}, {48.782f,-63.573f}, {48.389f,-62.654f}, {47.989f,-61.738f},
  {47.583f,-60.825f}, {47.171f,-59.914f}, {46.752f,-59.007f}, {46.328f,-58.102f},
  {45.897f,-57.200f}, {45.461f,-56.301f}, {45.018f,-55.405f}, {44.570f,-54.512f},
  {44.116f,-53.621f}, {43.656f,-52.734f}, {43.191f,-51.850f}, {42.719f,-50.968f},
  {42.243f,-50.090f}, {41.760f,-49.215f}, {41.272f,-48.342f}, {40.779f,-47.473f},
  {40.280f,-46.607f}, {39.776f,-45.744f}, {39.267f,-44.884f}, {38.752f,-44.028f},
  {38.232f,-43.174f}, {37.707f,-42.324f}, {37.177f,-41.477f}, {36.641f,-40.633f},
  {36.101f,-39.792f}, {35.555f,-38.955f}, {35.005f,-38.121f}, {34.449f,-37.290f},
  {33.888f,-36.462f}, {33.323f,-35.638f}, {32.752f,-34.818f}, {32.177f,-34.001f},
  {31.597f,-33.187f}, {31.012f,-32.377f}, {30.422f,-31.570f}, {29.827f,-30.767f},
  {29.228f,-29.967f}, {28.624f,-29.171f}, {28.015f,-28.378f}, {27.401f,-27.589f},
  {26.783f,-26.804f}, {26.160f,-26.022f}, {25.533f,-25.245f}, {24.900f,-24.470f},
  {24.264f,-23.700f}, {23.623f,-22.934f}, {22.977f,-22.171f}, {22.326f,-21.412f},
  {21.671f,-20.657f}, {21.012f,-19.906f}, {20.348f,-19.159f}, {19.680f,-18.416f},
  {19.007f,-17.677f}, {18.330f,-16.942f}, {17.648f,-16.211f}, {16.962f,-15.484f},
  {16.272f,-14.761f}, {15.577f,-14.043f}, {14.878f,-13.329f}, {14.174f,-12.619f},
  {13.467f,-11.913f}, {12.754f,-11.212f}, {12.038f,-10.515f}, {11.317f,-9.823f},
  {10.592f,-9.135f}, {9.863f,-8.452f}, {9.129f,-7.773f}, {8.392f,-7.099f},
  {7.650f,-6.429f}, {6.903f,-5.764f}, {6.153f,-5.104f}, {5.398f,-4.449f},
  {4.640f,-3.798f}, {3.877f,-3.153f}, {3.110f,-2.512f}, {2.338f,-1.876f},
  {1.563f,-1.246f}, {0.784f,-0.620f}, {0.000f,0.000f},
};
const float ROSA_X_DEF = 234.3, ROSA_Y_DEF = -16.2, ROSA_ALFA = 180;   // centro de fábrica (mm, calibrado 27/11) y giro (grados)
float rosaX = ROSA_X_DEF, rosaY = ROSA_Y_DEF;                   // centro en uso (se guarda con rc)

// Escala de los pétalos ("rs h v"): en el marco local de la tabla el pétalo HORIZONTAL (el distinto) es
// el de x < 0 y los dos VERTICALES los de x >= 0; los tres solo se tocan en el origen. Cada punto se
// multiplica por el factor de su pétalo desde el centro de la rosa, así el pétalo crece o se achica sin
// cambiar de forma. Junto al origen el salto entre pétalos es de décimas de mm.
const float ROSA_ESC_MIN = 0.5, ROSA_ESC_MAX = 1.5;
float rosaEscH = 1.0, rosaEscV = 1.0;
const int EEPROM_ESCALA = 168;                 // rosaEscH, rosaEscV (float) + firma
const long FIRMA_R = 0x5253;

// Ancho de los pétalos ("ra h v"): cada punto se descompone en su componente A LO LARGO del eje del
// pétalo (no cambia, así el largo se queda igual) y su componente DE LADO (se multiplica). El eje del
// horizontal es la recta y = 0. Los verticales son simétricos respecto a las rectas a ±60° de la rosa sin
// estirar; con el estiramiento vertical K = 1.362 esas rectas quedan a atan(K·tan 60°) = ±67.0°.
const float ROSA_EJE_V = 67.0;                 // grados del eje de los pétalos verticales (marco local)
const float ROSA_ANCHO_MIN = 0.5, ROSA_ANCHO_MAX = 2.0;
float rosaAnchoH = 1.0, rosaAnchoV = 1.0;
const int EEPROM_ANCHO = 180;                  // rosaAnchoH, rosaAnchoV (float) + firma
const long FIRMA_A = 0x5241;
const float V_ROSA_DEF = 25, V_ROSA_MAX = 60;  // mm/s
const float V_ACERCA = 600;                    // pasos/s al ir al centro y al volver al cero
unsigned long tRosa;                           // micros() del siguiente paso del trazo
const long ZPINTAR_DEF = 2350;                 // 23.50 mm (calibrado 27/11 sobre el papel); positivo = baja
long zPintar = ZPINTAR_DEF;                    // pasos del motor 4 desde el cero hasta tocar el papel
const int EEPROM_ZPINTAR = 0;                  // dirección en EEPROM (long + firma)
const long FIRMA_Z = 0x5A50;

void guardarZPintar() {
  EEPROM.put(EEPROM_ZPINTAR, zPintar);
  EEPROM.put(EEPROM_ZPINTAR + sizeof(long), FIRMA_Z);
}

void cargarZPintar() {
  long firma;
  EEPROM.get(EEPROM_ZPINTAR + sizeof(long), firma);
  if (firma == FIRMA_Z) EEPROM.get(EEPROM_ZPINTAR, zPintar);
  else zPintar = ZPINTAR_DEF;
}

const int EEPROM_CENTRO = 16;                  // rosaX, rosaY (float) + firma
const long FIRMA_C = 0x5243;

void guardarCentro() {
  EEPROM.put(EEPROM_CENTRO, rosaX);
  EEPROM.put(EEPROM_CENTRO + sizeof(float), rosaY);
  EEPROM.put(EEPROM_CENTRO + 2 * sizeof(float), FIRMA_C);
}

void cargarCentro() {
  long firma;
  EEPROM.get(EEPROM_CENTRO + 2 * sizeof(float), firma);
  if (firma == FIRMA_C) {
    EEPROM.get(EEPROM_CENTRO, rosaX);
    EEPROM.get(EEPROM_CENTRO + sizeof(float), rosaY);
  } else { rosaX = ROSA_X_DEF; rosaY = ROSA_Y_DEF; }
}

void imprimirCentro() {
  Serial.print(F("L centro de la rosa: x "));
  Serial.print(rosaX, 1);
  Serial.print(F(" mm, y "));
  Serial.print(rosaY, 1);
  Serial.println(F(" mm"));
}

void guardarEscala() {
  EEPROM.put(EEPROM_ESCALA, rosaEscH);
  EEPROM.put(EEPROM_ESCALA + sizeof(float), rosaEscV);
  EEPROM.put(EEPROM_ESCALA + 2 * sizeof(float), FIRMA_R);
}

void cargarEscala() {
  long firma;
  EEPROM.get(EEPROM_ESCALA + 2 * sizeof(float), firma);
  rosaEscH = rosaEscV = 1.0;
  if (firma != FIRMA_R) return;
  float h, v;
  EEPROM.get(EEPROM_ESCALA, h);
  EEPROM.get(EEPROM_ESCALA + sizeof(float), v);
  if (h >= ROSA_ESC_MIN && h <= ROSA_ESC_MAX && v >= ROSA_ESC_MIN && v <= ROSA_ESC_MAX) { rosaEscH = h; rosaEscV = v; }
}

void guardarAncho() {
  EEPROM.put(EEPROM_ANCHO, rosaAnchoH);
  EEPROM.put(EEPROM_ANCHO + sizeof(float), rosaAnchoV);
  EEPROM.put(EEPROM_ANCHO + 2 * sizeof(float), FIRMA_A);
}

void cargarAncho() {
  long firma;
  EEPROM.get(EEPROM_ANCHO + 2 * sizeof(float), firma);
  rosaAnchoH = rosaAnchoV = 1.0;
  if (firma != FIRMA_A) return;
  float h, v;
  EEPROM.get(EEPROM_ANCHO, h);
  EEPROM.get(EEPROM_ANCHO + sizeof(float), v);
  if (h >= ROSA_ANCHO_MIN && h <= ROSA_ANCHO_MAX && v >= ROSA_ANCHO_MIN && v <= ROSA_ANCHO_MAX) { rosaAnchoH = h; rosaAnchoV = v; }
}

// Punto i de la tabla en el marco local de la rosa, con el ancho y la escala de su pétalo aplicados.
// El pétalo se decide con el punto ORIGINAL: x < 0 horizontal, x >= 0 vertical (y >= 0 el de arriba).
void rosaLocal(int i, float &xl, float &yl) {
  static const float ux = cos(radians(ROSA_EJE_V)), uy = sin(radians(ROSA_EJE_V));
  xl = pgm_read_float(&ROSA_PTS[i][0]);
  yl = pgm_read_float(&ROSA_PTS[i][1]);
  if (xl < 0) {                                  // horizontal: el lado es y
    xl *= rosaEscH;
    yl *= rosaEscH * rosaAnchoH;
    return;
  }
  float vy = yl >= 0 ? uy : -uy;                 // eje del pétalo de arriba (+67°) o del de abajo (-67°)
  float a = xl * ux + yl * vy;                   // a lo largo del eje: no cambia
  float p = (yl * ux - xl * vy) * rosaAnchoV;    // de lado: se multiplica por el ancho
  xl = (a * ux - p * vy) * rosaEscV;
  yl = (a * vy + p * ux) * rosaEscV;
}

// Factores, largo (punta más lejana al centro) y ancho (de lado a lado del eje) de cada pétalo, en mm.
void imprimirEscala() {
  static const float ux = cos(radians(ROSA_EJE_V)), uy = sin(radians(ROSA_EJE_V));
  float rh = 0, rv = 0, h0 = 0, h1 = 0, v0 = 0, v1 = 0;
  for (int i = 0; i < ROSA_NPTS; i++) {
    bool horizontal = pgm_read_float(&ROSA_PTS[i][0]) < 0;
    bool arriba = pgm_read_float(&ROSA_PTS[i][1]) >= 0;
    float x, y;
    rosaLocal(i, x, y);
    float r = hypot(x, y);
    if (horizontal) { rh = max(rh, r); h0 = min(h0, y); h1 = max(h1, y); }
    else if (arriba) { float p = y * ux - x * uy; rv = max(rv, r); v0 = min(v0, p); v1 = max(v1, p); }
  }
  Serial.print(F("L rosa: horizontal tamano x"));
  Serial.print(rosaEscH, 3);
  Serial.print(F(" ancho x"));
  Serial.print(rosaAnchoH, 3);
  Serial.print(F(" -> largo "));
  Serial.print(rh, 1);
  Serial.print(F(" mm, ancho "));
  Serial.print(h1 - h0, 1);
  Serial.print(F(" mm | verticales tamano x"));
  Serial.print(rosaEscV, 3);
  Serial.print(F(" ancho x"));
  Serial.print(rosaAnchoV, 3);
  Serial.print(F(" -> largo "));
  Serial.print(rv, 1);
  Serial.print(F(" mm, ancho "));
  Serial.print(v1 - v0, 1);
  Serial.println(F(" mm"));
}

// ¿Toda la rosa, con la escala y el ancho actuales, queda al alcance? (si no, ya imprimió el punto)
bool rosaCabe() {
  float largo;
  return recorrerRosa(false, V_ROSA_DEF, largo);
}

// Toda la configuración en una línea, fácil de leer para el panel: NCFG k1 k2 k3 kz zp_mm cx cy
void imprimirCfg() {
  Serial.print(F("NCFG"));
  for (int i = 0; i < 4; i++) { Serial.print(' '); Serial.print(PASOS_UNIDAD[i], 4); }
  Serial.print(' '); Serial.print(zPintar / PASOS_UNIDAD[3], 2);
  Serial.print(' '); Serial.print(rosaX, 1);
  Serial.print(' '); Serial.println(rosaY, 1);
}

// Dónde está el plumón según los pasos contados (J3 en 0). mm.
void posicionPlumon(float &x, float &y) {
  float a = radians(eje[0].pos / PASOS_UNIDAD[0]);
  float b = radians(eje[1].pos / PASOS_UNIDAD[1]);
  float le = L2 + RADIO_PLUMON;
  x = L1 * cos(a) + le * cos(a + b);
  y = L1 * sin(a) + le * sin(a + b);
}

void imprimirZPintar() {
  Serial.print(F("L altura de pintar: "));
  if (!zPintar) { Serial.println(F("sin guardar (la rosa no mueve Z)")); return; }
  Serial.print(zPintar / PASOS_UNIDAD[3], 2);
  Serial.println(F(" mm desde el cero"));
}

// Lleva Z (motor 4) a 'obj' pasos con rampa, a vMax pasos/s.
bool irZv(long obj, float vMax) {
  long dd = obj - eje[3].pos;
  if (!dd) return true;
  dir(3, dd >= 0);
  delayMicroseconds(5);
  long total = labs(dd);
  int8_t s = dd >= 0 ? 1 : -1;
  for (long p = 0; p < total; p++) {
    unsigned int medio = 500000.0 / velocidadA(p, total, min(vMax, V_EJE[3]), A_EJE[3]);
    digitalWrite(STEP[3], HIGH);
    delayMicroseconds(medio);
    digitalWrite(STEP[3], LOW);
    delayMicroseconds(medio);
    eje[3].pos += s;
    if ((p & 31) == 0 && abortar()) return false;
  }
  return true;
}

bool irZ(long obj) { return irZv(obj, V_MAX_Z); }

bool abortar() {
  atenderCabezal();
  if (Serial.available() && Serial.peek() == '!') { Serial.read(); imanApagar(F("paro")); return true; }
  return false;
}

// delay() que sigue atendiendo el cabezal; false si llegó "!".
bool esperar(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms)
    if (abortar()) return false;
  return true;
}

float envolver(float a) {
  while (a > 180) a -= 360;
  while (a <= -180) a += 360;
  return a;
}

// Punto i de la tabla, con la escala y el ancho de su pétalo, girado ROSA_ALFA y puesto en el centro de la rosa (mm de mesa).
void rosaPunto(int i, float &x, float &y) {
  static const float ca = cos(radians(ROSA_ALFA)), sa = sin(radians(ROSA_ALFA));
  float xl, yl;
  rosaLocal(i, xl, yl);
  x = rosaX + ca * xl - sa * yl;
  y = rosaY + sa * xl + ca * yl;
}

// IK del plumón con el codo en theta2 negativo (como mathbot_mega). Grados.
bool ik(float x, float y, float &t1, float &t2) {
  float le = L2 + RADIO_PLUMON;
  float c2 = (x * x + y * y - L1 * L1 - le * le) / (2 * L1 * le);
  if (c2 < -1 || c2 > 1) return false;
  float b = -acos(c2);
  t1 = envolver(degrees(atan2(y, x) - atan2(le * sin(b), L1 + le * cos(b))));
  t2 = degrees(b);
  return t1 >= -150 && t1 <= 150 && t2 >= -150 && t2 <= 150;
}

// Lleva J1-J3 a 'obj' (pasos) con rampa; los tres llegan juntos. El eje mas lento de los que se
// mueven marca el ritmo: así un J3 con poco par no arrastra a los demas ni al reves.
bool irArticular(const long obj[3]) {
  long d[3], acum[3] = { 0, 0, 0 }, total = 0;
  int8_t s[3];
  float vMax = V_ACERCA, acel = ACEL;
  bool primero = true;
  for (int i = 0; i < 3; i++) {
    long dd = obj[i] - eje[i].pos;
    s[i] = dd >= 0 ? 1 : -1;
    d[i] = labs(dd);
    if (d[i] > total) total = d[i];
    if (d[i]) {
      if (primero) { vMax = V_EJE[i]; acel = A_EJE[i]; primero = false; }
      else { vMax = min(vMax, V_EJE[i]); acel = min(acel, A_EJE[i]); }
    }
    dir(i, dd >= 0);
  }
  delayMicroseconds(5);
  for (long p = 0; p < total; p++) {
    unsigned int medio = 500000.0 / velocidadA(p, total, vMax, acel);
    bool da[3];
    for (int i = 0; i < 3; i++) {
      acum[i] += d[i];
      da[i] = acum[i] >= total;
      if (da[i]) { acum[i] -= total; digitalWrite(STEP[i], HIGH); eje[i].pos += s[i]; }
    }
    delayMicroseconds(medio);
    for (int i = 0; i < 3; i++)
      if (da[i]) digitalWrite(STEP[i], LOW);
    delayMicroseconds(medio);
    if ((p & 31) == 0 && abortar()) return false;
  }
  return true;
}

// Órdenes mientras se traza la rosa. Aquí se lee la serie entera (no solo el primer carácter, como en
// abortar()): "!" para en seco, "pa" + Enter pausa y "co" + Enter sigue. 0 nada, 1 paro, 2 pa, 3 co.
char rosaLin[8];
uint8_t nRosaLin = 0;
int rosaOrden() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '!') { nRosaLin = 0; return 1; }
    if (c == '\n' || c == '\r') {
      if (!nRosaLin) continue;
      rosaLin[nRosaLin] = 0;
      nRosaLin = 0;
      if (!strcmp(rosaLin, "pa")) return 2;
      if (!strcmp(rosaLin, "co")) return 3;
      Serial.print(F("L durante la rosa solo valen pa (pausa), co (sigue) y ! (paro); se ignora: "));
      Serial.println(rosaLin);
    } else if (nRosaLin < sizeof(rosaLin) - 1) rosaLin[nRosaLin++] = c;
  }
  return 0;
}

// Atiende el cabezal y las órdenes del trazo; false = paro. En la pausa J1 y J2 se quedan donde iban
// (energizados, así no pierden la posición), el plumón sube y al seguir baja en el mismo punto.
bool rosaAtender() {
  atenderCabezal();
  int o = rosaOrden();
  if (o == 1) { imanApagar(F("paro")); return false; }
  if (o != 2) return true;
  Serial.println(F("NROSA PAUSA"));
  Serial.println(F("L rosa en PAUSA: el plumon sube. co sigue, ! para"));
  imprimirPosicion();
  if (zPintar && !irZ(0)) return false;
  for (;;) {
    atenderCabezal();
    o = rosaOrden();
    if (o == 1) { imanApagar(F("paro")); return false; }
    if (o == 3) break;
    if (o == 2) Serial.println(F("L ya esta en pausa: co sigue, ! para"));
  }
  Serial.println(F("NROSA SIGUE"));
  Serial.println(F("L rosa sigue: baja el plumon..."));
  if (zPintar && !irZ(zPintar)) return false;
  if (!esperar(300)) return false;
  tRosa = micros();   // el reloj del trazo arranca de nuevo: sin esto recuperaría la pausa a ráfagas
  return true;
}

// Tramo a velocidad constante: J1 y J2 llegan a 'obj' en T segundos.
bool tramo(const long obj[3], float T) {
  long d[3], acum[3] = { 0, 0, 0 }, n = 0;
  int8_t s[3];
  for (int i = 0; i < 3; i++) {
    long dd = obj[i] - eje[i].pos;
    s[i] = dd >= 0 ? 1 : -1;
    d[i] = labs(dd);
    if (d[i] > n) n = d[i];
    dir(i, dd >= 0);
  }
  if (!n) return true;
  unsigned long dt = T * 1e6 / n;
  if ((long)(micros() - tRosa) > 3000) tRosa = micros();  // si el cálculo se atrasó, no recuperar a ráfagas
  for (long k = 0; k < n; k++) {
    while ((long)(micros() - tRosa) < 0) {}
    bool da[3];
    for (int i = 0; i < 3; i++) {
      acum[i] += d[i];
      da[i] = acum[i] >= n;
      if (da[i]) { acum[i] -= n; digitalWrite(STEP[i], HIGH); eje[i].pos += s[i]; }
    }
    delayMicroseconds(3);
    for (int i = 0; i < 3; i++)
      if (da[i]) digitalWrite(STEP[i], LOW);
    tRosa += dt;
    if ((k & 15) == 0 && !rosaAtender()) return false;
  }
  return true;
}

// Recorre la tabla punto a punto (≈1 mm entre puntos, por la escala); si 'trazar' es falso solo comprueba que cada punto se alcanza.
bool recorrerRosa(bool trazar, float v, float &largo) {
  float xa, ya, t1, t2;
  rosaPunto(0, xa, ya);
  largo = 0;
  for (int i = 1; i < ROSA_NPTS; i++) {
    float px, py;
    rosaPunto(i, px, py);
    float d = hypot(px - xa, py - ya);
    if (!ik(px, py, t1, t2)) {
      Serial.print(F("L rosa fuera de alcance en "));
      Serial.print(px, 0); Serial.print(F(", ")); Serial.println(py, 0);
      return false;
    }
    if (trazar) {
      long obj[3] = { lround(t1 * PASOS_UNIDAD[0]), lround(t2 * PASOS_UNIDAD[1]), eje[2].pos };
      if (!tramo(obj, d / v)) return false;
      if (millis() - tReporte >= REPORTE_MS) { tReporte = millis(); imprimirPosicion(); }
    }
    largo += d;
    xa = px; ya = py;
  }
  return true;
}

void rosa(float v) {
  float largo, x, y, t1, t2;
  Serial.println(F("   rosa: comprobando alcance..."));
  if (!recorrerRosa(false, v, largo)) return;
  Serial.print(F("   rosa alcanzable: "));
  Serial.print(largo, 0);
  Serial.print(F(" mm, unos "));
  Serial.print(largo / v, 0);
  Serial.println(F(" s de trazo"));

  digitalWrite(EN, LOW);
  energizados = true;
  delay(100);
  rosaPunto(0, x, y);
  ik(x, y, t1, t2);
  // J3 al angulo calibrado del plumon (0 de fabrica): la rosa se traza con el plumón al frente
  long inicio[3] = { lround(t1 * PASOS_UNIDAD[0]), lround(t2 * PASOS_UNIDAD[1]), lround(phiPlumon * PASOS_UNIDAD[2]) };
  bool ok = true;
  if (zPintar) {
    Serial.println(F("   plumon arriba..."));
    ok = irZ(0);
  } else Serial.println(F("L sin altura de pintar guardada: Z no se mueve (ver zp)"));
  if (ok) {
    Serial.println(F("   al centro de la rosa..."));
    ok = irArticular(inicio);
  }
  if (ok && zPintar) {
    Serial.println(F("   bajando plumon..."));
    ok = irZ(zPintar);
  }
  if (ok) ok = esperar(500);
  if (ok) {
    Serial.println(F("   trazando..."));
    unsigned long t0 = millis();
    tRosa = micros();
    ok = recorrerRosa(true, v, largo);
    if (ok) {
      Serial.print(F("   rosa terminada en "));
      Serial.print((millis() - t0) / 1000.0, 1);
      Serial.println(F(" s"));
    }
  }
  if (ok) ok = esperar(500);
  if (ok && zPintar) {
    Serial.println(F("   subiendo plumon..."));
    ok = irZ(0);
  }
  if (ok) {
    Serial.println(F("   regreso al cero..."));
    const long cero[3] = { 0, 0, lround(phiPlumon * PASOS_UNIDAD[2]) };
    ok = irArticular(cero);
  }
  Serial.println(ok ? F("   listo (drivers energizados; se sueltan solos en 30 s)")
                    : F("L PARO: rosa detenida, drivers energizados"));
  tQuieto = millis();
  reportar = true;
}

// ---------------------------------------------------------------- barrido exploratorio + pick & place
// El cabezal lleva las tres herramientas a 55 mm del eje de J3: plumon en phi 0, electroiman en 120,
// sensor en 240. Poniendo J3 = -phi la herramienta queda sobre la linea del brazo 2, asi que la MISMA
// IK del plumon (le = L2 + 55) vale para las tres: para un (x, y) dado J1 y J2 no cambian al cambiar
// de herramienta, solo gira J3. Por eso el objeto que ve el sensor se recoge sin recalcular nada.
const float V_Z_PICK = 700;        // pasos/s de Z en la rutina del iman (7 mm/s): con V_MAX_Z no daria tiempo

const int MAX_WP = 6;
struct Wp { float x, y; };
Wp wp[MAX_WP];
int nWp = 0;

// Valores de fabrica del bloque; todo se guarda en la EEPROM (direccion 32).
const float BARR_RADIO_DEF = 250.0;   // mm desde el eje de J1 (el arco es un circulo centrado en la base)
const float BARR_ANG_DEF = 60.0;      // el barrido va de -ANG a +ANG en J1
const float BARR_V_DEF = 8, BARR_V_MAX = 30;   // grados/s de J1
const float DEST_X_DEF = 95.0, DEST_Y_DEF = 265.0;    // bandeja del proyecto; queda fuera del arco (CALIBRAR con pd)
const long ZEXPL_MARGEN_DEF = 500;    // el barrido pasa 5 mm sobre la altura de agarre
const long ZIMAN_OFFSET_DEF = 1000;   // el iman sobresale 10 mm menos que el plumon: baja 10 mm mas

float barrRadio = BARR_RADIO_DEF, barrAng = BARR_ANG_DEF;
float destX = DEST_X_DEF, destY = DEST_Y_DEF;
long zIman = 0, zExplora = 0;         // pasos de Z desde el cero (0 = sin calibrar)

const int EEPROM_PICK = 32;           // zIman, zExplora, barrRadio, barrAng, destX, destY + firma
const long FIRMA_P = 0x5049;

void guardarPick() {
  int d = EEPROM_PICK;
  EEPROM.put(d, zIman);        d += sizeof(long);
  EEPROM.put(d, zExplora);     d += sizeof(long);
  EEPROM.put(d, barrRadio);    d += sizeof(float);
  EEPROM.put(d, barrAng);      d += sizeof(float);
  EEPROM.put(d, destX);        d += sizeof(float);
  EEPROM.put(d, destY);        d += sizeof(float);
  EEPROM.put(d, FIRMA_P);
}

void valoresPickFabrica() {
  barrRadio = BARR_RADIO_DEF; barrAng = BARR_ANG_DEF;
  destX = DEST_X_DEF; destY = DEST_Y_DEF;
  zIman = zPintar ? zPintar + ZIMAN_OFFSET_DEF : 0;      // el iman queda 10 mm mas abajo que el plumon
  zExplora = zIman ? zIman - ZEXPL_MARGEN_DEF : 0;
}

void cargarPick() {
  long firma;
  EEPROM.get(EEPROM_PICK + 2 * (int)sizeof(long) + 4 * (int)sizeof(float), firma);
  if (firma != FIRMA_P) { valoresPickFabrica(); return; }
  int d = EEPROM_PICK;
  EEPROM.get(d, zIman);        d += sizeof(long);
  EEPROM.get(d, zExplora);     d += sizeof(long);
  EEPROM.get(d, barrRadio);    d += sizeof(float);
  EEPROM.get(d, barrAng);      d += sizeof(float);
  EEPROM.get(d, destX);        d += sizeof(float);
  EEPROM.get(d, destY);
}

// Bloque 4 de la EEPROM (direccion 140): phiPlumon, phiSensor, phiIman, imanTopeS, imanPickS.
const int EEPROM_CAB = 140;
const long FIRMA_H = 0x4348;

void guardarCabezal() {
  int d = EEPROM_CAB;
  EEPROM.put(d, phiPlumon);   d += sizeof(float);
  EEPROM.put(d, phiSensor);   d += sizeof(float);
  EEPROM.put(d, phiIman);     d += sizeof(float);
  EEPROM.put(d, imanTopeS);   d += sizeof(long);
  EEPROM.put(d, imanPickS);   d += sizeof(long);
  EEPROM.put(d, FIRMA_H);
}

void valoresCabezalFabrica() {
  phiPlumon = PHI_PLUMON_DEF;
  phiSensor = PHI_SENSOR_DEF;
  phiIman = PHI_IMAN_DEF;
  imanTopeS = IMAN_TOPE_DEF;
  imanPickS = IMAN_PICK_DEF;
}

void cargarCabezal() {
  long firma;
  EEPROM.get(EEPROM_CAB + 3 * (int)sizeof(float) + 2 * (int)sizeof(long), firma);
  if (firma != FIRMA_H) { valoresCabezalFabrica(); return; }
  int d = EEPROM_CAB;
  EEPROM.get(d, phiPlumon);   d += sizeof(float);
  EEPROM.get(d, phiSensor);   d += sizeof(float);
  EEPROM.get(d, phiIman);     d += sizeof(float);
  EEPROM.get(d, imanTopeS);   d += sizeof(long);
  EEPROM.get(d, imanPickS);
  if (fabs(phiPlumon) > PHI_MAX || fabs(phiSensor) > PHI_MAX || fabs(phiIman) > PHI_MAX
      || imanTopeS < 1 || imanTopeS > IMAN_TOPE_MAX
      || imanPickS < 1 || imanPickS > IMAN_PICK_MAX) valoresCabezalFabrica();
}

// Calibracion del cabezal, legible y en una linea para el panel: NHCFG plumon sensor iman tope pick
void imprimirHCfg() {
  Serial.print(F("L cabezal: plumon J3 = "));
  Serial.print(phiPlumon, 1);
  Serial.print(F(" | sensor J3 = "));
  Serial.print(phiSensor, 1);
  Serial.print(F(" | iman J3 = "));
  Serial.print(phiIman, 1);
  Serial.print(F(" grados (del sensor al iman giran "));
  Serial.print(phiIman - phiSensor, 0);
  Serial.println(F(")"));
  Serial.print(F("L iman: tope de e = "));
  Serial.print(imanTopeS);
  Serial.print(F(" s | tope en la recogida = "));
  Serial.print(imanPickS);
  Serial.println(F(" s"));
  Serial.print(F("NHCFG "));
  Serial.print(phiPlumon, 1);
  Serial.print(' '); Serial.print(phiSensor, 1);
  Serial.print(' '); Serial.print(phiIman, 1);
  Serial.print(' '); Serial.print(imanTopeS);
  Serial.print(' '); Serial.println(imanPickS);
}

// Una linea para el panel: NPCFG ziman_mm zexpl_mm radio semiang destx desty
void imprimirPCfg() {
  Serial.print(F("NPCFG "));
  Serial.print(zIman / PASOS_UNIDAD[3], 2);
  Serial.print(' '); Serial.print(zExplora / PASOS_UNIDAD[3], 2);
  Serial.print(' '); Serial.print(barrRadio, 1);
  Serial.print(' '); Serial.print(barrAng, 1);
  Serial.print(' '); Serial.print(destX, 1);
  Serial.print(' '); Serial.println(destY, 1);
}

void imprimirWp(int i) {
  Serial.print(F("NWP "));
  Serial.print(i + 1);
  Serial.print(' '); Serial.print(wp[i].x, 1);
  Serial.print(' '); Serial.println(wp[i].y, 1);
}

void imprimirWps() {
  if (!nWp) { Serial.println(F("NWP0")); Serial.println(F("L sin waypoints: manda b para barrer")); return; }
  for (int i = 0; i < nWp; i++) imprimirWp(i);
}

// J2 que pone la herramienta a 'r' mm del eje de J1 (codo negativo, igual que la rosa).
bool j2DeRadio(float r, float &t2) {
  float le = L2 + RADIO_PLUMON;
  float c2 = (r * r - L1 * L1 - le * le) / (2 * L1 * le);
  if (c2 < -1 || c2 > 1) return false;
  t2 = degrees(-acos(c2));
  return t2 >= -150 && t2 <= 150;
}

// Rumbo de la herramienta (grados desde +X, visto desde la base) cuando J1 = 0, con J2 en t2.
// J1 NO es el rumbo: con el codo doblado hay un desfase fijo. El arco se centra en +X restandolo,
// asi "ba 60" barre de -60 a +60 grados de MESA, no de J1.
float desfaseHerr(float t2) {
  float le = L2 + RADIO_PLUMON;
  float b = radians(t2);
  return degrees(atan2(le * sin(b), L1 + le * cos(b)));
}

// Extremos del barrido en pasos de J1 para el radio r y el medio angulo a; false si J1 se pasaria de +-150.
bool arcoJ1(float r, float a, long &ini, long &fin) {
  float t2;
  if (!j2DeRadio(r, t2)) return false;
  float off = desfaseHerr(t2);
  float j1a = -a - off, j1b = a - off;
  if (fabs(j1a) > 150 || fabs(j1b) > 150) return false;
  ini = lround(j1a * PASOS_UNIDAD[0]);
  fin = lround(j1b * PASOS_UNIDAD[0]);
  return true;
}

// Guarda el centro del objeto: 'pasosJ1' es el punto medio entre el flanco de entrada y el de salida.
void registrarWp(long pasosJ1) {
  if (nWp >= MAX_WP) { Serial.println(F("L lista de waypoints llena")); return; }
  float a = radians(pasosJ1 / PASOS_UNIDAD[0]);
  float b = radians(eje[1].pos / PASOS_UNIDAD[1]);
  float le = L2 + RADIO_PLUMON;
  wp[nWp].x = L1 * cos(a) + le * cos(a + b);
  wp[nWp].y = L1 * sin(a) + le * sin(a + b);
  nWp++;
  imprimirWp(nWp - 1);
}

// Gira SOLO J1 hasta 'obj' a vMax pasos/s. Con J2 quieto la herramienta describe un arco de radio
// constante centrado en la base, que es el semicirculo exploratorio. Lee el sensor en cada paso.
bool barrerJ1(long obj, float vMax, bool registrar) {
  long dd = obj - eje[0].pos;
  if (!dd) return true;
  dir(0, dd >= 0);
  delayMicroseconds(5);
  long total = labs(dd);
  int8_t sg = dd >= 0 ? 1 : -1;
  bool enMetal = (sensorEstable == LOW);
  long posEntra = eje[0].pos;
  sensorFlanco = false;
  for (long p = 0; p < total; p++) {
    unsigned int medio = 500000.0 / velocidad(p, total, vMax);
    digitalWrite(STEP[0], HIGH);
    delayMicroseconds(medio);
    digitalWrite(STEP[0], LOW);
    delayMicroseconds(medio);
    eje[0].pos += sg;
    atenderCabezal();
    if (registrar && sensorFlanco) {
      sensorFlanco = false;
      if (sensorEstable == LOW) { posEntra = sensorPosFlanco; enMetal = true; }
      else if (enMetal) { registrarWp((posEntra + sensorPosFlanco) / 2); enMetal = false; }
    }
    if ((p & 31) == 0) {
      if (Serial.available() && Serial.peek() == '!') { Serial.read(); imanApagar(F("paro")); return false; }
      if (millis() - tReporte >= REPORTE_MS) { tReporte = millis(); imprimirPosicion(); }
    }
  }
  if (registrar && enMetal) registrarWp((posEntra + eje[0].pos) / 2);   // el objeto seguia bajo el sensor
  return true;
}

// Que herramienta esta al frente ahora, segun la cuenta de J3.
void imprimirCabezal() {
  float phi = eje[2].pos / PASOS_UNIDAD[2];
  Serial.print(F("L cabezal: J3 = "));
  Serial.print(phi, 1);
  Serial.print(F(" grados -> "));
  if (fabs(envolver(phi - phiPlumon)) < 15) Serial.println(F("plumon al frente"));
  else if (fabs(envolver(phi - phiIman)) < 15) Serial.println(F("electroiman al frente"));
  else if (fabs(envolver(phi - phiSensor)) < 15) Serial.println(F("sensor al frente"));
  else Serial.println(F("ninguna herramienta al frente (usa hp, hi o hs)"));
}

// Gira SOLO J3 hasta 'phi' grados y deja el brazo quieto. Primero sube el cabezal: girar con una
// herramienta abajo la arrastraria por la mesa. Se hace aparte de los movimientos de J1/J2 para que
// se vea girar y para que la cuenta de J3 quede impresa: si "P" marca el giro y el disco no se mueve,
// el problema esta en el driver del slot Z o en su cableado, no en el programa.
bool girarCabezal(float phi, const __FlashStringHelper *que) {
  if (!irZv(0, V_Z_PICK)) return false;
  long obj = lround(phi * PASOS_UNIDAD[2]);
  if (obj == eje[2].pos) {
    Serial.print(F("   el cabezal ya tiene el "));
    Serial.print(que);
    Serial.println(F(" al frente"));
    return true;
  }
  float giro = (obj - eje[2].pos) / PASOS_UNIDAD[2];
  if (fabs(giro) > PHI_MAX + 0.5) {       // mas de una vuelta: el cable del sensor y del iman no da
    Serial.print(F("L ese giro serian "));
    Serial.print(giro, 0);
    Serial.println(F(" grados de J3, mas de 360: pon el cabezal a mano o revisa hc"));
    return false;
  }
  Serial.print(F("   girando el cabezal "));
  Serial.print(giro, 0);
  Serial.print(F(" grados ("));
  Serial.print(giro > 0 ? F("izquierda") : F("derecha"));
  Serial.print(F(") hasta J3 = "));
  Serial.print(phi, 0);
  Serial.print(F(": "));
  Serial.print(que);
  Serial.println(F(" al frente..."));
  long act[3] = { eje[0].pos, eje[1].pos, obj };
  bool ok = irArticular(act);
  imprimirPosicion();     // asi se ve si J3 conto el giro
  imprimirCabezal();
  return ok;
}

// Lleva la herramienta que esta en 'phiJ3' al punto (x, y) con J1, J2 y J3 a la vez.
bool llevarHerramienta(float x, float y, float phiJ3) {
  float t1, t2;
  if (!ik(x, y, t1, t2)) {
    Serial.print(F("L fuera de alcance: "));
    Serial.print(x, 0); Serial.print(F(", ")); Serial.println(y, 0);
    return false;
  }
  long obj[3] = { lround(t1 * PASOS_UNIDAD[0]), lround(t2 * PASOS_UNIDAD[1]), lround(phiJ3 * PASOS_UNIDAD[2]) };
  return irArticular(obj);
}

// Barrido: J3 al sensor, J2 al radio pedido, Z a la altura de barrido y J1 de -barrAng a +barrAng.
void barrido(float vGrados, bool volverPlumon) {
  if (!zExplora) { Serial.println(F("L sin altura de barrido: baja con g4 hasta 5 mm sobre la mesa y manda bc")); return; }
  float t2;
  long j1Ini, j1Fin;
  if (!j2DeRadio(barrRadio, t2)) { Serial.print(F("L radio de barrido fuera de alcance: ")); Serial.println(barrRadio, 0); return; }
  if (!arcoJ1(barrRadio, barrAng, j1Ini, j1Fin)) { Serial.println(F("L ese arco se sale del rango de J1 (+-150): baja ba o cambia br)")); return; }
  nWp = 0;
  Serial.println(F("NWP0"));
  if (imanOn) imanApagar(F("barrido"));
  digitalWrite(EN, LOW);
  energizados = true;
  delay(100);
  Serial.println(F("   subiendo el cabezal..."));
  bool ok = irZv(0, V_Z_PICK);
  // El cero deja el PLUMON al frente: hay que girar J3 +120 (a la izquierda) para traer el sensor.
  if (ok) ok = girarCabezal(phiSensor, F("sensor"));
  if (ok) {
    Serial.println(F("   al inicio del arco..."));
    long ini[3] = { j1Ini, lround(t2 * PASOS_UNIDAD[1]), lround(phiSensor * PASOS_UNIDAD[2]) };
    ok = irArticular(ini);
  }
  if (ok) { Serial.println(F("   bajando a la altura de barrido...")); ok = irZv(zExplora, V_Z_PICK); }
  while (ok && !sensorAlimentado()) ok = esperar(100);   // el sensor acaba de recuperar la energia
  if (ok) ok = esperar(300);
  if (ok) {
    Serial.print(F("   barriendo "));
    Serial.print(2 * barrAng, 0);
    Serial.print(F(" grados a r = "));
    Serial.print(barrRadio, 0);
    Serial.println(F(" mm..."));
    ok = barrerJ1(j1Fin, constrain(vGrados * PASOS_UNIDAD[0], 50.0, (double)V_MAX), true);
  }
  if (ok) ok = irZv(0, V_Z_PICK);
  if (ok && volverPlumon) ok = girarCabezal(phiPlumon, F("plumon"));   // el cabezal vuelve como estaba
  if (ok) {
    Serial.print(F("   barrido terminado: "));
    Serial.print(nWp);
    Serial.println(F(" objeto(s)"));
    imprimirWps();
  } else Serial.println(F("L PARO: barrido detenido"));
  tQuieto = millis();
  reportar = true;
}

// Pick & place del waypoint n (1..nWp): iman al frente, baja, agarra, lleva al destino y suelta.
bool recoger(int n, bool volverPlumon) {
  if (n < 1 || n > nWp) { Serial.println(F("L no hay ese waypoint (b para barrer, w para verlos)")); return false; }
  if (!zIman) { Serial.println(F("L sin altura de agarre: baja con g4 hasta la mesa y manda ic")); return false; }
  float t1, t2;
  if (!ik(destX, destY, t1, t2)) { Serial.println(F("L el destino esta fuera de alcance (pd x y)")); return false; }
  digitalWrite(EN, LOW);
  energizados = true;
  delay(100);
  Serial.print(F("   recogiendo el waypoint "));
  Serial.println(n);
  bool ok = irZv(0, V_Z_PICK);
  if (ok) ok = girarCabezal(phiIman, F("electroiman"));
  if (ok) { Serial.println(F("   sobre el objeto...")); ok = llevarHerramienta(wp[n - 1].x, wp[n - 1].y, phiIman); }
  if (ok) { Serial.println(F("   bajando...")); ok = irZv(zIman, V_Z_PICK); }
  while (ok && tImanOff && millis() - tImanOff < IMAN_DESCANSO_MS) ok = esperar(50);   // descanso del iman
  if (ok) ok = imanEncenderT(imanPickS * 1000UL, imanPickS * 1000UL);
  if (ok) ok = esperar(400);
  if (ok) { Serial.println(F("   levantando con el objeto...")); ok = irZv(0, V_Z_PICK); }
  if (ok) { Serial.println(F("   al destino...")); ok = llevarHerramienta(destX, destY, phiIman); }
  if (ok) { Serial.println(F("   bajando al destino...")); ok = irZv(zIman, V_Z_PICK); }
  imanApagar(F("suelta"));
  if (ok) ok = esperar(400);
  if (ok) { Serial.println(F("   subiendo...")); ok = irZv(0, V_Z_PICK); }
  if (ok && volverPlumon) ok = girarCabezal(phiPlumon, F("plumon"));
  Serial.println(ok ? F("   listo") : F("L PARO: rutina detenida (si llevaba el objeto, se solto)"));
  tQuieto = millis();
  reportar = true;
  return ok;
}

// ---------------------------------------------------------------- jog
bool algoSeMueve() {
  for (int i = 0; i < 4; i++)
    if (eje[i].sentido || eje[i].objetivo) return true;
  return false;
}

void imprimirPosicion() {
  Serial.print('P');
  for (int i = 0; i < 4; i++) {
    Serial.print(' ');
    Serial.print(eje[i].pos / PASOS_UNIDAD[i], 2);
  }
  Serial.println();
}

void pararYa() {
  imanApagar(F("paro"));
  for (int i = 0; i < 4; i++) eje[i].sentido = eje[i].objetivo = 0;
  tQuieto = millis();
  reportar = true;
}

// Un paso del motor i si ya le toca, con rampa trapezoidal (v² = v0² ± 2·a por paso).
void atenderEje(int i, unsigned long ahora) {
  Eje &e = eje[i];
  if (e.objetivo && millis() - e.tVivo > VIVO_MS) e.objetivo = 0;  // el panel dejó de mandar: frena
  if (!e.sentido) {
    if (!e.objetivo) return;
    if (!energizados) { digitalWrite(EN, LOW); energizados = true; delay(2); }
    dir(i, e.objetivo > 0);
    delayMicroseconds(5);
    e.sentido = e.objetivo;
    e.vel = min(vArranque, e.vObj);
    e.proximo = ahora;
  }
  if ((long)(ahora - e.proximo) < 0) return;

  digitalWrite(STEP[i], HIGH);
  delayMicroseconds(3);
  digitalWrite(STEP[i], LOW);
  e.pos += e.sentido;
  tQuieto = millis();

  const float a2 = 2.0 * ACEL_JOG[i];
  if (e.objetivo != e.sentido) {             // frenar (o frenar para cambiar de sentido)
    float v2 = e.vel * e.vel - a2;
    if (v2 <= vArranque * vArranque) { e.sentido = 0; reportar = true; return; }
    e.vel = sqrt(v2);
  } else if (e.vel > e.vObj) {               // bajaron la velocidad
    float v2 = e.vel * e.vel - a2;
    e.vel = v2 > e.vObj * e.vObj ? sqrt(v2) : e.vObj;
  } else if (e.vel < e.vObj) {               // acelerando
    e.vel = min(e.vObj, (float)sqrt(e.vel * e.vel + a2));
  }
  e.proximo += (unsigned long)(1e6 / e.vel);
  if ((long)(ahora - e.proximo) > 0) e.proximo = ahora;  // si el lazo se atrasó, no recuperar a ráfagas
}

// ---------------------------------------------------------------- órdenes
void ejecutar(char *s) {
  while (*s == ' ') s++;
  if (!*s) return;

  if ((s[0] == '+' || s[0] == '-') && s[1] >= '1' && s[1] <= '4') {
    Eje &e = eje[s[1] - '1'];
    float v = atof(s + 2);
    e.vObj = constrain(v > 0 ? v : V_JOG_DEF, 50, V_JOG_MAX);
    e.objetivo = s[0] == '+' ? 1 : -1;
    e.tVivo = millis();
    return;
  }
  if (s[0] == 'x' && s[1] >= '1' && s[1] <= '4') { eje[s[1] - '1'].objetivo = 0; return; }
  if (!strcmp(s, "s")) { for (int i = 0; i < 4; i++) eje[i].objetivo = 0; return; }
  if (!strcmp(s, "p")) { imprimirPosicion(); return; }

  // cabezal (antes de buscar dígitos: "e 3" no debe mover el motor 3)
  if (s[0] == 'e' && (s[1] == 0 || s[1] == ' ')) {
    long seg = s[1] ? atol(s + 2) : imanTopeS;
    if (seg < 1 || seg > imanTopeS) {
      Serial.print(F("L usa e 1 a e "));
      Serial.print(imanTopeS);
      Serial.println(F(" (sube el tope con et N si necesitas mas)"));
      return;
    }
    imanEncender(seg * 1000UL);
    return;
  }
  // topes de tiempo del iman: "et N" el de la orden "e", "ep N" el de la recogida. Los dos se guardan.
  if (s[0] == 'e' && s[1] == 't' && (s[2] == 0 || s[2] == ' ')) {
    if (s[2] == ' ') {
      long v = atol(s + 3);
      if (v < 1 || v > IMAN_TOPE_MAX) {
        Serial.print(F("L usa et 1 a et "));
        Serial.println(IMAN_TOPE_MAX);
        return;
      }
      imanTopeS = v;
      guardarCabezal();
    }
    imprimirHCfg();
    return;
  }
  if (s[0] == 'e' && s[1] == 'p' && (s[2] == 0 || s[2] == ' ')) {
    if (s[2] == ' ') {
      long v = atol(s + 3);
      if (v < 1 || v > IMAN_PICK_MAX) {
        Serial.print(F("L usa ep 1 a ep "));
        Serial.println(IMAN_PICK_MAX);
        return;
      }
      imanPickS = v;
      guardarCabezal();
    }
    imprimirHCfg();
    return;
  }
  if (!strcmp(s, "a")) { if (imanOn) imanApagar(F("orden")); else Serial.println(F("L iman ya apagado")); return; }
  if (!strcmp(s, "m")) { estadoCabezal(); return; }
  if (!strcmp(s, "c")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga para poner en cero")); return; }
    for (int i = 0; i < 4; i++) eje[i].pos = 0;
    imprimirPosicion();
    return;
  }
  if (!strcmp(s, "l")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga para soltar")); return; }
    digitalWrite(EN, HIGH);
    energizados = false;
    Serial.println(F("L drivers libres: si mueves los brazos a mano, la posicion contada deja de valer"));
    return;
  }

  // calibración: "g N grados" gira el joint N esos grados y se queda; "k N valor" cambia sus pasos por grado
  if (s[0] == 'g' && s[1] >= '1' && s[1] <= '4') {
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    float u = atof(s + 2);
    int j = s[1] - '1';
    // J3 llega a 360: del sensor al iman hay 240 grados de giro y la compensacion puede pedir mas.
    // J1, J2 y Z se quedan en 180 porque sin finales de carrera un giro grande choca con algo.
    float tope = j == 2 ? PHI_MAX : 180.0;
    if (u == 0 || fabs(u) > tope) {
      Serial.print(F("L usa g N grados, por ejemplo g1 30 o g1 -30 (max "));
      Serial.print(tope, 0);
      Serial.println(F(" en este eje; g3 llega a 360)"));
      return;
    }
    girarJoint(j, u);
    return;
  }
  if (!strcmp(s, "k0")) {
    for (int i = 0; i < 4; i++) PASOS_UNIDAD[i] = PASOS_UNIDAD_DEF[i];
    guardarEjes();
    imprimirPasosUnidad();
    imprimirCfg();
    return;
  }
  if (s[0] == 'k') {
    if (s[1] >= '1' && s[1] <= '4') {
      float v = atof(s + 2);
      if (v < 1 || v > 1000) { Serial.println(F("L usa k N valor, por ejemplo k3 10.0")); return; }
      PASOS_UNIDAD[s[1] - '1'] = v;
      guardarEjes();                 // queda guardado: ya no se pierde al reiniciar
    }
    imprimirPasosUnidad();
    imprimirCfg();
    return;
  }

  // velocidad y aceleracion por eje: "v" / "v N valor", "v0 valor" (arranque), "ac" / "ac N valor"
  if (!strcmp(s, "v") || !strcmp(s, "ac")) { imprimirVelocidades(); return; }
  if (!strcmp(s, "v00")) { valoresVelFabrica(); guardarVel(); imprimirVelocidades(); return; }
  if (s[0] == 'v' && s[1] == '0' && s[2] == ' ') {
    float v = atof(s + 3);
    if (v < 20 || v > 1000) { Serial.println(F("L usa v0 20 a v0 1000 (pasos/s del primer paso)")); return; }
    vArranque = v;
    guardarVel();
    imprimirVelocidades();
    return;
  }
  if (s[0] == 'v' && s[1] >= '1' && s[1] <= '4' && s[2] == ' ') {
    float v = atof(s + 3);
    if (v < 20 || v > 3000) { Serial.println(F("L usa v N 20 a 3000 (pasos/s), por ejemplo v3 200")); return; }
    V_EJE[s[1] - '1'] = v;
    guardarVel();
    imprimirVelocidades();
    return;
  }
  if (s[0] == 'a' && s[1] == 'c' && s[2] == ' ' && s[3] >= '1' && s[3] <= '4') {
    float a = atof(s + 4);
    if (a < 50 || a > 10000) { Serial.println(F("L usa ac N 50 a 10000 (pasos/s2), por ejemplo ac 3 400")); return; }
    A_EJE[s[3] - '1'] = a;
    guardarVel();
    imprimirVelocidades();
    return;
  }

  // prueba de repetibilidad: "pr N [ciclos]" hace ida y vuelta y la cuenta vuelve a cero
  if (s[0] == 'p' && s[1] == 'r' && s[2] >= '1' && s[2] <= '4' && (s[3] == 0 || s[3] == ' ')) {
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    int i = s[2] - '1';
    int n = s[3] == ' ' ? atoi(s + 4) : 5;
    if (n < 1 || n > 20) n = 5;
    pruebaRepetibilidad(i, n, i < 3 ? 90.0 : 5.0);
    return;
  }

  // sentido de giro: "d" los muestra, "d N" invierte el del motor N, "d N 0|1" lo pone explicito
  if (s[0] == 'd' && (s[1] == 0 || (s[1] >= '1' && s[1] <= '4' && (s[2] == 0 || s[2] == ' ')))) {
    if (!s[1]) { imprimirSentidos(); return; }
    int i = s[1] - '1';
    if (s[2] == ' ') {
      int v = atoi(s + 3);
      if (v != 0 && v != 1) { Serial.println(F("L usa d N 0 (normal) o d N 1 (invertido)")); return; }
      INVERTIR[i] = v == 1;
    } else INVERTIR[i] = !INVERTIR[i];
    guardarEjes();
    Serial.print(F("L motor "));
    Serial.print(i + 1);
    Serial.print(F(" ("));
    Serial.print(NOMBRE[i]);
    Serial.print(F("): + ahora va a "));
    Serial.println(lado(i, true));
    imprimirSentidos();
    return;
  }

  // pausa y sigue: solo los atiende rosaOrden() mientras se traza
  if (!strcmp(s, "pa") || !strcmp(s, "co")) { Serial.println(F("L pa y co solo valen mientras se traza la rosa")); return; }

  // escala de los pétalos: "rs" la muestra, "rs h v" la cambia (h horizontal, v verticales), "rs0" vuelve a 1 1
  if (!strcmp(s, "rs0")) { rosaEscH = rosaEscV = 1.0; guardarEscala(); imprimirEscala(); return; }
  if (s[0] == 'r' && s[1] == 's' && (s[2] == 0 || s[2] == ' ')) {
    if (s[2] == ' ') {
      char *fin;
      float h = strtod(s + 3, &fin);
      float v = strtod(fin, NULL);
      if (h < ROSA_ESC_MIN || h > ROSA_ESC_MAX || v < ROSA_ESC_MIN || v > ROSA_ESC_MAX) {
        Serial.println(F("L usa rs h v con los dos entre 0.5 y 1.5, por ejemplo rs 1 1.2"));
        return;
      }
      float hAnt = rosaEscH, vAnt = rosaEscV;
      rosaEscH = h;
      rosaEscV = v;
      if (!rosaCabe()) {
        rosaEscH = hAnt;
        rosaEscV = vAnt;
        Serial.println(F("L con esa escala la rosa se sale del alcance: no se cambio"));
        return;
      }
      guardarEscala();
    }
    imprimirEscala();
    return;
  }

  // ancho de los pétalos: "ra" lo muestra, "ra h v" lo cambia sin tocar el largo, "ra0" vuelve a 1 1
  if (!strcmp(s, "ra0")) { rosaAnchoH = rosaAnchoV = 1.0; guardarAncho(); imprimirEscala(); return; }
  if (s[0] == 'r' && s[1] == 'a' && (s[2] == 0 || s[2] == ' ')) {
    if (s[2] == ' ') {
      char *fin;
      float h = strtod(s + 3, &fin);
      float v = strtod(fin, NULL);
      if (h < ROSA_ANCHO_MIN || h > ROSA_ANCHO_MAX || v < ROSA_ANCHO_MIN || v > ROSA_ANCHO_MAX) {
        Serial.println(F("L usa ra h v con los dos entre 0.5 y 2, por ejemplo ra 1 1.15"));
        return;
      }
      float hAnt = rosaAnchoH, vAnt = rosaAnchoV;
      rosaAnchoH = h;
      rosaAnchoV = v;
      if (!rosaCabe()) {
        rosaAnchoH = hAnt;
        rosaAnchoV = vAnt;
        Serial.println(F("L con ese ancho la rosa se sale del alcance: no se cambio"));
        return;
      }
      guardarAncho();
    }
    imprimirEscala();
    return;
  }

  // centro de la rosa: "rv" va al centro, "rc" lo guarda donde está el plumón, "rc x y" a mano, "rc0" de fábrica
  if (!strcmp(s, "rv")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga")); return; }
    float t1, t2;
    if (!ik(rosaX, rosaY, t1, t2)) { Serial.println(F("L el centro guardado esta fuera de alcance")); return; }
    digitalWrite(EN, LOW);
    energizados = true;
    delay(50);
    long obj[3] = { lround(t1 * PASOS_UNIDAD[0]), lround(t2 * PASOS_UNIDAD[1]), lround(phiPlumon * PASOS_UNIDAD[2]) };
    Serial.println(F("   al centro de la rosa (plumon arriba)..."));
    bool ok = irZ(0);
    if (ok) ok = irArticular(obj);
    imprimirCentro();
    imprimirPosicion();
    tQuieto = millis();
    return;
  }
  if (!strcmp(s, "rc0")) { rosaX = ROSA_X_DEF; rosaY = ROSA_Y_DEF; guardarCentro(); imprimirCentro(); imprimirCfg(); return; }
  if (s[0] == 'r' && s[1] == 'c' && (s[2] == 0 || s[2] == ' ')) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga")); return; }
    float x, y;
    if (s[2] == ' ') {
      char *fin;
      x = strtod(s + 3, &fin);
      y = strtod(fin, NULL);
    } else {
      if (eje[2].pos) { Serial.println(F("L pon J3 en 0 antes de guardar el centro")); return; }
      posicionPlumon(x, y);
    }
    float t1, t2;
    if (!ik(x, y, t1, t2)) { Serial.println(F("L ese punto esta fuera de alcance")); return; }
    rosaX = x; rosaY = y;
    guardarCentro();
    imprimirCentro();
    imprimirCfg();
    return;
  }

  // altura de pintar: "zp" guarda la posición actual de Z, "z" la muestra, "z0" la borra
  if (!strcmp(s, "zp")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga")); return; }
    if (!eje[3].pos) { Serial.println(F("L baja primero con g4 hasta tocar la mesa")); return; }
    zPintar = eje[3].pos;
    guardarZPintar();
    imprimirZPintar();
    imprimirCfg();
    return;
  }
  if (!strcmp(s, "z0")) { zPintar = ZPINTAR_DEF; guardarZPintar(); imprimirZPintar(); return; }
  if (!strcmp(s, "cfg")) { imprimirCfg(); return; }
  if (!strcmp(s, "z")) { imprimirZPintar(); return; }

  // ---- barrido exploratorio y pick & place (ver la cabecera)
  if (!strcmp(s, "w")) { imprimirWps(); return; }
  if (!strcmp(s, "w0")) { nWp = 0; Serial.println(F("NWP0")); Serial.println(F("L waypoints borrados")); return; }
  if (!strcmp(s, "pcfg")) { imprimirPCfg(); return; }
  if (!strcmp(s, "bc")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga")); return; }
    if (!eje[3].pos) { Serial.println(F("L baja primero con g4 (el sensor debe pasar ~5 mm sobre el objeto)")); return; }
    zExplora = eje[3].pos;
    guardarPick();
    imprimirPCfg();
    return;
  }
  if (!strcmp(s, "ic")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga")); return; }
    if (!eje[3].pos) { Serial.println(F("L baja primero con g4 hasta que el iman toque el objeto")); return; }
    zIman = eje[3].pos;
    guardarPick();
    imprimirPCfg();
    return;
  }
  if (!strcmp(s, "b0")) { valoresPickFabrica(); guardarPick(); imprimirPCfg(); return; }
  if (s[0] == 'b' && s[1] == 'r' && s[2] == ' ') {
    float r = atof(s + 3);
    long a, b;
    if (!arcoJ1(r, barrAng, a, b)) { Serial.println(F("L con ese radio el arco no cabe en J1 (prueba 150 a 380, o baja ba)")); return; }
    barrRadio = r;
    guardarPick();
    imprimirPCfg();
    return;
  }
  if (s[0] == 'b' && s[1] == 'a' && s[2] == ' ') {
    float a = fabs(atof(s + 3));
    long p1, p2;
    if (a < 5 || a > 120) { Serial.println(F("L usa ba 5 a ba 120 (medio barrido, en grados de mesa)")); return; }
    if (!arcoJ1(barrRadio, a, p1, p2)) { Serial.println(F("L ese arco se sale del rango de J1 (+-150): bajalo o cambia br")); return; }
    barrAng = a;
    guardarPick();
    imprimirPCfg();
    return;
  }
  if (!strcmp(s, "pdc")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que se detenga")); return; }
    float x, y;
    posicionPlumon(x, y);   // misma formula para las tres herramientas: vale con J3 en la pose de la que usas
    float t1, t2;
    if (!ik(x, y, t1, t2)) { Serial.println(F("L ese punto esta fuera de alcance")); return; }
    destX = x; destY = y;
    guardarPick();
    imprimirPCfg();
    return;
  }
  if (s[0] == 'p' && s[1] == 'd' && (s[2] == 0 || s[2] == ' ')) {
    if (s[2] == ' ') {
      char *fin;
      float x = strtod(s + 3, &fin);
      float y = strtod(fin, NULL);
      float t1, t2;
      if (!ik(x, y, t1, t2)) { Serial.println(F("L ese destino esta fuera de alcance")); return; }
      destX = x; destY = y;
      guardarPick();
    }
    imprimirPCfg();
    return;
  }
  // calibracion del giro: "hc" la muestra, "hcp/hcs/hci grados" fija el J3 de cada herramienta (+-360),
  // "hc0" vuelve a 0 / +120 / -120. Es lo que compensa los grados que J3 pierde por friccion.
  if (!strcmp(s, "hc")) { imprimirHCfg(); return; }
  if (!strcmp(s, "hc0")) { valoresCabezalFabrica(); guardarCabezal(); imprimirHCfg(); return; }
  if (s[0] == 'h' && s[1] == 'c' && (s[2] == 'p' || s[2] == 's' || s[2] == 'i') && s[3] == ' ') {
    float v = atof(s + 4);
    if (fabs(v) > PHI_MAX) {
      Serial.print(F("L usa hc"));
      Serial.print(s[2]);
      Serial.print(F(" -"));
      Serial.print(PHI_MAX, 0);
      Serial.print(F(" a "));
      Serial.println(PHI_MAX, 0);
      return;
    }
    if (s[2] == 'p') phiPlumon = v;
    else if (s[2] == 's') phiSensor = v;
    else phiIman = v;
    guardarCabezal();
    imprimirHCfg();
    return;
  }

  // herramienta al frente: h muestra cual esta, hp / hi / hs giran J3 a su angulo calibrado
  if (s[0] == 'h' && (s[1] == 0 || ((s[1] == 'p' || s[1] == 'i' || s[1] == 's') && s[2] == 0))) {
    if (!s[1]) { imprimirCabezal(); return; }
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    digitalWrite(EN, LOW);
    energizados = true;
    delay(50);
    if (s[1] == 'p') girarCabezal(phiPlumon, F("plumon"));
    else if (s[1] == 'i') girarCabezal(phiIman, F("electroiman"));
    else girarCabezal(phiSensor, F("sensor"));
    tQuieto = millis();
    reportar = true;
    return;
  }
  if (!strcmp(s, "bi")) {
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    barrido(BARR_V_DEF, false);                  // el cabezal se queda en el sensor: enseguida pasa al iman
    for (int i = 1; i <= nWp; i++)
      if (!recoger(i, i == nWp)) break;          // el plumon vuelve al frente al terminar el ultimo
    if (!nWp) girarCabezal(phiPlumon, F("plumon"));
    return;
  }
  if (s[0] == 'b' && (s[1] == 0 || s[1] == ' ')) {
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    float v = atof(s + 1);
    barrido(constrain(v > 0 ? v : BARR_V_DEF, 1.0, (double)BARR_V_MAX), true);
    return;
  }
  if (s[0] == 'i' && (s[1] == 0 || s[1] == ' ')) {
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    recoger(s[1] ? atoi(s + 2) : 1, true);
    return;
  }

  if (s[0] == 'r' && (s[1] == 0 || s[1] == ' ')) {
    if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }
    float v = atof(s + 1);
    rosa(constrain(v > 0 ? v : V_ROSA_DEF, 2, V_ROSA_MAX));
    return;
  }

  // prueba de ida y vuelta: dígitos 1-4 o "t"
  if (!strcmp(s, "t")) s = (char *)"123";
  byte mascara = 0;
  for (char *k = s; *k; k++)
    if (*k >= '1' && *k <= '4') mascara |= 1 << (*k - '1');
  if (!mascara) return;
  if (algoSeMueve()) { Serial.println(F("L espera a que el jog se detenga")); return; }

  Serial.print(F("Motores:"));
  for (int i = 0; i < 4; i++)
    if (mascara & (1 << i)) {
      Serial.print(' ');
      Serial.print(NOMBRE[i]);
    }
  Serial.println();
  prueba(mascara);
  tQuieto = millis();
}

// Lectura sin bloquear: el jog necesita que loop() gire sin parar.
char buf[24];
uint8_t nBuf = 0;
void leerSerie() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '!') { pararYa(); nBuf = 0; continue; }  // no espera el Enter
    if (c == '\n' || c == '\r') {
      if (nBuf) { buf[nBuf] = 0; ejecutar(buf); nBuf = 0; }
    } else if (nBuf < sizeof(buf) - 1) buf[nBuf++] = c;
  }
}

void setup() {
  rele(false);               // relé apagado ANTES de hacer el pin salida: no pulsa al arrancar
  pinMode(PIN_RELE, OUTPUT);
  pinMode(PIN_SENSOR, INPUT_PULLUP);
  sensorCrudo = sensorEstable = digitalRead(PIN_SENSOR);
  tSensorCambio = millis();
  pinMode(EN, OUTPUT);
  digitalWrite(EN, HIGH);  // arranca con los motores apagados
  for (int i = 0; i < 4; i++) {
    pinMode(STEP[i], OUTPUT);
    pinMode(DIR[i], OUTPUT);
  }
  Serial.begin(115200);
  // El panel reconoce este firmware por la primera línea y el jog por la segunda: no cambiarlas.
  Serial.println(F("1 X | 2 Y | 3 Z | 4 A | juntos: 12, 123, 1234... | t = 123"));
  Serial.println(F("JOG +N/-N [pasos/s] cada <400 ms | xN frena N | s frena todo | ! paro | c cero | p posicion | l suelta"));
  Serial.println(F("L cabezal: e [s] enciende el iman | et N sube su tope | a apaga | m estado | sensor D22, rele D24"));
  Serial.println(F("L calibrar: g N grados gira el joint N y se queda | k N valor cambia sus pasos por grado | k muestra"));
  Serial.println(F("L imantacion: b [grados/s] barre el arco con el sensor | w waypoints | i n recoge el n | bi barre y recoge"));
  Serial.println(F("L            bc altura de barrido | ic altura de agarre | br mm radio | ba grados | pd x y destino | pcfg"));
  Serial.println(F("L cabezal al frente: hp plumon | hi electroiman | hs sensor | h cual esta | hc calibrar el giro"));
  Serial.println(F("L sentidos: d los muestra | d N invierte el del motor N | d N 0|1 explicito (se guarda)"));
  Serial.println(F("L par: v N pasos/s | ac N pasos/s2 | v0 arranque | v los muestra | v00 fabrica | pr N prueba"));
  cargarEjes();
  cargarVel();
  imprimirPasosUnidad();
  imprimirSentidos();
  imprimirVelocidades();
  cargarZPintar();
  imprimirZPintar();
  cargarCentro();
  imprimirCentro();
  cargarEscala();
  cargarAncho();
  imprimirEscala();
  imprimirCfg();
  cargarPick();
  imprimirPCfg();
  cargarCabezal();
  imprimirHCfg();
  estadoCabezal();
}

void loop() {
  leerSerie();
  atenderCabezal();
  unsigned long ahora = micros();
  bool moviendo = false;
  for (int i = 0; i < 4; i++) {
    atenderEje(i, ahora);
    if (eje[i].sentido) moviendo = true;
  }
  if (reportar || (moviendo && millis() - tReporte >= REPORTE_MS)) {
    reportar = false;
    tReporte = millis();
    imprimirPosicion();
  }
  if (energizados && !moviendo && millis() - tQuieto > SOLTAR_MS) {
    digitalWrite(EN, HIGH);
    energizados = false;
    Serial.println(F("L drivers libres (30 s sin moverse)"));
  }
}
