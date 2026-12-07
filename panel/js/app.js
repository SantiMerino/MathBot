// Consola de operario de MathBot: une el robot (real por Web Serial o virtual), las vistas y los controles.
import { Robot, EnlaceSerial, EnlaceVirtual } from './robot.js';
import { MegaVirtual } from './virtual.js';
import { GEO, HERR, fk, comprobarRosa, zPlataforma } from './geometria.js';
import { Vista2D } from './vista2d.js';
import { COMANDOS } from './comandos.js';

const $ = s => document.querySelector(s);
const $$ = s => [...document.querySelectorAll(s)];

const robot = new Robot();
const mega = new MegaVirtual();
const app = {
  robot, mundo: null, rosaPrevia: null, colores: {}, tab: 'mover', vista: 'mesa', clic: 'rosa',
  rosa: { rosax: 185, rosay: 0, rosaa: 180, vel: 25 },
};
window.mathbot = app;                       // para depurar desde la consola
app.marcar = () => { app.sucio = true; };    // la mesa 2D se redibuja solo cuando algo cambió

// preferencias de esta pantalla (no del robot)
const pref = (k, def) => { try { return localStorage.getItem('mathbot.' + k) ?? def; } catch { return def; } };
const guardarPref = (k, v) => { try { localStorage.setItem('mathbot.' + k, v); } catch {} };

// ---------------------------------------------------------------- colores del lienzo (de las variables CSS)
function leerColores() {
  const cs = getComputedStyle(document.documentElement), v = n => cs.getPropertyValue(n).trim();
  Object.assign(app.colores, {
    rejilla: v('--rejilla'), eje: v('--eje'), alcance: v('--alcance'), obst: v('--obst'), obstBorde: v('--obst-borde'),
    bandeja: v('--bandeja'), bandejaBorde: v('--bandeja-borde'), punto: v('--punto'), puntoTxt: v('--punto-txt'), metal: v('--metal'),
    noMetal: v('--nometal'), rosaOk: v('--rosa-ok'), rosaMal: v('--rosa-mal'), tinta: v('--tinta'), brazo1: v('--brazo1'),
    brazo2: v('--brazo2'), placa: v('--placa-cab'), texto: v('--texto'),
  });
}
leerColores();

const v2d = new Vista2D($('#mesa'), app);
// alto del riel: el cajón de comandos se abre debajo, sin tapar el PARO
new ResizeObserver(([e]) => document.documentElement.style.setProperty('--riel', e.target.offsetHeight + 'px')).observe($('.riel'));
let v3d = null;

// ---------------------------------------------------------------- piezas de la consola
// Perilla selectora: las etiquetas rodean la perilla y el puntero gira al detente elegido.
function selector(el, alElegir, local = true) {
  const botones = [...el.querySelectorAll('[role="radio"]')], n = botones.length;
  const arco = el.closest('.clic-mesa') ? 170 : n === 2 ? 80 : n === 3 ? 110 : 140;
  const angulos = botones.map((_, i) => n === 1 ? 0 : -arco / 2 + (arco * i) / (n - 1));
  const perilla = el.querySelector('.perilla');
  const colocar = () => {
    const w = el.clientWidth, h = el.clientHeight, tam = perilla.offsetWidth;
    const cx = w / 2, cy = h - 2 - tam / 2, r = tam / 2 + (tam > 40 ? 20 : 15);
    const rx = Math.max(r * 1.25, (w / 2 - 26) / Math.sin(arco * Math.PI / 360));   // las etiquetas usan el ancho del selector
    botones.forEach((b, i) => {
      const a = angulos[i] * Math.PI / 180;
      b.style.left = cx + rx * Math.sin(a) + 'px';
      b.style.top = cy - r * Math.cos(a) + 'px';
    });
  };
  colocar();
  new ResizeObserver(colocar).observe(el);
  const api = {
    valor: null,
    poner(v) {
      api.valor = v;
      botones.forEach((b, i) => {
        const on = b.dataset.v === String(v);
        b.setAttribute('aria-checked', on);
        b.tabIndex = on ? 0 : -1;
        if (on) perilla.style.setProperty('--rot', angulos[i] + 'deg');
      });
    },
  };
  const elegir = b => { if (b.disabled) return; if (local) api.poner(b.dataset.v); alElegir(b.dataset.v); };
  el.addEventListener('click', e => { const b = e.target.closest('[role="radio"]'); if (b) elegir(b); });
  el.addEventListener('keydown', e => {
    const d = { ArrowRight: 1, ArrowUp: 1, ArrowLeft: -1, ArrowDown: -1 }[e.key];
    if (!d) return;
    e.preventDefault(); e.stopPropagation();
    const i = Math.max(0, botones.findIndex(b => b.dataset.v === String(api.valor)));
    const b = botones[(i + d + n) % n];
    elegir(b); b.focus();
  });
  return api;
}

// Palanca: aria-checked = posición de arriba.
const ponerPalanca = (el, on) => el.setAttribute('aria-checked', String(!!on));

// ---------------------------------------------------------------- terminal
// Las líneas se juntan y se vuelcan una vez por cuadro: un solo layout aunque lleguen decenas por segundo.
const colaLog = [];
let logPendiente = false;
function log(texto, tipo = 'rx') {
  colaLog.push([texto, tipo]);
  if (colaLog.length > 300) colaLog.splice(0, colaLog.length - 300);
  if (!logPendiente) { logPendiente = true; requestAnimationFrame(volcarLog); }
}
function volcarLog() {
  logPendiente = false;
  const box = $('#log'), frag = document.createDocumentFragment();
  for (const [texto, tipo] of colaLog.splice(0)) {
    const d = document.createElement('div');
    d.className = tipo;
    d.textContent = (tipo === 'tx' ? '› ' : '') + texto;
    frag.appendChild(d);
  }
  box.appendChild(frag);
  for (let n = box.children.length - 300; n > 0; n--) box.firstChild.remove();
  box.scrollTop = box.scrollHeight;
}
robot.addEventListener('log', e => log(e.detail.texto, e.detail.tipo));

// ---------------------------------------------------------------- tamaño del panel de control y de la terminal
// Arrastrar los divisores (o flechas con el divisor enfocado); doble clic vuelve al tamaño de fábrica.
// Se recuerda en esta pantalla. La terminal se pliega con OCULTAR o F2 y deja todo el alto a los controles.
const consolaEl = $('.consola');
const BAHIA = { min: 360 }, TELE = { min: 110 };
function ponerTam(varCss, px) {
  if (px == null) consolaEl.style.removeProperty(varCss); else consolaEl.style.setProperty(varCss, Math.round(px) + 'px');
}
function limitarBahia(px) {
  const r = consolaEl.getBoundingClientRect();
  return Math.max(BAHIA.min, Math.min(px, r.width - 24 - 320));   // la pantalla conserva al menos 320 px
}
function limitarTele(px) {
  const r = consolaEl.getBoundingClientRect();
  return Math.max(TELE.min, Math.min(px, r.height - 24 - 180));   // el panel de control conserva al menos 180 px
}
if (+pref('bahia', 0)) ponerTam('--bahia', +pref('bahia', 0));
if (+pref('tele', 0)) ponerTam('--tele', +pref('tele', 0));
function divisor(el, eje, aplicar, borrar) {
  el.addEventListener('pointerdown', e => {
    e.preventDefault();
    el.setPointerCapture(e.pointerId);
    el.classList.add('arrastrando');
    document.body.classList.add('arrastrando-' + eje);
  });
  el.addEventListener('pointermove', e => { if (el.hasPointerCapture(e.pointerId)) aplicar(e); });
  const soltar = e => {
    if (!el.classList.contains('arrastrando')) return;
    el.classList.remove('arrastrando');
    document.body.classList.remove('arrastrando-' + eje);
    try { el.releasePointerCapture(e.pointerId); } catch {}
  };
  el.addEventListener('pointerup', soltar);
  el.addEventListener('pointercancel', soltar);
  el.addEventListener('dblclick', borrar);
}
const anchoBahia = () => $('#bahia').getBoundingClientRect().width;
const altoTele = () => $('#teletipo').getBoundingClientRect().height;
function fijarBahia(px) { px = limitarBahia(px); ponerTam('--bahia', px); guardarPref('bahia', Math.round(px)); }
function fijarTele(px) { px = limitarTele(px); ponerTam('--tele', px); guardarPref('tele', Math.round(px)); }
divisor($('#divBahia'), 'v',
  e => fijarBahia(consolaEl.getBoundingClientRect().right - 12 - e.clientX - 6),
  () => { ponerTam('--bahia', null); guardarPref('bahia', 0); });
