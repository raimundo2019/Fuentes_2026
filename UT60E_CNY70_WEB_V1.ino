/*
  UNI-T UT60E - CNY70 - ESP8266 | WEB V1
  Hardware: colector CNY70 -> D5/GPIO14 y pull-up 10k a 3.3V;
  emisor -> GND; LED del CNY70 sin conectar. Sin MAX3232.
  WiFi AP: UT60E-LAB / ut60e2026 | http://192.168.4.1
  SoftwareSerial incluido en el core ESP8266. No requiere servidor externo.
  El ensayo se registra en el navegador y se descarga como CSV.
  Mantener la pagina abierta. Buffer circular: 1200 muestras (~6 min 40 s).
*/
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>

constexpr uint8_t RX_PIN = 14; // D5
constexpr char WIFI_NAME[] = "UT60E-LAB";
constexpr char WIFI_PASS[] = "ut60e2026";
constexpr uint16_t CAPACITY = 1200;
constexpr uint16_t BATCH = 60;

SoftwareSerial multimetro;
ESP8266WebServer server(80);

struct Sample {
  uint32_t ms;
  float celsius;
};
Sample history[CAPACITY]; // 9600 bytes, secuencia implicita por posicion
uint32_t seq = 0, bootToken = 0;
uint32_t bytesTotal = 0, bytesInterval = 0, bps = 0;
uint32_t badFrames = 0, resync = 0, stray = 0, overflows = 0;
uint32_t lastReport = 0;
uint8_t frame[14];
uint8_t pos = 0;
const uint8_t segments[10] = {
  0x7D, 0x05, 0x5B, 0x1F, 0x27, 0x3E, 0x7E, 0x15, 0x7F, 0x3F
};

