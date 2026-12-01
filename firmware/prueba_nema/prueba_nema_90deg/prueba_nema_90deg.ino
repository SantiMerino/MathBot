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

  Prueba de la rosa (solo J1 y J2; Z y J3 no se mueven), la misma rosa de firmware/mathbot_mega:
    r [v]   traza la rosa a v mm/s (por defecto 25, máximo 60): va al centro, recorre los 3 pétalos
            y regresa al cero. "!" la detiene en seco (los drivers siguen energizados).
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
// Geometría y rosa iguales a firmware/mathbot_mega (L1, L2, cabezal con el plumón a 55 mm de J3).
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

const float ROSA_A = 102.9, ROSA_K = 1.3552;
const float ROSA_T0 = 5 * M_PI / 6, ROSA_T1 = 11 * M_PI / 6;
const float ROSA_X_DEF = 234.3, ROSA_Y_DEF = -16.2, ROSA_ALFA = 180;   // centro de fábrica (mm, calibrado 27/11) y giro (grados)
float rosaX = ROSA_X_DEF, rosaY = ROSA_Y_DEF;                   // centro en uso (se guarda con rc)
const float SEG_MM = 1.0;                      // largo de cada tramo recto
const int ROSA_N = 1600;                       // muestras del parámetro t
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

void rosaPunto(float t, float &x, float &y) {
  static const float ca = cos(radians(ROSA_ALFA)), sa = sin(radians(ROSA_ALFA));
  float r = cos(3 * t);
  float xl = -ROSA_A * r * cos(t);
  float yl = -ROSA_A * ROSA_K * r * sin(t);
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
    if ((k & 15) == 0 && abortar()) return false;
  }
  return true;
}

// Recorre la rosa a tramos de ≈SEG_MM; si 'trazar' es falso solo comprueba que cada punto se alcanza.
bool recorrerRosa(bool trazar, float v, float &largo) {
  float xa, ya, t1, t2;
  rosaPunto(ROSA_T0, xa, ya);
  largo = 0;
  for (int i = 1; i <= ROSA_N; i++) {
    float px, py;
    rosaPunto(ROSA_T0 + (ROSA_T1 - ROSA_T0) * i / ROSA_N, px, py);
    float d = hypot(px - xa, py - ya);
    if (d < SEG_MM && i < ROSA_N) continue;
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
  rosaPunto(ROSA_T0, x, y);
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