divisor($('#divTele'), 'h',
  e => fijarTele(consolaEl.getBoundingClientRect().bottom - 12 - e.clientY + 6),
  () => { ponerTam('--tele', null); guardarPref('tele', 0); });
$('#divBahia').addEventListener('keydown', e => {
  const d = { ArrowLeft: 20, ArrowRight: -20 }[e.key];
  if (d) { e.preventDefault(); e.stopPropagation(); fijarBahia(anchoBahia() + d); }
});
$('#divTele').addEventListener('keydown', e => {
  const d = { ArrowUp: 20, ArrowDown: -20 }[e.key];
  if (d) { e.preventDefault(); e.stopPropagation(); fijarTele(altoTele() + d); }
});
// si la ventana se achica, que lo guardado no deje la pantalla sin espacio
window.addEventListener('resize', () => {
  if (+pref('bahia', 0)) ponerTam('--bahia', limitarBahia(+pref('bahia', 0)));
  if (+pref('tele', 0) && !document.body.classList.contains('tele-plegada')) ponerTam('--tele', limitarTele(+pref('tele', 0)));
});

function plegarTele(on) {
  document.body.classList.toggle('tele-plegada', on);
  $('#plegarTele span').textContent = on ? 'MOSTRAR' : 'OCULTAR';
  $('#plegarTele').setAttribute('aria-expanded', String(!on));
  guardarPref('teleplegada', on ? '1' : '0');
  if (!on) $('#log').scrollTop = $('#log').scrollHeight;
}
plegarTele(pref('teleplegada', '0') === '1');
$('#plegarTele').addEventListener('click', () => plegarTele(!document.body.classList.contains('tele-plegada')));
document.addEventListener('keydown', e => {
  if (e.key === 'F2') { e.preventDefault(); plegarTele(!document.body.classList.contains('tele-plegada')); }
});
robot.addEventListener('aviso', e => log('AVISO: ' + e.detail, 'err'));

// ---------------------------------------------------------------- conexión
const swFuente = $('#swFuente');
ponerPalanca(swFuente, pref('fuente', 'virtual') === 'virtual');
function esVirtual() { return swFuente.getAttribute('aria-checked') === 'true'; }
const marcarFuente = () => document.body.classList.toggle('virtual', esVirtual());
marcarFuente();
swFuente.addEventListener('click', () => {
  ponerPalanca(swFuente, !esVirtual());
  guardarPref('fuente', esVirtual() ? 'virtual' : 'usb');
  marcarFuente();
});

$('#conectar').addEventListener('click', async () => {
  if (robot.conectado) { await robot.desconectar(); return; }
  try {
    let enlace;
    if (esVirtual()) enlace = new EnlaceVirtual(mega);
    else {
      if (!EnlaceSerial.disponible()) { log('Este navegador no tiene Web Serial: usa Chrome o Edge de escritorio, con la página servida desde localhost.', 'err'); return; }
      enlace = new EnlaceSerial();
      log('Al abrir el puerto el Mega se reinicia: pierde el home y Z baja un poco.', 'ev');
    }
    $('#conectar').disabled = true;
    await robot.conectar(enlace);
  } catch (e) {
    log('No se pudo conectar: ' + e.message, 'err');
    await robot.desconectar();
  } finally {
    $('#conectar').disabled = false;
  }
});

robot.addEventListener('conexion', e => {
  const on = e.detail;
  $('#conectar span').textContent = on ? 'DESCONECTAR' : 'CONECTAR';
  $('#conectar').classList.toggle('tecla-luz', !on);
  swFuente.disabled = on;
  document.body.classList.toggle('modo-nema', on && robot.modo === 'nema');
  if (on && robot.modo === 'nema') return refrescar();   // prueba_nema no tiene configuración que leer
  app.mundo = on && esVirtual() ? mega.mundo : null;
  app.marcar();
  if (on) { cargarRosaDeCfg(); llenarAjustes(); }
  refrescar();
});

// ---------------------------------------------------------------- órdenes
async function orden(cmd) {
  try { await robot.enviar(cmd); return true; } catch { return false; }
}
document.addEventListener('click', e => {
  const b = e.target.closest('[data-cmd]');
  if (!b || b.disabled) return;
  const cmd = b.dataset.cmd;
  if ((cmd === 'D' || cmd === 'R') && app.rosaPrevia && !app.rosaPrevia.ok && !confirm('La vista previa de la rosa pasa por zonas en rojo. ¿Enviar igual?')) return;
  orden(cmd);
});
// palancas que mandan una orden: la posición la decide el estado que reporta el Mega
$$('.palanca[data-on]').forEach(p => p.addEventListener('click', () => {
  if (!p.disabled) orden(p.getAttribute('aria-checked') === 'true' ? p.dataset.off : p.dataset.on);
}));
$('#paro').addEventListener('click', () => robot.paro());
$('#nema').addEventListener('click', e => { const b = e.target.closest('[data-nema]'); if (b) orden(b.dataset.nema); });
$('#manual').addEventListener('submit', e => {
  e.preventDefault();
  const t = $('#manualTxt').value.trim();
  if (!t) return;
  if (t === '!') robot.paro(); else orden(t);
  $('#manualTxt').value = '';
});

// ---------------------------------------------------------------- estado: anunciador, lecturas y controles
const COLOR_ESTADO = { R: 'verde', H: 'verde', N: 'ambar', M: 'cian', L: 'ambar', P: 'rojo', T: 'ambar' };
const lampara = (k, c) => { const l = $(`.lampara[data-l="${k}"]`); if (c) l.dataset.on = c; else delete l.dataset.on; };
const selHerr = selector($('#selHerr'), v => orden('T ' + v), false);