const char PAGE[] PROGMEM = R"UT60EHTML(
<!doctype html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#143a52">
<title>UT60E | Laboratorio de temperatura</title>
<style>
:root{color-scheme:light;--bg:#eef3f7;--card:#fff;--ink:#183247;--muted:#5e7181;--line:#dce5eb;--blue:#176eaa;--dark:#143a52;--green:#17744b;--amber:#a36015;--red:#ad3838;--shadow:0 3px 12px #1734490a}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;font-variant-numeric:tabular-nums}header{background:var(--dark);color:white;padding:20px max(20px,env(safe-area-inset-left));}header .inner{max-width:1050px;margin:auto;display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{font-size:clamp(21px,3vw,29px);margin:0;letter-spacing:-.5px}header p{margin:4px 0 0;color:#c4d9e6;font-size:13px}.connection{display:flex;align-items:center;gap:8px;font-size:13px;padding:7px 12px;border:1px solid #ffffff3b;border-radius:30px;white-space:nowrap}.dot{width:9px;height:9px;background:#ffc56b;border-radius:50%;display:inline-block}.dot.ok{background:#70e1ab}.dot.bad{background:#ff8b8b}main{max-width:1090px;margin:auto;padding:18px 20px 30px}.card{background:var(--card);border:1px solid var(--line);border-radius:15px;box-shadow:var(--shadow)}.top{display:grid;grid-template-columns:1fr 1.3fr;gap:14px;margin-bottom:14px}.reading{padding:20px 24px;min-height:157px}.eyebrow{font-size:12px;letter-spacing:.06em;font-weight:700;text-transform:uppercase;color:var(--muted)}.value{font-size:clamp(46px,8vw,66px);font-weight:720;line-height:1.2;letter-spacing:-2px;color:var(--dark);margin:6px 0}.unit{font-size:.43em;font-weight:600;letter-spacing:0}.small{font-size:13px;color:var(--muted)}.controls{padding:19px 22px;display:flex;flex-direction:column;justify-content:center;gap:13px}.control-heading{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}.state{font-size:13px;font-weight:700;color:var(--muted)}.state.running{color:var(--green)}.buttons{display:grid;grid-template-columns:1fr 1fr 1.2fr;gap:9px}button{border:1px solid #bdcedb;border-radius:10px;padding:13px 10px;background:white;color:var(--ink);font:inherit;font-weight:650;cursor:pointer;min-height:48px;touch-action:manipulation}button.primary{background:var(--blue);border-color:var(--blue);color:white}button.stop{color:var(--red);border-color:#e0b8b8}button:disabled{opacity:.43;cursor:default}button:not(:disabled):active{transform:translateY(1px)}.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-bottom:14px}.stat{padding:13px 16px;min-width:0}.stat .label{font-size:12px;color:var(--muted);font-weight:600}.stat .number{font-size:clamp(19px,3.5vw,26px);font-weight:700;margin-top:4px;white-space:nowrap}.plot{padding:16px 18px 10px}.plot-head{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap;margin-bottom:8px}h2{font-size:18px;letter-spacing:-.2px;margin:0}.plot-head p{margin:3px 0 0;font-size:13px;color:var(--muted)}select{background:white;border:1px solid #c9d5dd;border-radius:8px;padding:8px 10px;font:inherit;font-size:13px;color:var(--ink)}#chart{display:block;width:100%;height:clamp(270px,43vh,430px);touch-action:pan-y}.diagnostic{margin-top:14px;padding:14px 17px;display:flex;align-items:center;justify-content:space-between;gap:8px 22px;flex-wrap:wrap;font-size:13px;color:var(--muted)}.diagnostic strong{color:var(--ink)}#notice{margin-top:12px;font-size:13px;color:var(--muted);min-height:20px}#notice.warn{color:var(--amber);font-weight:600}footer{font-size:12px;color:var(--muted);text-align:center;margin-top:16px}.visually-hidden{position:absolute;clip:rect(0,0,0,0);width:1px;height:1px;overflow:hidden}
@media(max-width:640px){header{padding:15px 14px}main{padding:12px 10px 24px}.top{grid-template-columns:1fr;gap:10px;margin-bottom:10px}.reading{padding:15px 18px;min-height:126px}.controls{padding:14px 15px}.stats{grid-template-columns:repeat(2,1fr);gap:8px;margin-bottom:10px}.stat{padding:10px 13px}.plot{padding:13px 8px 8px}.plot-head{padding:0 6px}button{font-size:14px}#chart{height:310px}.diagnostic{margin-top:10px}}
</style>
</head>
<body>
<header><div class="inner"><div><h1>Laboratorio de temperatura</h1><p>UNI-T UT60E &nbsp;·&nbsp; CNY70 &nbsp;·&nbsp; ESP8266</p></div><div class="connection"><span id="dot" class="dot"></span><span id="connection">Conectando...</span></div></div></header>
<main>
<section class="top">
 <div class="card reading"><div class="eyebrow">Temperatura actual</div><div class="value"><span id="temp">--</span> <span class="unit">°C</span></div><div id="fresh" class="small">Esperando un telegrama válido</div></div>
 <div class="card controls"><div class="control-heading"><h2>Control del ensayo</h2><span class="state" id="state">Listo</span></div><div class="buttons"><button class="primary" id="start" disabled>▶ Iniciar</button><button class="stop" id="stop" disabled>■ Detener</button><button id="csv" disabled>↓ Guardar CSV</button></div><div class="small">La medición actual se actualiza incluso con el ensayo detenido.</div></div>
</section>
<section class="stats" aria-label="Estadísticas del ensayo">
 <div class="card stat"><div class="label">Tiempo de ensayo</div><div class="number" id="elapsed">00:00:00</div></div>
 <div class="card stat"><div class="label">Muestras guardadas</div><div class="number" id="count">0</div></div>
 <div class="card stat"><div class="label">Temperatura mínima</div><div class="number" id="min">--</div></div>
 <div class="card stat"><div class="label">Temperatura máxima</div><div class="number" id="max">--</div></div>
</section>
<section class="card plot"><div class="plot-head"><div><h2>Temperatura en función del tiempo</h2><p>Datos reales del instrumento, sin interpolar muestras perdidas.</p></div><label><span class="visually-hidden">Intervalo de gráfica</span><select id="range"><option value="all">Todo el ensayo</option><option value="60">Últimos 60 s</option><option value="300">Últimos 5 min</option></select></label></div><canvas id="chart" aria-label="Gráfica de temperatura en grados Celsius frente al tiempo" role="img"></canvas></section>
<section class="card diagnostic"><span>Recepción óptica: <strong id="bps">--</strong></span><span>Tramas válidas desde arranque: <strong id="good">--</strong></span><span>Incidencias RX desde arranque: <strong id="errors">--</strong></span><span>Muestras no recuperadas: <strong id="lost">0</strong></span></section>
<div id="notice" aria-live="polite">Conectá la tablet a la red UT60E-LAB. Mantené la página abierta durante el ensayo.</div>
<footer>2400 baudios · 8N1 · GPIO14 · Receptor óptico directo</footer>
</main>
<script>
(function(){
'use strict';
const $ = id => document.getElementById(id);
const canvas = $('chart'), ctx = canvas.getContext('2d');
let points=[], phase='idle', connected=false, snapshot=null, origin=0, cursor=0, sessionBoot=null;
let elapsed=0, min=Infinity, max=-Infinity, lost=0, note='', noteWarn=false, startedAt=null;
let pendingStart=false, pendingStop=false, stopTarget=null, stopTime=0;
const format = (v) => Number(v).toFixed(2).replace('.',',');
const delta = (a,b) => (a-b) >>> 0; // millis() del ESP, tolera un desbordamiento de 32 bits
const hms = (s) => {s=Math.max(0,Math.floor(s));return [Math.floor(s/3600),Math.floor(s/60)%60,s%60].map(n=>String(n).padStart(2,'0')).join(':');};
function message(s,warn=false){note=s;noteWarn=warn;}
function fresh(d){return d && d.last && delta(d.now,d.last[1])<2000;}
function active(){return phase==='running'||phase==='stopping';}
function update(){
  const d=snapshot, valid=connected&&fresh(d);
  $('dot').className='dot '+(connected?(valid?'ok':''):'bad');
  $('connection').textContent=connected?(valid?'Instrumento conectado':'WiFi conectado · sin señal'):'Sin conexión · reintentando';
  $('temp').textContent=valid?format(d.last[2]):'--';
  $('fresh').textContent=valid?'Lectura óptica en vivo':(d&&d.last?'Última lectura no vigente: '+format(d.last[2])+' °C':'Esperando un telegrama válido');
  $('state').textContent=pendingStart?'Iniciando...':pendingStop?'Deteniendo...':({idle:'Listo',running:'● Registrando',stopping:'Recuperando muestras...',finished:'Ensayo detenido'}[phase]);
  $('state').className='state '+(active()?'running':'');
  $('start').disabled=!valid||active()||pendingStart||pendingStop;
  $('stop').disabled=(!active()&&!pendingStart);
  $('csv').disabled=points.length===0;
  $('elapsed').textContent=hms(elapsed);
  $('count').textContent=points.length.toLocaleString('es-AR');
  $('min').textContent=points.length?format(min)+' °C':'--';
  $('max').textContent=points.length?format(max)+' °C':'--';
  $('bps').textContent=d?d.bps+' bytes/s':'--';
  $('good').textContent=d?d.seq:'--';
  $('errors').textContent=d?d.errors:'--';
  $('lost').textContent=lost;
  let status=note;
  if(!connected&&active()) status='WiFi interrumpido. Se intentarán recuperar las muestras del búfer del ESP8266.';
  else if(active()&&!valid) status='No llegan telegramas válidos. Revisá la alineación del CNY70 y el multímetro.';
  else if(lost>0) status='Atención: '+lost+' muestras aceptadas por el ESP no se recuperaron. La curva muestra un hueco.';
  $('notice').textContent=status||'Mantené la página abierta durante el ensayo. Guardá el CSV antes de cerrarla.';
  $('notice').className=(noteWarn||(!connected&&active())||(active()&&!valid)||lost>0)?'warn':'';
  draw();
}
function startSession(d){
  points=[];min=Infinity;max=-Infinity;lost=0;elapsed=0;origin=d.now;cursor=d.seq;sessionBoot=d.boot;
  startedAt=new Date();phase='running';pendingStart=false;pendingStop=false;stopTarget=null;stopTime=0;
  message('Ensayo iniciado. Cada telegrama válido se guarda con su tiempo de adquisición.');
}
function finishSession(msg,warn=false){phase='finished';pendingStart=false;pendingStop=false;stopTarget=null;message(msg,warn);}
function consume(d){
  if(d.boot!==sessionBoot){finishSession('El ESP8266 se reinició. Guardá las muestras recuperadas y comenzá otro ensayo.',true);return;}
  const limit=phase==='stopping'?stopTarget:d.seq;
  if(d.oldest>cursor+1&&cursor<limit){const n=Math.min(d.oldest-1,limit)-cursor;if(n>0){lost+=n;cursor+=n;}}
  for(const s of d.samples){
    const [seq,t,v]=s;
    if(seq<=cursor)continue;if(seq>limit)break;
    if(seq>cursor+1)lost+=seq-cursor-1;
    cursor=seq;
    if(!Number.isFinite(v))continue;
    const seconds=delta(t,origin)/1000;
    points.push([seconds,v,seq]);min=Math.min(min,v);max=Math.max(max,v);
  }
  elapsed=delta(phase==='stopping'?stopTime:d.now,origin)/1000;
  if(phase==='stopping'&&cursor>=stopTarget)finishSession('Ensayo finalizado. Guardá el archivo CSV en la tablet.');
}
async function getData(after){
  const controller=new AbortController();const timer=setTimeout(()=>controller.abort(),3500);
  try{const res=await fetch('/api/data'+(after===null?'':'?after='+after),{cache:'no-store',signal:controller.signal});if(!res.ok)throw new Error('HTTP '+res.status);return await res.json();}finally{clearTimeout(timer);}
}
async function poll(){
  let fast=false;
  try{
    // El inicio y el fin se referencian al reloj del ESP, no al de la tablet.
    const starting=pendingStart, stopping=pendingStop;
    const d=await getData((starting||stopping||!active())?null:cursor);
    connected=true;snapshot=d;
    if(starting&&pendingStart){if(fresh(d))startSession(d);else{pendingStart=false;message('No hay una lectura óptica vigente. Revisá el sensor antes de iniciar.',true);}}
    else if(stopping&&pendingStop){pendingStop=false;if(d.boot!==sessionBoot)finishSession('El ESP8266 se reinició. Guardá las muestras recuperadas.',true);else{phase='stopping';stopTarget=d.seq;stopTime=d.now;elapsed=delta(stopTime,origin)/1000;if(cursor>=stopTarget)finishSession('Ensayo finalizado. Guardá el archivo CSV.');else fast=true;}}
    else if(active()&&!starting&&!stopping){consume(d);fast=!!d.more&&active();}
  }catch(e){connected=false;if(pendingStart){pendingStart=false;message('No se pudo iniciar: sin conexión con el ESP8266.',true);}if(pendingStop){finishSession('Ensayo detenido sin conexión. El CSV contiene únicamente las muestras recuperadas.',true);}}
  update();setTimeout(poll,fast?30:400);
}
$('start').addEventListener('click',()=>{
  if(!connected||!fresh(snapshot)||active()||pendingStart)return;
  if(points.length&&!window.confirm('Iniciar un nuevo ensayo borrará los datos de la gráfica actual. ¿Continuar?'))return;
  pendingStart=true;message('Solicitando inicio al ESP8266...');update();
});
$('stop').addEventListener('click',()=>{
  if(pendingStart){pendingStart=false;message('Inicio cancelado.');update();return;}
  if(!active())return;
  if(!connected||phase==='stopping'||pendingStop){finishSession('Ensayo detenido. Se conservaron las muestras recuperadas hasta este momento.',!connected||phase==='stopping'||pendingStop);}
  else {pendingStop=true;message('Recuperando las últimas muestras...');}
  update();
});
$('csv').addEventListener('click',()=>{
  if(!points.length)return;
  // CSV compatible con configuración regional argentina: ; y coma decimal.
  const lines=['muestra;tiempo_s;temperatura_C;telegrama'];
  for(let i=0;i<points.length;i++){const [t,v,seq]=points[i];lines.push((i+1)+';'+t.toFixed(3).replace('.',',')+';'+v.toFixed(3).replace('.',',')+';'+seq);}
  const csv='\uFEFF'+lines.join('\r\n')+'\r\n';
  const url=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));
  const stamp=(startedAt||new Date()).toISOString().slice(0,19).replace(/[:T]/g,'-');
  const a=document.createElement('a');a.href=url;a.download='UT60E_temperatura_'+stamp+'.csv';document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),2000);
  message(active()?'CSV solicitado con las muestras hasta ahora. El ensayo continúa.':'CSV solicitado. Revisá Descargas o Archivos en la tablet.');update();
});
window.addEventListener('beforeunload',e=>{if(active()||points.length){e.preventDefault();e.returnValue='';}});
$('range').addEventListener('change',draw);window.addEventListener('resize',draw);
function draw(){
  if(!ctx)return;const w=Math.max(220,canvas.clientWidth),h=Math.max(220,canvas.clientHeight),dpr=Math.min(window.devicePixelRatio||1,2);
  if(canvas.width!==Math.round(w*dpr)||canvas.height!==Math.round(h*dpr)){canvas.width=Math.round(w*dpr);canvas.height=Math.round(h*dpr);}ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);
  const L=49,R=w-17,T=17,B=h-43,pw=R-L,ph=B-T;
  const lastT=points.length?points[points.length-1][0]:0,range=$('range').value;
  const end=Math.max(10,elapsed,lastT),begin=range==='all'?0:Math.max(0,end-Number(range));
  const visible=points.filter(p=>p[0]>=begin&&p[0]<=end);let lo=20,hi=40;
  if(visible.length){let a=Infinity,b=-Infinity;for(const p of visible){a=Math.min(a,p[1]);b=Math.max(b,p[1]);}const pad=Math.max(1,(b-a)*.12);lo=Math.floor(a-pad);hi=Math.ceil(b+pad);if(hi-lo<4){const mid=(hi+lo)/2;lo=Math.floor(mid-2);hi=Math.ceil(mid+2);}}
  const X=t=>L+(t-begin)/(end-begin)*pw,Y=v=>B-(v-lo)/(hi-lo)*ph;
  ctx.font='12px system-ui, sans-serif';ctx.fillStyle='#647788';ctx.strokeStyle='#dce5eb';ctx.lineWidth=1;
  for(let i=0;i<=4;i++){const v=lo+(hi-lo)*i/4,y=Y(v);ctx.beginPath();ctx.moveTo(L,y);ctx.lineTo(R,y);ctx.stroke();ctx.textAlign='right';ctx.textBaseline='middle';ctx.fillText(Number.isInteger(v)?String(v):v.toFixed(1),L-8,y);}
  const ticks=w<450?4:6;
  for(let i=0;i<=ticks;i++){const t=begin+(end-begin)*i/ticks,x=X(t);ctx.beginPath();ctx.moveTo(x,T);ctx.lineTo(x,B);ctx.stroke();ctx.textAlign='center';ctx.textBaseline='top';ctx.fillText(end>=120?String(Math.round(t/6)/10):String(Math.round(t*10)/10),x,B+8);}
  ctx.fillStyle='#54697a';ctx.textAlign='center';ctx.textBaseline='bottom';ctx.fillText(end>=120?'Tiempo (min)':'Tiempo (s)',(L+R)/2,h-2);
  ctx.save();ctx.translate(12,(T+B)/2);ctx.rotate(-Math.PI/2);ctx.textAlign='center';ctx.textBaseline='top';ctx.fillText('Temperatura (°C)',0,0);ctx.restore();
  if(!visible.length){ctx.fillStyle='#728391';ctx.textAlign='center';ctx.textBaseline='middle';ctx.font='14px system-ui, sans-serif';ctx.fillText(active()?'Esperando muestras...':'Presioná Iniciar para graficar',(L+R)/2,(T+B)/2);return;}
  ctx.save();ctx.beginPath();ctx.rect(L,T,pw,ph);ctx.clip();ctx.strokeStyle='#176eaa';ctx.lineWidth=2.2;ctx.lineJoin='round';ctx.lineCap='round';ctx.beginPath();
  let prev=null;for(const p of visible){const x=X(p[0]),y=Y(p[1]);if(!prev||p[2]!==prev[2]+1||p[0]-prev[0]>1.2)ctx.moveTo(x,y);else ctx.lineTo(x,y);prev=p;}ctx.stroke();
  if(visible.length<=180){ctx.fillStyle='#176eaa';for(const p of visible){ctx.beginPath();ctx.arc(X(p[0]),Y(p[1]),2,0,Math.PI*2);ctx.fill();}}
  const p=visible[visible.length-1];ctx.fillStyle='#176eaa';ctx.beginPath();ctx.arc(X(p[0]),Y(p[1]),4,0,Math.PI*2);ctx.fill();ctx.restore();
}
update();poll();
})();
</script>
</body>
</html>
)UT60EHTML";