// Lectura de posición: los nodos se crean una vez y luego solo cambia su texto.
const lec = (() => {
  const nom = ['J1', 'J2', 'J3', 'Z'], u = ['°', '°', '°', 'mm'];
  $('#lectura').innerHTML = nom.map((n, i) => `<div class="eje"><small>${n}</small><div class="dig"><span></span><i>${u[i]}</i></div></div>`).join('') +
    '<div class="punta">PUNTA <span></span> · <b></b> · <b></b> · <b></b> mm sobre la mesa</div>';
  return { ejes: $$('#lectura .dig span'), herr: $('#lectura .punta span'), xyz: $$('#lectura .punta b') };
})();
let bloqueo = '';
let refrescoPendiente = false;
function pedirRefresco() {                   // varios eventos en el mismo cuadro → un solo refresco
  if (!refrescoPendiente) { refrescoPendiente = true; requestAnimationFrame(() => { refrescoPendiente = false; refrescar(); }); }
}

function refrescar(forzar = false) {
  const e = robot.estado, con = robot.conectado, L = e.letra;
  const ven = $('#estado');
  ven.textContent = con ? robot.textoEstado : 'DESCONECTADO';
  ven.dataset.c = con ? COLOR_ESTADO[L] ?? 'off' : 'off';
  lampara('home', con && (L === 'R' || L === 'H' || (L === 'M' && robot.conHome)) ? 'verde' : con && L !== 'P' ? 'ambar' : null);
  lampara('motores', con ? (L === 'L' || e.reposo ? 'ambar' : 'verde') : null);   // ámbar: sueltos o en reposo
  lampara('mov', con && (L === 'M' || robot.ocupado) ? 'cian' : null);
  lampara('metal', con && e.metal ? 'lila' : null);
  lampara('paro', con && L === 'P' ? 'rojo' : null);
  const bajo = con && e.v12 < 10.5;
  $('#v12').textContent = con ? e.v12.toFixed(1) : '--.-';
  $('#v12').parentElement.dataset.c = bajo ? 'ambar' : '';
  $$('.finales i').forEach((i, k) => i.classList.toggle('on', con && !!e.finales[k]));
  const led = $('#ledSensor');
  if (con && e.metal) led.dataset.on = 'lila'; else delete led.dataset.on;

  const quieto = con && !robot.ocupado;
  if (forzar || bloqueo !== `${con}${quieto}`) {   // recorrer todos los botones solo cuando cambia
    bloqueo = `${con}${quieto}`;
    $$('.accion').forEach(b => { b.disabled = !quieto; });
    $$('#irBtn, #ptActual, #ptNuevo, #rosaAplicar, #fijarPapel, #binAplicar, #cfgEnviar, #fijarHome').forEach(b => { b.disabled = !quieto; });
    $$('#selHerr [role="radio"]').forEach(b => { b.disabled = !quieto; });
    $$('[data-jog]').forEach(b => { b.disabled = !con; });   // un botón deshabilitado no recibe el "soltar"
    $('#paro').disabled = !con;
  }
  ponerPalanca($('#swMotores'), con && L !== 'L');
  ponerPalanca($('#swPluma'), con && e.pluma);
  ponerPalanca($('#swIman'), con && e.iman);
  selHerr.poner(con ? e.herr : null);
  if (!$('.tapa-caja').classList.contains('abierta')) $('#btnFabrica').disabled = true;

  // posición estimada (lo que el Mega contó)
  const cfg = robot.cfg, f = fk(e.q, cfg, e.pluma ? 0 : GEO.LEVANTE), t = f.puntas[e.herr] ?? f.puntas.p;
  e.q.forEach((v, i) => { lec.ejes[i].textContent = v.toFixed(i === 3 ? 1 : 2); });
  lec.herr.textContent = (HERR[e.herr]?.nombre ?? 'Plumón').toUpperCase();
  ['x', 'y', 'z'].forEach((k, i) => { lec.xyz[i].textContent = `${k} ${t[i].toFixed(1)}`; });
  const vals = modoJog === 'art' ? e.q : t;
  $$('#jog .dig').forEach((d, i) => { d.textContent = (+vals[i]).toFixed(modoJog === 'art' && i < 3 ? 2 : 1); });
  $('#zmesaV').textContent = (+cfg.zmesa).toFixed(2) + ' mm';
}
robot.addEventListener('estado', () => { pedirRefresco(); app.marcar(); });
robot.addEventListener('ocupado', e => {
  $('#ocupado').textContent = e.detail ? 'EJECUTANDO › ' + e.detail : '';
  pedirRefresco();
});

// ---------------------------------------------------------------- gemelo / solo mando, stickers
function aplicarModo() {
  const gem = document.body.classList.contains('gemelo');
  $$('.mod').forEach(m => { m.hidden = gem && m.dataset.g !== app.tab; });
  if (!gem && app.vista !== 'mesa') cambiarVista('mesa');
}
const swGemelo = $('#swGemelo'), swStickers = $('#swStickers');
document.body.classList.toggle('gemelo', pref('gemelo', '1') === '1');
document.body.classList.toggle('sin-stickers', pref('stickers', '1') === '0');
ponerPalanca(swGemelo, document.body.classList.contains('gemelo'));
ponerPalanca(swStickers, !document.body.classList.contains('sin-stickers'));
swGemelo.addEventListener('click', () => {
  const on = document.body.classList.toggle('gemelo');
  ponerPalanca(swGemelo, on); guardarPref('gemelo', on ? '1' : '0'); aplicarModo();
});
swStickers.addEventListener('click', () => {
  const on = !document.body.classList.toggle('sin-stickers');
  ponerPalanca(swStickers, on); guardarPref('stickers', on ? '1' : '0');
});

// ---------------------------------------------------------------- vistas de la pantalla
async function cambiarVista(v) {
  app.vista = v;
  $$('#vistas button').forEach(x => x.classList.toggle('on', x.dataset.v === v));
  $('#lienzo2d').hidden = v !== 'mesa';
  $('#lienzo3d').hidden = v === 'mesa';
  $('#ctlDespiece').hidden = v !== 'cabezal';
  $('#ficha').hidden = true;
  $('.clic-mesa').style.visibility = v === 'mesa' ? '' : 'hidden';
  if (v !== 'mesa') {
    if (!v3d) {
      $('#lienzo3d').innerHTML = '<div class="carga">CARGANDO MALLAS…</div>';
      try {
        const { Vista3D } = await import('./vista3d.js');
        $('#lienzo3d').innerHTML = '';
        v3d = new Vista3D($('#lienzo3d'), app);
      } catch (err) {
        $('#lienzo3d').innerHTML = `<div class="carga">No se pudo cargar three.js (¿sin internet?): ${err.message}</div>`;
        return;
      }
    }
    v3d.visible = true;
    v3d.ponerModo(v);
  } else if (v3d) v3d.visible = false;
  app.marcar();
}
$('#vistas').addEventListener('click', e => { const b = e.target.closest('button'); if (b) cambiarVista(b.dataset.v); });
$('#fDespiece').addEventListener('input', e => v3d?.ponerDespiece(+e.target.value));
app.piezaElegida = p => {
  const f = $('#ficha');
  f.hidden = false;
  f.innerHTML = `<h4>${p.nombre}</h4>` + (p.impresa
    ? `<div>${p.material} · ${p.perimetros} perímetros · ${p.relleno} % relleno</div><div>${p.gramos} g · ${p.horas} h</div>
       <div class="tenue">STL/${p.archivo}.stl</div><div class="tenue">${p.nota}</div>`
    : '<div class="tenue">Pieza comprada (modelo de referencia)</div>');
};