// Decodificador conservado del ensayo optico exitoso.
bool decodeTemperature(const uint8_t *f, float &value) {
  if (!(f[0] & 0x01) || !(f[13] & 0x01)) return false;
  value = 0;
  for (uint8_t i = 0; i < 4; i++) {
    const uint8_t p = 1 + 2 * i;
    const uint8_t code = ((f[p] & 0x07) << 4) | (f[p + 1] & 0x0F);
    int digit = -1;
    for (uint8_t j = 0; j < 10; j++) {
      if (segments[j] == code) { digit = j; break; }
    }
    if (digit < 0) return false;
    value = value * 10 + digit;
  }
  if (f[3] & 0x08) value /= 1000.0f;
  else if (f[5] & 0x08) value /= 100.0f;
  else if (f[7] & 0x08) value /= 10.0f;
  if (f[1] & 0x08) value = -value;
  return true;
}

void storeSample(float celsius) {
  history[seq % CAPACITY] = {millis(), celsius};
  seq++;
  Serial.printf("Muestra %lu | Temperatura: %.2f C\n", (unsigned long)seq, celsius);
}

void readOptical() {
  // Preservar la polaridad NORMAL comprobada. Contar resincronizaciones,
  // ademas de las tramas completas rechazadas (no existe CRC).
  if (multimetro.overflow()) { overflows++; pos = 0; }
  while (multimetro.available()) {
    const int v = multimetro.read();
    if (v < 0) break;
    bytesTotal++; bytesInterval++;
    const uint8_t b = (uint8_t)v;
    const uint8_t id = b >> 4;
    if (id == 1) {
      if (pos != 0) resync++;
      pos = 0;
    }
    if (id != pos + 1) {
      if (pos != 0) resync++;
      else stray++;
      pos = 0;
      continue;
    }
    frame[pos++] = b;
    if (pos == 14) {
      float temperature;
      if (decodeTemperature(frame, temperature)) storeSample(temperature);
      else badFrames++;
      pos = 0;
    }
  }
}