// Pose para dibujar: el Mega reporta su posición a 5 Hz; entre dos lecturas se interpola para que el brazo
// se mueva fluido a 60 fps. Va una lectura atrás (≤ 0.2 s), igual que cualquier pantalla de telemetría.
const pose = { prev: null, cur: null };
robot.addEventListener('estado', e => { pose.prev = pose.cur; pose.cur = { t: performance.now(), q: [...e.detail.q] }; });
function poseDibujo() {
  const { prev, cur } = pose;
  if (!cur) return robot.estado.q;
  if (!prev || robot.estado.letra !== 'M') return cur.q;
  const u = Math.min(1, (performance.now() - cur.t) / Math.max(cur.t - prev.t, 1));
  return prev.q.map((v, i) => v + (cur.q[i] - v) * u);
}

// Un solo bucle: dibuja cada cuadro solo mientras el robot se mueve; quieto, solo cuando algo cambió.
const vista3dEstado = { ...robot.estado };
let tDibujo = 0;
function bucle(t) {
  // en movimiento, a lo más ~60 cuadros/s aunque la pantalla sea de 120–144 Hz
  if ((robot.estado.letra === 'M' && t - tDibujo > 15) || app.sucio) {
    tDibujo = t;
    app.q = poseDibujo();
    if (app.vista === 'mesa') v2d.dibujar();
    else if (v3d) v3d.actualizar(Object.assign(vista3dEstado, robot.estado, { q: app.q }), robot.cfg, app.mundo);
    app.sucio = false;
  }
  requestAnimationFrame(bucle);
}
requestAnimationFrame(bucle);

// ---------------------------------------------------------------- secciones de la bahía
$('#tabs').addEventListener('click', e => {
  const b = e.target.closest('button');
  if (!b) return;
  app.tab = b.dataset.t;
  $$('#tabs button').forEach(x => x.classList.toggle('on', x === b));
  aplicarModo();
});

// clic en la mesa: qué hace lo elige la perilla del bisel
const PISTA = { ir: 'CLIC: LLEVAR LA HERRAMIENTA AHÍ (M)', punto: 'CLIC: AGREGAR UN PUNTO DE ESCANEO', rosa: 'CLIC: CENTRO DE LA ROSA' };
const selClic = selector($('#selClic'), v => { app.clic = v; guardarPref('clic', v); $('#pista').textContent = PISTA[v] ?? ''; });
app.clic = pref('clic', 'rosa'); selClic.poner(app.clic); $('#pista').textContent = PISTA[app.clic] ?? '';
app.clicMesa = ([x, y]) => {
  if (app.clic === 'ir' && robot.conectado && !robot.ocupado) orden(`M ${x.toFixed(1)} ${y.toFixed(1)}`);
  else if (app.clic === 'punto') editarPunto(robot.puntos.length, { x, y, h: 0 });
  else if (app.clic === 'rosa') { app.rosa.rosax = Math.round(x); app.rosa.rosay = Math.round(y); rosaAInputs(); actualizarRosa(); }
};

// ---------------------------------------------------------------- jog (mantener presionado = repetir pasos)
let modoJog = 'art', pasoJog = 1;
const EJES = {
  art: [['J1', '1'], ['J2', '2'], ['J3', '3'], ['Z', '4']],
  xy: [['X', 'x'], ['Y', 'y'], ['Z', 'z']],
};
function armarJog() {
  $('#jog').innerHTML = EJES[modoJog].map(([n, e]) =>
    `<b>${n}</b><button class="tecla" data-jog="${e}" data-s="-1" aria-label="${n} menos">−</button><span class="dig"></span><button class="tecla" data-jog="${e}" data-s="1" aria-label="${n} más">+</button>`).join('');
  refrescar(true);
}
selector($('#selModoJog'), v => { modoJog = v; armarJog(); }).poner('art');
selector($('#selPaso'), v => { pasoJog = +v; }).poner('1');
armarJog();

let jogActivo = null;
async function jogLoop(eje, signo) {
  if (robot.modo === 'nema') {   // prueba_nema: solo articular, movimiento continuo mientras se mantiene
    if (modoJog === 'art') app.njInicio(eje, signo);
    else log('Con prueba_nema el jog es solo articular (J1, J2, J3, Z).', 'err');
    return;
  }
  const id = Symbol();
  jogActivo = id;
  while (jogActivo === id && robot.conectado) {
    const ok = await orden(`J ${eje} ${(signo * pasoJog).toFixed(2)}`);
    if (!ok) break;
  }
}
const pararJog = () => { jogActivo = null; if (robot.modo === 'nema') app.njFinTodos?.(); };
$('#jog').addEventListener('pointerdown', e => { const b = e.target.closest('[data-jog]'); if (b && !b.disabled) jogLoop(b.dataset.jog, +b.dataset.s); });
['pointerup', 'pointerleave', 'pointercancel'].forEach(t => $('#jog').addEventListener(t, pararJog));
window.addEventListener('pointerup', pararJog);
window.addEventListener('blur', pararJog);
const TECLAS = { ArrowLeft: ['1', 'x', -1], ArrowRight: ['1', 'x', 1], ArrowUp: ['2', 'y', 1], ArrowDown: ['2', 'y', -1], PageUp: ['4', 'z', 1], PageDown: ['4', 'z', -1] };
const jogVisible = () => !$('#jog').closest('.mod').hidden;
document.addEventListener('keydown', e => {
  const t = TECLAS[e.key];
  if (!t || !jogVisible() || e.target.closest('input, [role="radiogroup"], [role="separator"], dialog, .cajon') || e.repeat) return;
  e.preventDefault();
  jogLoop(modoJog === 'art' ? t[0] : t[1], t[2]);
});
document.addEventListener('keyup', e => { if (TECLAS[e.key]) pararJog(); });

// ---------------------------------------------------------------- jog de prueba_nema (control por joint)
// Mientras se mantiene un botón o tecla se repite "+N v" cada 150 ms; al soltar va "xN". Si el panel se
// cuelga o se corta el cable, el firmware frena solo a los 400 ms sin noticias.
const NJ = {
  ejes: [['J1', '1', '°'], ['J2', '2', '°'], ['J3', '3', '°'], ['Z', '4', 'mm']],
  vel: { lento: [5, 5, 10, 2], medio: [15, 15, 30, 6], rapido: [40, 40, 90, 15] },   // °/s y mm/s
  pasos: [44.4444, 35.5556, 10, 100],                                                // pasos por ° / mm
  activos: new Map(), timer: null, nivel: pref('njvel', 'medio'),
};
$('#njEjes').innerHTML = NJ.ejes.map(([n, e, u]) =>
  `<b>${n}</b><button class="tecla" data-nj="${e}" data-s="-1" aria-label="${n} menos">◀ −</button><span class="dig" data-u="${u}">0.00 ${u}</span><button class="tecla" data-nj="${e}" data-s="1" aria-label="${n} más">+ ▶</button>`).join('');