void appendSample(String &out, uint32_t n) {
  const Sample &s = history[(n - 1) % CAPACITY];
  out += '[';
  out += n;
  out += ',';
  out += s.ms;
  out += ',';
  out += String(s.celsius, 3);
  out += ']';
}

void apiData() {
  readOptical();
  const uint32_t newest = seq;
  const uint32_t oldest = newest == 0 ? 0 : (newest > CAPACITY ? newest - CAPACITY + 1 : 1);
  // Sin parametro after: solo devolver estado actual (inicio / fin).
  uint32_t after = newest;
  if (server.hasArg("after")) {
    const String arg = server.arg("after");
    char *end = nullptr;
    unsigned long requested = strtoul(arg.c_str(), &end, 10);
    if (arg.length() && end && *end == '\0' && requested <= newest) after = requested;
  }
  uint32_t first = after + 1;
  if (first < oldest) first = oldest;
  const uint32_t count = first <= newest ? min((uint32_t)BATCH, newest - first + 1) : 0;
  String body;
  body.reserve(350 + count * 35);
  body += F("{\"boot\":"); body += bootToken;
  body += F(",\"now\":"); body += millis();
  body += F(",\"seq\":"); body += newest;
  body += F(",\"oldest\":"); body += oldest;
  body += F(",\"bps\":"); body += bps;
  body += F(",\"bytes\":"); body += bytesTotal;
  body += F(",\"errors\":"); body += badFrames + resync + stray + overflows;
  body += F(",\"bad_frames\":"); body += badFrames;
  body += F(",\"resync\":"); body += resync;
  body += F(",\"stray_bytes\":"); body += stray;
  body += F(",\"overflows\":"); body += overflows;
  body += F(",\"last\":");
  if (newest) appendSample(body, newest); else body += F("null");
  body += F(",\"samples\":[");
  for (uint32_t i = 0; i < count; i++) {
    if (i) body += ',';
    appendSample(body, first + i);
  }
  body += F("],\"more\":");
  body += (count && first + count - 1 < newest) ? F("true") : F("false");
  body += '}';
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, "application/json", body);
}

void setup() {
  Serial.begin(115200);
  // Búfer ampliado para la recepcion mientras se atienden peticiones web.
  multimetro.begin(2400, SWSERIAL_8N1, RX_PIN, -1, false, 256, 2048);
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_NAME, WIFI_PASS)) {
    Serial.println(F("ERROR al iniciar WiFi AP"));
  }
  randomSeed(micros() ^ ESP.getCycleCount());
  bootToken = (uint32_t)random(1L, 2147483647L);
  server.on("/", HTTP_GET, []() {
    server.sendHeader(F("Cache-Control"), F("no-store"));
    server.send_P(200, PSTR("text/html; charset=utf-8"), PAGE);
  });
  server.on("/api/data", HTTP_GET, apiData);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound([]() { server.send(404, "text/plain", "No encontrado"); });
  server.begin();
  lastReport = millis();
  Serial.println(F("\n=================================="));
  Serial.println(F("UT60E - CNY70 - ESP8266 WEB V1"));
  Serial.println(F("RX D5/GPIO14 | 2400 8N1 | NORMAL"));
  Serial.print(F("WiFi: ")); Serial.println(WIFI_NAME);
  Serial.print(F("IP: http://")); Serial.println(WiFi.softAPIP());
  Serial.println(F("=================================="));
}

void loop() {
  readOptical();
  server.handleClient();
  readOptical();
  const uint32_t now = millis();
  const uint32_t dt = now - lastReport;
  if (dt >= 1000) {
    bps = (uint32_t)((bytesInterval * 1000.0f / dt) + 0.5f);
    bytesInterval = 0; lastReport = now;
    Serial.printf("RX: %lu bytes/s | OK: %lu | INCIDENCIAS: %lu\n",
      (unsigned long)bps, (unsigned long)seq,
      (unsigned long)(badFrames + resync + stray + overflows));
  }
  yield();
}