const njDigs = $$('#njEjes .dig');
function njPonerVel(v) {
  NJ.nivel = v; guardarPref('njvel', v);
  $$('#njVel [role="radio"]').forEach(b => b.setAttribute('aria-checked', String(b.dataset.v === v)));
}
njPonerVel(NJ.nivel);
$('#njVel').addEventListener('click', e => { const b = e.target.closest('[role="radio"]'); if (b) njPonerVel(b.dataset.v); });
const njOrden = (eje, s) => `${s > 0 ? '+' : '-'}${eje} ${Math.round(NJ.vel[NJ.nivel][eje - 1] * NJ.pasos[eje - 1])}`;
const njMarcar = () => $$('#njEjes [data-nj]').forEach(b => b.classList.toggle('activa', NJ.activos.get(b.dataset.nj) === +b.dataset.s));
function njInicio(eje, s) {
  if (robot.modo !== 'nema' || !robot.conectado) return;
  if (!robot.nemaJog) { log('Este prueba_nema no trae jog: vuelve a subir firmware/prueba_nema.', 'err'); return; }
  if (NJ.activos.get(eje) === s) return;
  NJ.activos.set(eje, s);
  robot.nemaCrudo(njOrden(eje, s));
  log(`J${eje === '4' ? '·Z' : eje} ${s > 0 ? '+' : '−'} (${NJ.nivel})`, 'tx');
  NJ.timer ??= setInterval(() => { for (const [e, sg] of NJ.activos) robot.nemaCrudo(njOrden(e, sg)); }, 150);
  njMarcar();
}
function njFin(eje) {
  if (!NJ.activos.delete(eje)) return;
  robot.nemaCrudo('x' + eje);
  if (!NJ.activos.size) { clearInterval(NJ.timer); NJ.timer = null; }
  njMarcar();
}
const njFinTodos = () => [...NJ.activos.keys()].forEach(njFin);
$('#njEjes').addEventListener('pointerdown', e => {
  const b = e.target.closest('[data-nj]');
  if (!b) return;
  b.setPointerCapture?.(e.pointerId);
  njInicio(b.dataset.nj, +b.dataset.s);
});
['pointerup', 'pointercancel', 'lostpointercapture'].forEach(t => $('#njEjes').addEventListener(t, e => {
  const b = e.target.closest?.('[data-nj]');
  if (b) njFin(b.dataset.nj); else njFinTodos();
}));
window.addEventListener('pointerup', njFinTodos);
window.addEventListener('blur', njFinTodos);
document.addEventListener('visibilitychange', () => { if (document.hidden) njFinTodos(); });
const NJ_TECLAS = { ArrowLeft: ['1', -1], ArrowRight: ['1', 1], ArrowUp: ['2', 1], ArrowDown: ['2', -1], q: ['3', -1], e: ['3', 1], Q: ['3', -1], E: ['3', 1], PageUp: ['4', 1], PageDown: ['4', -1] };
const njTecla = e => robot.modo === 'nema' && NJ_TECLAS[e.key] && !e.target.closest?.('input, textarea, [role="radiogroup"], [role="separator"], dialog, .cajon');
document.addEventListener('keydown', e => {
  if (!njTecla(e)) return;
  e.preventDefault(); e.stopImmediatePropagation();
  if (!e.repeat) njInicio(...NJ_TECLAS[e.key]);
}, true);
document.addEventListener('keyup', e => {
  if (!njTecla(e)) return;
  e.stopImmediatePropagation();
  njFin(NJ_TECLAS[e.key][0]);
}, true);
// el jog de la sección MOVER (modo articular) también maneja prueba_nema
app.njInicio = njInicio; app.njFinTodos = njFinTodos;
robot.addEventListener('estado', () => {
  if (robot.modo !== 'nema') return;
  (robot.nemaPos ?? [0, 0, 0, 0]).forEach((v, i) => { njDigs[i].textContent = `${v.toFixed(2)} ${njDigs[i].dataset.u}`; });
});
const njSinJog = () => {
  $('#nemaJog').classList.toggle('sin-jog', !robot.nemaJog);
  $('#njAviso').hidden = !!robot.nemaJog;
};
robot.addEventListener('nemajog', njSinJog);
robot.addEventListener('conexion', e => {
  if (!e.detail) { NJ.activos.clear(); clearInterval(NJ.timer); NJ.timer = null; njMarcar(); }
  else if (robot.modo === 'nema') njSinJog();
});

// ---------------------------------------------------------------- rosa calibrada de prueba_nema
// El Mega guarda en su EEPROM el centro de la rosa (rc) y la altura del plumón (zp); "cfg" los manda
// en una línea NCFG. Aquí se muestran y se arman las órdenes de la rutina de cada sesión.
const NR = { paso: pref('nrpaso', '1') };
const nrNum = (v, d = 1) => (Number.isFinite(v) ? v.toFixed(d) : '—');
function nrPonerPaso(v) {
  NR.paso = v; guardarPref('nrpaso', v);
  $$('#nrPaso [role="radio"]').forEach(b => b.setAttribute('aria-checked', String(b.dataset.v === v)));
}
nrPonerPaso(NR.paso);
$('#nrPaso').addEventListener('click', e => { const b = e.target.closest('[role="radio"]'); if (b) nrPonerPaso(b.dataset.v); });
function nrPintar() {
  const c = robot.nemaCfg;
  $('#nemaRosa').classList.toggle('sin-rosa', robot.modo === 'nema' && robot.conectado && !c);
  $('#nrAviso').hidden = !(robot.modo === 'nema' && robot.conectado && !c);
  $('#nrCentro').textContent = c ? `${nrNum(c.cx)}, ${nrNum(c.cy)} mm` : '—';
  $('#nrZ').textContent = c ? `${nrNum(c.zp, 2)} mm` : '—';
  $('#nrK').textContent = c ? `${nrNum(c.k[0], 2)} · ${nrNum(c.k[1], 2)}` : '—';
  if (c && robot.modo === 'nema') {   // la vista previa de la mesa usa el centro guardado en el Mega
    app.rosa.rosax = c.cx; app.rosa.rosay = c.cy;
    rosaAInputs(); actualizarRosa();
  }
}
robot.addEventListener('nemacfg', nrPintar);
robot.addEventListener('conexion', nrPintar);
nrPintar();
$('#nemaRosa').addEventListener('click', async e => {
  const f = e.target.closest('[data-nf]');
  if (f) { await orden(`g${f.dataset.nf} ${(+f.dataset.s * +NR.paso).toString()}`); return; }
  const b = e.target.closest('[data-nr]');
  if (!b) return;
  const c = robot.nemaCfg;
  switch (b.dataset.nr) {
    case 'rosa': {
      const v = Math.min(60, Math.max(2, +$('#nrVel').value || 25));
      await orden(`r ${v}`);
      return;
    }
    case 'pa': case 'co':   // el Mega las lee en medio del trazo; fuera de la rosa solo avisa
      await orden(b.dataset.nr);
      return;
    case 'rs': case 'ra': {   // tamaño o ancho de los pétalos: h horizontal, v verticales
      const [id, max] = b.dataset.nr === 'rs' ? ['Esc', 1.5] : ['Ancho', 2];
      const f = x => Math.min(max, Math.max(0.5, +x || 1)).toFixed(3).replace(/\.?0+$/, '');
      await orden(`${b.dataset.nr} ${f($(`#nr${id}H`).value)} ${f($(`#nr${id}V`).value)}`);
      return;
    }
    case 'rsver':
      await orden('rs');
      return;
    case 'rs1':
      if (!confirm('¿Volver el tamaño y el ancho de los pétalos a 1 · 1?')) return;
      if (await orden('rs0') && await orden('ra0')) for (const id of ['nrEscH', 'nrEscV', 'nrAnchoH', 'nrAnchoV']) $(`#${id}`).value = 1;
      return;
    case 'rc':
      if (confirm('¿El plumón está justo encima de la marca del centro de la hoja? Se guarda como nuevo centro.')) await orden('rc');
      return;
    case 'zp':
      if (confirm('¿El plumón está tocando el papel en el centro de la rosa? Esta altura (desde el cero) se guarda como altura de pintar.')) await orden('zp');
      return;
    case 'fabrica':
      if (confirm('¿Volver al centro y la altura de fábrica (calibración del 27/11)?') && await orden('rc0')) await orden('z0');
      return;
  }
});

// ---------------------------------------------------------------- imantación de prueba_nema
// Barrido exploratorio con el sensor (arco de J1 con J2 quieto) y recogida con el electroimán.
// El Mega manda su calibración en NPCFG y cada objeto hallado en NWP n x y.
const npNum = (v, d = 1) => (Number.isFinite(v) ? v.toFixed(d) : '—');
function npPintar() {
  const c = robot.nemaPick;
  const activo = robot.modo === 'nema' && robot.conectado;
  $('#nemaPick').classList.toggle('sin-pick', activo && !c);
  $('#npAviso').hidden = !(activo && !c);
  $('#npZb').textContent = c ? `${npNum(c.zexpl, 2)} mm` : '—';
  $('#npZi').textContent = c ? `${npNum(c.ziman, 2)} mm` : '—';
  $('#npArco').textContent = c ? `${npNum(c.radio)} mm · ±${npNum(c.ang)}°` : '—';
  $('#npDest').textContent = c ? `${npNum(c.dx)}, ${npNum(c.dy)} mm` : '—';
  const d = robot.nemaDir;
  $('#npDir3').textContent = d ? (d[2] ? 'sentido INVERTIDO' : 'sentido normal') : '—';
  const k3 = robot.nemaCfg?.k?.[2];          // los pasos por grado llegan en NCFG, no en NPCFG
  if (Number.isFinite(k3) && document.activeElement !== $('#npK3')) $('#npK3').value = k3;
  if (!c) return;
  $('#npRadio').value = c.radio;
  $('#npAng').value = c.ang;
  $('#npDx').value = c.dx;
  $('#npDy').value = c.dy;
}
// Ángulos de J3 por herramienta y topes de tiempo del imán, tal como los tiene el Mega (NHCFG).
const npGrad = v => (Number.isFinite(v) ? `${v > 0 ? '+' : ''}${v.toFixed(0)}°`.replace('-', '−') : '—');
function npPintarCab() {
  const c = robot.nemaCab;
  $('#npAp').textContent = npGrad(c ? c.plumon : 0);
  $('#npAs').textContent = npGrad(c ? c.sensor : 120);
  $('#npAi').textContent = npGrad(c ? c.iman : -120);
  $('#npTopeP').textContent = `${c ? c.pick : 25} s`;
  if (!c) return;
  const poner = (sel, v) => { if (document.activeElement !== $(sel)) $(sel).value = v; };
  poner('#npHcp', c.plumon);
  poner('#npHcs', c.sensor);
  poner('#npHci', c.iman);
  poner('#npEt', c.tope);
  poner('#npEp', c.pick);
  npHerrActual();
}
// Qué herramienta mira al frente, según el J3 que contó el Mega y los ángulos calibrados.
function npHerrActual() {
  const j3 = robot.nemaPos?.[2];
  if (!Number.isFinite(j3) || robot.modo !== 'nema') { $('#npHerr').textContent = '—'; return; }
  const c = robot.nemaCab;
  const herr = [[c ? c.plumon : 0, 'plumón'], [c ? c.iman : -120, 'electroimán'], [c ? c.sensor : 120, 'sensor']];
  const env = a => ((a + 180) % 360 + 360) % 360 - 180;
  const h = herr.find(([a]) => Math.abs(env(j3 - a)) < 15);
  $('#npHerr').textContent = h
    ? `J3 = ${j3.toFixed(1)}° · ${h[1]} al frente`
    : `J3 = ${j3.toFixed(1)}° · ninguna herramienta al frente`;
}
robot.addEventListener('estado', npHerrActual);
robot.addEventListener('nemacab', npPintarCab);
robot.addEventListener('nemadir', npPintar);
robot.addEventListener('nemacfg', npPintar);
function npPintarWp() {
  const w = robot.nemaWp ?? [];
  const filas = w.map((q, i) => q
    ? `<li><span class="np-n">${i + 1}</span> ${npNum(q.x)}, ${npNum(q.y)} mm
         <button class="tecla mini accion" data-np="recoger" data-n="${i + 1}"><span>RECOGER</span></button></li>`
    : '').join('');
  $('#npLista').innerHTML = filas || '<li class="np-vacio">Todavía sin barrer.</li>';
}
robot.addEventListener('nemapick', npPintar);
robot.addEventListener('nemawp', npPintarWp);
robot.addEventListener('conexion', () => { npPintar(); npPintarWp(); npPintarCab(); });
npPintar();
npPintarWp();
npPintarCab();

$('#nemaPick').addEventListener('click', async e => {
  const b = e.target.closest('[data-np]');
  if (!b) return;
  const lim = (sel, min, max, def) => {
    const v = +$(sel).value;
    return Number.isFinite(v) ? Math.min(max, Math.max(min, v)) : def;
  };
  switch (b.dataset.np) {
    case 'ic':
      if (confirm('¿El electroimán está tocando el objeto? Esta altura (desde el cero) se guarda como altura de agarre.')) await orden('ic');
      return;
    case 'bc':
      if (confirm('¿El sensor está unos 5 mm sobre el objeto? Esta altura se guarda como altura de barrido.')) await orden('bc');
      return;
    case 'arco':
      if (await orden(`br ${lim('#npRadio', 120, 400, 250)}`)) await orden(`ba ${lim('#npAng', 5, 120, 60)}`);
      return;
    case 'pd':
      await orden(`pd ${+$('#npDx').value || 0} ${+$('#npDy').value || 0}`);
      return;
    case 'pdc':
      if (confirm('¿La herramienta está justo donde quieres soltar el objeto? Se guarda como destino.')) await orden('pdc');
      return;
    case 'barrer':
      if (confirm('El brazo va a barrer todo el arco. ¿Está despejado salvo el objeto metálico?')) await orden(`b ${lim('#npVel', 1, 30, 8)}`);
      return;
    case 'recoger':
      await orden(`i ${b.dataset.n}`);
      return;
    case 'todo':
      if (confirm('Barrer el arco y después recoger todos los objetos que encuentre. ¿El arco está despejado?')) await orden('bi');
      return;
    case 'fabrica':
      if (confirm('¿Volver el arco, el destino y las alturas de la imantación a los valores de fábrica?')) await orden('b0');
      return;
    case 'd3':
      if (confirm('¿Invertir el sentido de giro de J3? Queda guardado en el Mega.')) await orden('d3');
      return;
    case 'k3': {
      const v = +$('#npK3').value;
      if (!(v >= 1 && v <= 1000)) { log('Los pasos por grado de J3 van de 1 a 1000.', 'err'); return; }
      await orden(`k3 ${v}`);
      return;
    }
    case 'hcp': case 'hcs': case 'hci': {
      const cmp = { hcp: ['#npHcp', 'plumón'], hcs: ['#npHcs', 'sensor'], hci: ['#npHci', 'electroimán'] }[b.dataset.np];
      const v = +$(cmp[0]).value;
      if (!(Math.abs(v) <= 360)) { log(`El ángulo del ${cmp[1]} va de −360° a 360°.`, 'err'); return; }
      await orden(`${b.dataset.np} ${v}`);
      return;
    }
    case 'et': {
      const v = +$('#npEt').value;
      if (!(v >= 1 && v <= 180)) { log('El tope de la orden "e" va de 1 a 180 s.', 'err'); return; }
      await orden(`et ${v}`);
      return;
    }
    case 'ep': {
      const v = +$('#npEp').value;
      if (!(v >= 1 && v <= 300)) { log('El tope del imán al recoger va de 1 a 300 s.', 'err'); return; }
      await orden(`ep ${v}`);
      return;
    }
  }
});

$('#irBtn').addEventListener('click', () => orden(`M ${$('#irX').value} ${$('#irY').value}`));

// ---------------------------------------------------------------- teclado global: paro y menú de comandos
document.addEventListener('keydown', e => {
  if (e.key === 'Escape') { e.preventDefault(); robot.paro(); return; }
  if (e.key === 'F1' || (e.key === 'k' && (e.ctrlKey || e.metaKey))) { e.preventDefault(); alternarComandos(); }
});

// ---------------------------------------------------------------- menú de comandos
function pintarComandos(filtro = '') {
  const q = filtro.trim().toLowerCase();
  $('#listaCmd').innerHTML = COMANDOS.map(g => {
    const items = g.lista.filter(c => !q || (c.c + ' ' + c.d + ' ' + (c.n ?? '')).toLowerCase().includes(q));
    if (!items.length) return '';
    return `<h3>${g.grupo.toUpperCase()}</h3>` + items.map(c =>
      `<button class="cmd${c.peligro ? ' peligro' : ''}" data-plantilla="${c.plantilla}"><code>${c.c}</code><span>${c.d}</span>${c.n ? `<small>${c.n}</small>` : ''}</button>`).join('');
  }).join('') || '<p class="nota">Nada coincide.</p>';
}
function alternarComandos(abrir) {
  const c = $('#cajonComandos');
  c.hidden = abrir === undefined ? !c.hidden : !abrir;
  if (!c.hidden) { pintarComandos($('#filtroCmd').value); $('#filtroCmd').focus(); }
}
$('#abrirComandos').addEventListener('click', () => alternarComandos());
$('#abrirComandos2').addEventListener('click', () => alternarComandos(true));
$('#cerrarComandos').addEventListener('click', () => alternarComandos(false));
$('#filtroCmd').addEventListener('input', e => pintarComandos(e.target.value));
$('#listaCmd').addEventListener('click', e => {
  const b = e.target.closest('.cmd');
  if (!b) return;
  const inp = $('#manualTxt');
  inp.value = b.dataset.plantilla;
  inp.focus();
  inp.setSelectionRange(inp.value.length, inp.value.length);
});
$('#sugerencias').innerHTML = COMANDOS.flatMap(g => g.lista).map(c => `<option value="${c.plantilla.trim()}">${c.d}</option>`).join('');

// ---------------------------------------------------------------- tapa de FÁBRICA
$('#tapaFabrica').addEventListener('click', () => {
  const caja = $('.tapa-caja'), btn = $('#btnFabrica');
  caja.classList.add('abierta');
  $('#tapaFabrica').setAttribute('aria-expanded', 'true');
  btn.disabled = !robot.conectado || robot.ocupado; btn.tabIndex = 0; btn.focus();
  clearTimeout(caja.cierre);
  caja.cierre = setTimeout(cerrarTapa, 6000);
});
function cerrarTapa() {
  const caja = $('.tapa-caja');
  caja.classList.remove('abierta');
  $('#tapaFabrica').setAttribute('aria-expanded', 'false');
  $('#btnFabrica').disabled = true; $('#btnFabrica').tabIndex = -1;
}
$('#btnFabrica').addEventListener('click', () => setTimeout(cerrarTapa, 300));

// ---------------------------------------------------------------- home a mano (panel no modal: el PARO sigue accesible)
$('#abrirManual').addEventListener('click', () => {
  const manos = $('#manos');
  manos.innerHTML = '';
  const rangos = [[-150, 150], [-150, 150], [-180, 180], [103.5, 203]];
  ['J1', 'J2', 'J3', 'Z'].forEach((n, i) => {
    const l = document.createElement('label');
    l.innerHTML = `${n} <input type="range" min="${rangos[i][0]}" max="${rangos[i][1]}" step="0.5" value="${mega.real[i]}"> <b>${mega.real[i].toFixed(1)}</b>`;
    const inp = l.querySelector('input'), val = l.querySelector('b');
    inp.addEventListener('input', () => {
      if (!mega.aMano(i, +inp.value)) { inp.value = mega.real[i]; log('Primero suelta los motores (O 0)', 'err'); return; }
      val.textContent = (+inp.value).toFixed(1);
    });
    manos.appendChild(l);
  });
  $('#dlgManual').show();
});
$('#fijarHome').addEventListener('click', async () => {
  if (await orden('O 1') && await orden('S')) $('#dlgManual').close();
});

// ---------------------------------------------------------------- puntos
function tablaPuntos() {
  const filas = robot.puntos.map((p, i) => {
    const m = robot.metal[i];
    return `<tr><td>${i + 1}</td><td>${p.x.toFixed(1)}</td><td>${p.y.toFixed(1)}</td><td>${p.h.toFixed(1)}</td>
      <td>${m === true ? '<span class="es-metal">METAL</span>' : m === false ? 'no' : '—'}</td>
      <td><button class="tecla mini accion" data-cmd="G ${i + 1}"><span>IR</span></button> <button class="tecla mini" data-edit="${i}"><span>EDITAR</span></button> <button class="tecla mini accion" data-cmd="PTB ${i + 1}"><span>BORRAR</span></button></td></tr>`;
  }).join('');
  $('#tablaPuntos').innerHTML = `<tr><th>#</th><th>X</th><th>Y</th><th>ALTO</th><th>SENSOR</th><th></th></tr>${filas || '<tr><td colspan="6" class="vacio">Sin puntos: lleva el sensor sobre una pieza y pulsa GUARDAR PUNTA, o elige PUNTO en la perilla de la pantalla y haz clic en la mesa.</td></tr>'}`;
  refrescar(true);
  app.marcar();
}
robot.addEventListener('puntos', tablaPuntos);
tablaPuntos();
$('#tablaPuntos').addEventListener('click', e => { const b = e.target.closest('[data-edit]'); if (b) editarPunto(+b.dataset.edit, robot.puntos[+b.dataset.edit]); });

function editarPunto(i, p) {
  if (i >= 12) { log('Caben 12 puntos', 'err'); return; }
  $('#dlgPuntoTit').textContent = `PUNTO ${i + 1}`;
  $('#ptx').value = p.x.toFixed(1); $('#pty').value = p.y.toFixed(1); $('#pth').value = p.h.toFixed(1);
  const dlg = $('#dlgPunto');
  dlg.onclose = () => { if (dlg.returnValue === 'ok' && robot.conectado) orden(`PT ${i + 1} ${$('#ptx').value} ${$('#pty').value} ${$('#pth').value}`); };
  dlg.returnValue = '';
  dlg.show();
  $('#ptx').focus();
}
$('#ptNuevo').addEventListener('click', () => {
  const t = fk(robot.estado.q, robot.cfg).puntas[robot.estado.herr] ?? [250, 0];
  editarPunto(robot.puntos.length, { x: t[0], y: t[1], h: 0 });
});
$('#ptActual').addEventListener('click', async () => {
  const n = robot.puntos.length + 1;
  if (await orden(`PT ${n}`)) editarPunto(n - 1, robot.puntos[n - 1]);
});

// ---------------------------------------------------------------- rosa
function cargarRosaDeCfg() {
  for (const k of ['rosax', 'rosay', 'rosaa', 'vel']) app.rosa[k] = +robot.cfg[k];
  rosaAInputs();
  actualizarRosa();
}
function rosaAInputs() {
  $('#rx').value = app.rosa.rosax; $('#ry').value = app.rosa.rosay; $('#ra').value = app.rosa.rosaa; $('#vel').value = app.rosa.vel;
  $('#raV').textContent = app.rosa.rosaa + '°';
  $('#velV').textContent = app.rosa.vel + ' mm/s';
}
function actualizarRosa() {
  const cfg = { ...robot.cfg, ...app.rosa };
  const r = comprobarRosa(cfg);
  app.rosaPrevia = r;
  app.marcar();
  const t = r.largo / app.rosa.vel;
  const enviada = ['rosax', 'rosay', 'rosaa', 'vel'].every(k => Math.abs(app.rosa[k] - robot.cfg[k]) < 1e-6);
  const box = $('#estadoRosa');
  box.className = 'estadoRosa ' + (r.ok ? 'ok' : 'mal');
  box.innerHTML = (r.ok ? `ALCANZABLE · ${r.largo.toFixed(0)} mm · ${t.toFixed(0)} s de trazo` : `NO LLEGA · ${r.malos.length} de ${r.pts.length} tramos fuera de alcance o sobre un obstáculo`) +
    (enviada ? '' : ' · <b>SIN ENVIAR</b>');
}
for (const [s, k] of [['#rx', 'rosax'], ['#ry', 'rosay'], ['#ra', 'rosaa'], ['#vel', 'vel']])
  $(s).addEventListener('input', e => {
    app.rosa[k] = +e.target.value;
    $('#raV').textContent = app.rosa.rosaa + '°'; $('#velV').textContent = app.rosa.vel + ' mm/s';
    actualizarRosa();
  });
robot.addEventListener('cfg', () => { actualizarRosa(); llenarAjustes(); pintarSeco(); });
// En seco: la rosa (y la misión) mueven solo J1-J3; Z se queda quieta y el plumón no se toca.
function pintarSeco() {
  const on = !!+robot.cfg.seco, b = $('#btnSeco');
  b.setAttribute('aria-pressed', String(on));
  b.classList.toggle('tecla-luz', on);
  b.querySelector('span').textContent = on ? 'EN SECO: SÍ' : 'EN SECO: NO';
}
pintarSeco();
$('#btnSeco').addEventListener('click', async () => {
  if (await orden(`CFG seco ${+robot.cfg.seco ? 0 : 1}`)) orden('CFG');
});
$('#rosaAplicar').addEventListener('click', async () => {
  for (const k of ['rosax', 'rosay', 'rosaa']) if (!(await orden(`CFG ${k} ${app.rosa[k]}`))) return;
  await orden(`V ${app.rosa.vel}`);
  await orden('CFG');
});
$('#fijarPapel').addEventListener('click', async () => {
  const e = robot.estado;
  if (e.herr !== 'p' || !e.pluma) { log('Primero: herramienta plumón y plumón abajo, punta tocando la hoja', 'err'); return; }
  const zmesa = e.q[3] - zPlataforma(0, 'p', { ...robot.cfg, zmesa: 0 });
  if (await orden(`CFG zmesa ${zmesa.toFixed(2)}`)) orden('CFG');
});
rosaAInputs();
actualizarRosa();

// ---------------------------------------------------------------- misión
robot.addEventListener('evento', e => {
  const [tipo, ...r] = e.detail;
  const lamparaPaso = (li, c) => { const l = li.querySelector('.lampara'); if (c) l.dataset.on = c; else delete l.dataset.on; };
  if (tipo === 'FASE') {
    $('#resumenMision').textContent = '';
    let pasada = true;
    $$('#pasos li').forEach(li => {
      if (li.dataset.f === r[0]) { li.className = 'activa'; lamparaPaso(li, 'cian'); pasada = false; }
      else { li.className = pasada ? 'hecha' : ''; lamparaPaso(li, pasada ? 'verde' : null); }
    });
  }
  if (tipo === 'FIN') { $$('#pasos li').forEach(li => { li.className = 'hecha'; lamparaPaso(li, 'verde'); }); $('#resumenMision').textContent = `FIN · ${r[0]} s`; }
  if (tipo === 'PARO') $$('#pasos li').forEach(li => { if (li.className === 'activa') lamparaPaso(li, 'rojo'); li.className = ''; });
  if (tipo === 'DERIVA') log(`Comprobación de pasos: ${r[0]} difería ${r[1]} del final de carrera${Math.abs(+r[1]) > 1 ? ' (se perdieron pasos)' : ''}`, Math.abs(+r[1]) > 1 ? 'err' : 'ok');
});
$('#binAplicar').addEventListener('click', async () => {
  for (const [s, k] of [['#bx', 'binx'], ['#by', 'biny'], ['#bh', 'binh']]) if (!(await orden(`CFG ${k} ${$(s).value}`))) return;
  orden('CFG');
});
selector($('#selVel'), v => { mega.vel = +v; }).poner('1');
$('#reiniciarMesa').addEventListener('click', () => { mega.reiniciarMesa(); app.marcar(); });

// ---------------------------------------------------------------- ajustes
const ETIQUETAS = {
  home1: 'Final J1 (°)', home2: 'Final J2 (°)', home3: 'Final J3 (°)', home4: 'Final Z (mm)', zmesa: 'Altura papel (mm)',
  servoup: 'Servo arriba (°)', servodn: 'Servo abajo (°)', vel: 'Trazo (mm/s)', inv: 'Invertir ejes (bits)',
  finales: 'Hay finales (0/1)', cabezal: 'Cabezal puesto (0/1)', seco: 'En seco: solo J1-J3 (0/1)', hongo: 'Hongo de paro en D28 (0/1)', reposo: 'Reposo motores (s, 0 = nunca)',
};
function llenarAjustes() {
  $('#ajustes').innerHTML = Object.entries(ETIQUETAS).map(([k, n]) =>
    `<label><span>${n.toUpperCase()}</span><input type="number" step="any" data-k="${k}" value="${robot.cfg[k]}"></label>`).join('');
  $('#bx').value = robot.cfg.binx; $('#by').value = robot.cfg.biny; $('#bh').value = robot.cfg.binh;
  const i = robot.info;
  $('#infoFirmware').textContent = i ? `FIRMWARE ${i.version} · L1 ${i.L1} · L2 ${i.L2} · CAÍDA ${i.CAIDA} · DISCO ${i.DISCO} · J3 ${i.J3?.join(' … ')}° · Z MÍN ${i.ZMIN} mm` : 'Conecta para leer el firmware.';
  refrescar();
}
$('#cfgEnviar').addEventListener('click', async () => {
  for (const inp of $$('#ajustes input')) {
    const k = inp.dataset.k;
    if (+inp.value !== +robot.cfg[k] && !(await orden(`CFG ${k} ${inp.value}`))) return;
  }
  orden('CFG');
});

llenarAjustes();
aplicarModo();
refrescar();
