/*
 * =====================================================================
 *  Smart_Room_Monitor.ino
 *  Smart Room Environment and Safety Monitor
 * ---------------------------------------------------------------------
 *  Target   : ESP32 DevKit V1 (ESP-WROOM-32), Arduino ESP32 core 2.x/3.x
 *  Libraries: WiFi.h, WebServer.h (bundled with the ESP32 core)
 *             DHT sensor library + Adafruit Unified Sensor (Adafruit)
 *
 *  Wiring (fixed):
 *    DHT22   DATA -> GPIO4   (VCC 3.3V, GND)
 *    MQ-135  AO   -> 10k -> GPIO34 junction -> 10k -> GND (VCC 5V/VIN)
 *    HC-SR501 OUT -> GPIO27  (VCC 5V/VIN)
 *    LED     GPIO25 -> 220R -> LED anode, cathode -> GND
 *
 *  IMPORTANT: Educational prototype only. NOT a certified fire, gas or
 *  life-safety detector. MQ-135 values are RELATIVE (vs. a demo baseline)
 *  and are NOT calibrated CO2 / AQI / ppm measurements.
 * =====================================================================
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <stdarg.h>
#include <math.h>

// ============================ CONFIGURATION ==========================

// ---- Wi-Fi (Station mode) ----
static const char WIFI_SSID[]     = "Mostafa Omar";
static const char WIFI_PASSWORD[] = "250500298";
static const uint32_t WIFI_RETRY_MS = 10000;   // reconnect attempt interval

// ---- GPIO assignments (do not change) ----
static const uint8_t PIN_DHT  = 4;
static const uint8_t PIN_MQ   = 34;   // ADC1_CH6, input only
static const uint8_t PIN_PIR  = 27;
static const uint8_t PIN_LED  = 25;

// ---- Alarm thresholds (configurable) ----
static const float    TEMP_ALARM_C        = 30.0f;   // >= triggers alarm
static const float    HUM_ALARM_PCT       = 70.0f;   // >= triggers alarm
static const float    GAS_ALARM_PCT       = 25.0f;   // relative rise over baseline
static const uint32_t MOTION_LED_HOLD_MS  = 10000;   // LED hold after motion event
static const uint32_t MOTION_COOLDOWN_MS  = 5000;    // min gap between counted events

// ---- Warning margins (pre-alarm "yellow" state) ----
static const float TEMP_WARN_MARGIN_C   = 2.0f;
static const float HUM_WARN_MARGIN_PCT  = 5.0f;
static const float GAS_WARN_FRACTION    = 0.60f;     // warn at 60% of gas threshold

// ---- Hysteresis (prevents LED flicker around thresholds) ----
static const float TEMP_HYST_C   = 0.5f;
static const float HUM_HYST_PCT  = 2.0f;
static const float GAS_HYST_PCT  = 2.0f;

// ---- Timing ----
static const uint32_t DHT_INTERVAL_MS   = 2000;
static const uint32_t DHT_STALE_MS      = 5000;      // data older than this = stale
static const uint8_t  DHT_FAIL_LIMIT    = 3;         // consecutive failures -> error
static const uint32_t GAS_SAMPLE_MS     = 100;
static const uint32_t GAS_CAL_MS        = 60000;     // baseline window
static const uint32_t GAS_SETTLE_MS     = 3000;      // ignore first seconds in baseline
static const uint32_t PIR_WARMUP_MS     = 30000;
static const uint32_t SERIAL_REPORT_MS  = 5000;
static const uint32_t ALARM_EVAL_MS     = 100;

// ---- Gas ADC handling ----
static const uint8_t  GAS_OVERSAMPLE      = 8;       // reads averaged per sample
static const float    GAS_EMA_ALPHA       = 0.20f;   // exponential filter factor
static const float    GAS_ADC_MIN_VALID   = 5.0f;    // below -> disconnected/shorted
static const float    GAS_ADC_MAX_VALID   = 4090.0f; // above -> saturated
static const float    GAS_MIN_BASELINE    = 20.0f;   // baseline must exceed this
static const uint8_t  GAS_BAD_LIMIT       = 5;       // consecutive bad samples -> error
static const uint16_t GAS_MIN_CAL_SAMPLES = 100;

// ============================ ALARM BITS / STATES ====================
static const uint8_t ALM_TEMP   = 0x01;
static const uint8_t ALM_HUM    = 0x02;
static const uint8_t ALM_GAS    = 0x04;
static const uint8_t ALM_MOTION = 0x08;

enum SysState : uint8_t { ST_NORMAL = 0, ST_WARNING, ST_CALIBRATION, ST_ERROR, ST_ALARM };
static const char* const STATE_NAMES[] = { "NORMAL", "WARNING", "CALIBRATING", "SENSOR_ERROR", "ALARM" };

// ============================ GLOBALS ================================
DHT dht(PIN_DHT, DHT22);
WebServer server(80);

static uint32_t bootMs = 0;
static uint64_t uptimeMs = 0;          // overflow-safe 64-bit uptime
static uint32_t lastTickMs = 0;

// timers
static uint32_t tDht = 0, tGas = 0, tAlarm = 0, tSerial = 0, tWifi = 0;

// Wi-Fi
static bool wifiWasConnected = false;
static bool serverStarted = false;

// DHT22 state
static float    temperatureC = NAN, humidityPct = NAN;
static bool     dhtHave = false;
static uint32_t dhtLastValidMs = 0;
static uint8_t  dhtFails = 0;

// MQ-135 state
static float    gasRaw = 0, gasFiltered = 0, gasBaseline = 0, gasRelPct = 0;
static bool     gasFilterInit = false;
static bool     gasCalibrating = true;
static bool     gasBaselineValid = false;
static bool     gasError = false;
static uint8_t  gasBadCount = 0;
static uint32_t gasCalStartMs = 0;
static double   gasCalSum = 0;
static uint32_t gasCalCount = 0;
static bool     gasAlarm = false, gasWarn = false;

// PIR state
static bool     pirStabilizing = true;
static bool     pirPrev = false, pirActive = false;
static bool     motionEver = false;
static uint32_t motionCount = 0;
static uint32_t lastMotionEventMs = 0;
static uint64_t lastMotionUptimeMs = 0;
static bool     motionHoldActive = false;
static uint32_t motionHoldStartMs = 0;

// Alarm state
static bool tempAlarm = false, humAlarm = false, tempWarn = false, humWarn = false;
static uint8_t alarmMask = 0;
static SysState sysState = ST_CALIBRATION;
static bool ledOn = false;

// JSON buffer (static: no heap fragmentation)
static char jsonBuf[1536];

// ============================ DASHBOARD (PROGMEM) ====================
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Room Monitor</title>
<style>
:root{--bg:#0a0f1f;--p1:#131b33;--p2:#19234200;--panel:#141d37;--line:#24304f;--text:#e8edf8;--mute:#8a97b5;
--ok:#22c55e;--warn:#facc15;--bad:#ef4444;--err:#fb923c;--accent:#38bdf8;--sc:var(--ok)}
body[data-state=WARNING],body[data-state=CALIBRATING]{--sc:var(--warn)}
body[data-state=ALARM]{--sc:var(--bad)}
body[data-state=SENSOR_ERROR]{--sc:var(--err)}
*{box-sizing:border-box;margin:0}
html{-webkit-text-size-adjust:100%}
body{background:radial-gradient(1200px 600px at 10% -10%,#16254a 0%,transparent 60%),var(--bg);color:var(--text);
font-family:system-ui,-apple-system,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;min-height:100vh;padding:20px 16px 40px;line-height:1.4}
.wrap{max-width:1180px;margin:0 auto}
header{display:flex;flex-wrap:wrap;gap:12px;justify-content:space-between;align-items:center;margin-bottom:18px}
h1{font-size:1.45rem;letter-spacing:.2px}
.sub{color:var(--mute);font-size:.9rem;margin-top:4px;max-width:720px}
.pills{display:flex;gap:8px;flex-wrap:wrap}
.pill{display:inline-flex;align-items:center;gap:8px;padding:7px 14px;border-radius:99px;background:#0f1730;border:1px solid var(--line);font-size:.82rem;font-weight:600;transition:all .3s}
.dot{width:9px;height:9px;border-radius:50%;background:var(--mute);display:inline-block}
.on .dot{background:var(--ok);animation:pulse 2s infinite}
.off .dot{background:var(--bad)}
@keyframes pulse{0%{box-shadow:0 0 0 0 rgba(34,197,94,.6)}70%{box-shadow:0 0 0 8px rgba(34,197,94,0)}100%{box-shadow:0 0 0 0 rgba(34,197,94,0)}}
#stale{display:none;background:rgba(239,68,68,.12);border:1px solid var(--bad);color:#fecaca;padding:10px 14px;border-radius:12px;margin-bottom:14px;font-size:.9rem}
.banner{border-radius:18px;padding:20px 22px;margin-bottom:16px;border:1px solid var(--sc);background:linear-gradient(135deg,color-mix(in srgb,var(--sc) 16%,#101830),#101830);transition:all .4s;
display:flex;flex-wrap:wrap;gap:16px;justify-content:space-between;align-items:center}
.bn{font-size:1.9rem;font-weight:800;color:var(--sc);letter-spacing:.5px}
.bm{color:var(--mute);font-size:.92rem;margin-top:2px}
.chips{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
.chip{padding:6px 12px;border-radius:99px;font-size:.8rem;font-weight:600;background:rgba(239,68,68,.15);border:1px solid var(--bad);color:#fecaca;animation:pop .35s}
.chip.none{background:rgba(34,197,94,.1);border-color:var(--ok);color:#bbf7d0}
@keyframes pop{from{transform:scale(.85);opacity:0}to{transform:scale(1);opacity:1}}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(255px,1fr));gap:16px;margin-bottom:16px}
.charts{grid-template-columns:repeat(auto-fit,minmax(320px,1fr))}
.card{background:linear-gradient(180deg,#151f3b,#111a31);border:1px solid var(--line);border-radius:18px;padding:18px;transition:border-color .3s,box-shadow .3s,transform .3s}
.card:hover{transform:translateY(-2px)}
.card[data-s=ok]{border-color:rgba(34,197,94,.45)}
.card[data-s=warn]{border-color:rgba(250,204,21,.6)}
.card[data-s=bad]{border-color:var(--bad);box-shadow:0 0 24px rgba(239,68,68,.25)}
.card[data-s=err]{border-color:var(--err)}
.ct{display:flex;justify-content:space-between;align-items:center;color:var(--mute);font-size:.78rem;text-transform:uppercase;letter-spacing:1px;font-weight:700;margin-bottom:10px}
.tag{font-size:.7rem;padding:3px 9px;border-radius:99px;border:1px solid var(--line);color:var(--text);letter-spacing:.5px}
.tag.ok{color:var(--ok);border-color:var(--ok)}.tag.warn{color:var(--warn);border-color:var(--warn)}
.tag.bad{color:var(--bad);border-color:var(--bad)}.tag.err{color:var(--err);border-color:var(--err)}
.big{font-size:2.5rem;font-weight:800;letter-spacing:-.5px}
.big small{font-size:1rem;color:var(--mute);font-weight:600;margin-left:4px}
.row{display:flex;justify-content:space-between;gap:10px;padding:6px 0;border-top:1px solid rgba(36,48,79,.6);font-size:.88rem}
.row:first-of-type{border-top:0}
.row span:first-child{color:var(--mute)}
.row b{font-weight:600;text-align:right;word-break:break-all}
.bar{height:8px;background:#0b1226;border-radius:99px;overflow:hidden;margin:8px 0 4px}
.bar i{display:block;height:100%;width:0;background:var(--warn);border-radius:99px;transition:width .6s}
.bar i.done{background:var(--ok)}
.lbl{font-size:.75rem;color:var(--mute)}
.led{width:54px;height:54px;border-radius:50%;background:#0b1226;border:2px solid var(--line);transition:all .3s}
.led.on{background:var(--ok);border-color:#86efac;box-shadow:0 0 28px 6px rgba(34,197,94,.55)}
.ledwrap{display:flex;align-items:center;gap:16px;margin-bottom:8px}
.b{padding:3px 10px;border-radius:99px;font-size:.74rem;font-weight:700}
.b.ok{background:rgba(34,197,94,.15);color:var(--ok)}.b.warn{background:rgba(250,204,21,.15);color:var(--warn)}
.b.err{background:rgba(251,146,60,.17);color:var(--err)}
canvas{width:100%;height:190px;display:block}
footer{color:var(--mute);font-size:.78rem;text-align:center;margin-top:22px;max-width:820px;margin-left:auto;margin-right:auto}
@media(max-width:520px){h1{font-size:1.2rem}.big{font-size:2.1rem}.bn{font-size:1.5rem}}
</style></head><body data-state="CALIBRATING"><div class="wrap">
<header>
<div><h1>Smart Room Environment and Safety Monitor</h1>
<div class="sub">ESP32-based IoT prototype: temperature, humidity, relative gas level and motion monitoring with a local real-time dashboard.</div></div>
<div class="pills"><span class="pill off" id="pOnline"><i class="dot"></i><span id="tOnline">CONNECTING</span></span>
<span class="pill" id="pRssi">Wi-Fi: --</span></div>
</header>
<div id="stale">Connection to the ESP32 lost. Showing last known data. Retrying automatically&hellip;</div>
<section class="banner"><div><div class="bn" id="stateName">CALIBRATING</div><div class="bm" id="stateMsg">Waiting for first data&hellip;</div>
<div class="chips" id="alarms"></div></div>
<div class="ledwrap"><div class="led" id="led"></div><div><div class="lbl">ALARM LED</div><b id="ledTxt">OFF</b></div></div></section>

<div class="grid">
<div class="card" id="cT" data-s="ok"><div class="ct">Temperature<span class="tag" id="tgT">--</span></div>
<div class="big" id="vT">--<small>&deg;C</small></div>
<div class="row"><span>Alarm threshold</span><b id="thT">--</b></div>
<div class="row"><span>Reading age</span><b id="ageT">--</b></div></div>

<div class="card" id="cH" data-s="ok"><div class="ct">Humidity<span class="tag" id="tgH">--</span></div>
<div class="big" id="vH">--<small>%</small></div>
<div class="row"><span>Alarm threshold</span><b id="thH">--</b></div>
<div class="row"><span>Reading age</span><b id="ageH">--</b></div></div>

<div class="card" id="cG" data-s="warn"><div class="ct">Gas sensor (MQ-135)<span class="tag" id="tgG">--</span></div>
<div class="big" id="vG">--<small>ADC</small></div>
<div class="row"><span>Raw ADC (avg)</span><b id="rawG">--</b></div>
<div class="row"><span>Baseline</span><b id="baseG">--</b></div>
<div class="row"><span>Relative change</span><b id="relG">--</b></div>
<div class="row"><span>Alarm threshold</span><b id="thG">--</b></div>
<div class="bar"><i id="calBar"></i></div><div class="lbl" id="calTxt">Baseline calibration: --</div></div>

<div class="card" id="cM" data-s="ok"><div class="ct">Motion (PIR)<span class="tag" id="tgM">--</span></div>
<div class="big" id="vM" style="font-size:1.8rem;padding:8px 0">--</div>
<div class="row"><span>Total events</span><b id="cntM">0</b></div>
<div class="row"><span>Last motion</span><b id="lastM">--</b></div>
<div class="bar"><i id="pirBar"></i></div><div class="lbl" id="pirTxt">PIR stabilization: --</div></div>

<div class="card"><div class="ct">Sensor health</div>
<div class="row"><span>DHT22 (temp/humidity)</span><span class="b" id="hD">--</span></div>
<div class="row"><span>MQ-135 (gas)</span><span class="b" id="hG">--</span></div>
<div class="row"><span>HC-SR501 (PIR)</span><span class="b" id="hP">--</span></div></div>

<div class="card"><div class="ct">System</div>
<div class="row"><span>Uptime</span><b id="up">--</b></div>
<div class="row"><span>Local IP</span><b id="ip">--</b></div>
<div class="row"><span>Signal (RSSI)</span><b id="rssi">--</b></div>
<div class="row"><span>Last update</span><b id="lastU">--</b></div></div>
</div>

<div class="grid charts">
<div class="card"><div class="ct">Temperature history<span class="lbl">last 5 min</span></div><canvas id="chT"></canvas></div>
<div class="card"><div class="ct">Humidity history<span class="lbl">last 5 min</span></div><canvas id="chH"></canvas></div>
<div class="card"><div class="ct">Gas sensor history (ADC)<span class="lbl">last 5 min</span></div><canvas id="chG"></canvas></div>
</div>

<footer>Educational prototype. Not a certified fire, gas or life-safety detection system. MQ-135 values are relative to a demonstration baseline and are not calibrated CO&#8322;, AQI or ppm measurements.</footer>
</div>
<script>
(function(){
'use strict';
var $=function(i){return document.getElementById(i)};
var MAXH=60,POLL_MS=5000,hist={t:[],h:[],g:[]},lastOk=0,fails=0,last=null,lastIso='--';
var MSG={NORMAL:'All monitored conditions are within limits.',
WARNING:'One or more readings are approaching their alarm thresholds.',
CALIBRATING:'Sensors are warming up. Gas baseline / PIR stabilization in progress; related alarms are suppressed.',
SENSOR_ERROR:'A sensor is not reporting valid data. Check wiring and power.',
ALARM:'Alarm condition active. See the reasons below.'};
function txt(id,v){var e=$(id);if(e.textContent!==v)e.textContent=v}
function f(v,d){return(v===null||v===undefined||isNaN(v))?'--':Number(v).toFixed(d)}
function pad(n){return String(n).padStart(2,'0')}
function fmtUp(s){s=Math.floor(s);var d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);
return(d?d+'d ':'')+pad(h)+':'+pad(m)+':'+pad(s%60)}
function fmtAgo(s){if(s<0)return'None yet';if(s<60)return s+' s ago';if(s<3600)return Math.floor(s/60)+' min ago';
return Math.floor(s/3600)+' h '+Math.floor(s%3600/60)+' min ago'}
function tag(id,cls,t){var e=$(id);e.className='tag '+cls;e.textContent=t}
function push(a,v){if(v===null||v===undefined||isNaN(v))return;a.push(v);if(a.length>MAXH)a.shift()}

function draw(id,arr,color,thr,dec){
var cv=$(id),dpr=window.devicePixelRatio||1,w=cv.clientWidth,h=cv.clientHeight;
if(!w||!h)return;
var pw0=Math.round(w*dpr),ph0=Math.round(h*dpr);
if(cv.width!==pw0||cv.height!==ph0){cv.width=pw0;cv.height=ph0}
var c=cv.getContext('2d');c.setTransform(dpr,0,0,dpr,0,0);c.clearRect(0,0,w,h);
var L=46,R=10,T=10,B=8,pw=w-L-R,ph=h-T-B;
c.font='11px system-ui,sans-serif';c.textBaseline='middle';
if(arr.length<2){c.fillStyle='#8a97b5';c.textAlign='center';c.fillText('Collecting data\u2026',w/2,h/2);return}
var mn=Math.min.apply(null,arr),mx=Math.max.apply(null,arr);
if(thr!==null&&thr!==undefined){mn=Math.min(mn,thr);mx=Math.max(mx,thr)}
var pad2=(mx-mn)*0.15;if(pad2<0.5)pad2=0.5;mn-=pad2;mx+=pad2;
var X=function(i){return L+pw*i/(MAXH-1)},Y=function(v){return T+ph*(1-(v-mn)/(mx-mn))};
c.strokeStyle='rgba(138,151,181,.18)';c.fillStyle='#8a97b5';c.textAlign='right';c.lineWidth=1;
for(var g=0;g<=4;g++){var yv=mn+(mx-mn)*g/4,y=Y(yv);c.beginPath();c.moveTo(L,y);c.lineTo(L+pw,y);c.stroke();c.fillText(yv.toFixed(dec),L-6,y)}
if(thr!==null&&thr!==undefined){c.save();c.setLineDash([5,4]);c.strokeStyle='#ef4444';c.beginPath();c.moveTo(L,Y(thr));c.lineTo(L+pw,Y(thr));c.stroke();c.restore()}
var gr=c.createLinearGradient(0,T,0,T+ph);gr.addColorStop(0,color+'55');gr.addColorStop(1,color+'00');
c.beginPath();c.moveTo(X(0),Y(arr[0]));for(var i=1;i<arr.length;i++)c.lineTo(X(i),Y(arr[i]));
c.lineTo(X(arr.length-1),T+ph);c.lineTo(X(0),T+ph);c.closePath();c.fillStyle=gr;c.fill();
c.beginPath();c.moveTo(X(0),Y(arr[0]));for(var j=1;j<arr.length;j++)c.lineTo(X(j),Y(arr[j]));
c.strokeStyle=color;c.lineWidth=2;c.lineJoin='round';c.stroke();
var k=arr.length-1;c.beginPath();c.arc(X(k),Y(arr[k]),3.5,0,6.283);c.fillStyle=color;c.fill()}

function redraw(){
var cfg=last&&last.config?last.config:null,b=last&&last.gas&&last.gas.baseline_valid?last.gas.baseline*(1+last.gas.threshold_pct/100):null;
draw('chT',hist.t,'#38bdf8',cfg?cfg.temp_alarm_c:null,1);
draw('chH',hist.h,'#a78bfa',cfg?cfg.hum_alarm_pct:null,1);
draw('chG',hist.g,'#facc15',b,0)}

function health(id,s){var e=$(id),cls='ok',t='OK';
if(s==='error'){cls='err';t='ERROR'}else if(s==='stale'){cls='warn';t='STALE'}
else if(s==='init'){cls='warn';t='STARTING'}else if(s==='calibrating'){cls='warn';t='CALIBRATING'}
else if(s==='stabilizing'){cls='warn';t='STABILIZING'}
e.className='b '+cls;e.textContent=t}

function render(d){
last=d;var st=d.state,cf=d.config;
document.body.setAttribute('data-state',st);
txt('stateName',st==='SENSOR_ERROR'?'SENSOR ERROR':st);txt('stateMsg',MSG[st]||'');
var L={temperature_high:'High temperature (\u2265 '+cf.temp_alarm_c+' \u00B0C)',humidity_high:'High humidity (\u2265 '+cf.hum_alarm_pct+' %)',
gas_rise:'Gas level +'+cf.gas_alarm_pct+' % over baseline',motion_detected:'Motion detected'};
var ch=$('alarms');ch.innerHTML='';
if(!d.alarms.length){var n=document.createElement('span');n.className='chip none';n.textContent='No active alarms';ch.appendChild(n)}
d.alarms.forEach(function(a){var s=document.createElement('span');s.className='chip';s.textContent=L[a]||a;ch.appendChild(s)});
$('led').className='led'+(d.led.on?' on':'');txt('ledTxt',d.led.on?'ON':'OFF');

var t=d.temperature;
$('vT').innerHTML=f(t.value,1)+'<small>\u00B0C</small>';
$('cT').setAttribute('data-s',!t.valid?'err':t.alarm?'bad':(t.warning||t.stale)?'warn':'ok');
if(!t.valid)tag('tgT','err','NO DATA');else if(t.stale)tag('tgT','warn','STALE');else if(t.alarm)tag('tgT','bad','ALARM');
else if(t.warning)tag('tgT','warn','WARNING');else tag('tgT','ok','NORMAL');
txt('thT','\u2265 '+cf.temp_alarm_c+' \u00B0C');txt('ageT',t.age_s<0?'--':t.age_s+' s');
var h=d.humidity;
$('vH').innerHTML=f(h.value,1)+'<small>%</small>';
$('cH').setAttribute('data-s',!h.valid?'err':h.alarm?'bad':(h.warning||h.stale)?'warn':'ok');
if(!h.valid)tag('tgH','err','NO DATA');else if(h.stale)tag('tgH','warn','STALE');else if(h.alarm)tag('tgH','bad','ALARM');
else if(h.warning)tag('tgH','warn','WARNING');else tag('tgH','ok','NORMAL');
txt('thH','\u2265 '+cf.hum_alarm_pct+' %');txt('ageH',h.age_s<0?'--':h.age_s+' s');

var g=d.gas;
$('vG').innerHTML=f(g.filtered,0)+'<small>ADC</small>';
txt('rawG',f(g.raw,0));txt('baseG',g.baseline_valid?f(g.baseline,0):'--');
txt('relG',g.relative_pct===null?'--':(g.relative_pct>=0?'+':'')+f(g.relative_pct,1)+' %');
txt('thG','+'+cf.gas_alarm_pct+' % over baseline');
$('cG').setAttribute('data-s',g.error?'err':g.alarm?'bad':(g.calibrating||g.warning)?'warn':'ok');
if(g.error)tag('tgG','err','ERROR');else if(g.calibrating)tag('tgG','warn','CALIBRATING');else if(g.alarm)tag('tgG','bad','ALARM');
else if(g.warning)tag('tgG','warn','WARNING');else tag('tgG','ok','NORMAL');
var cb=$('calBar');cb.style.width=g.calibration_pct+'%';cb.className=g.calibrating?'':'done';
txt('calTxt',g.calibrating?'Baseline calibration: '+g.calibration_pct+' % (keep air stable)':'Baseline calibration: complete');

var m=d.motion;
txt('vM',m.stabilizing?'Stabilizing':(m.active?'Motion detected':'No motion'));
$('cM').setAttribute('data-s',m.stabilizing?'warn':m.hold_active?'bad':'ok');
if(m.stabilizing)tag('tgM','warn','STABILIZING');else if(m.hold_active)tag('tgM','bad','EVENT');else tag('tgM','ok','CLEAR');
txt('cntM',String(m.events));txt('lastM',fmtAgo(m.last_ago_s));
var pb=$('pirBar');pb.style.width=m.stabilization_pct+'%';pb.className=m.stabilizing?'':'done';
txt('pirTxt',m.stabilizing?'PIR stabilization: '+m.stabilization_pct+' %':'PIR stabilization: complete');

health('hD',d.sensors.dht22);health('hG',d.sensors.mq135);health('hP',d.sensors.pir);
txt('ip',d.wifi.ip);txt('rssi',d.wifi.rssi===null?'--':d.wifi.rssi+' dBm');
txt('pRssi','Wi-Fi: '+(d.wifi.rssi===null?'--':d.wifi.rssi+' dBm'));

if(t.valid&&!t.stale)push(hist.t,t.value);
if(h.valid&&!h.stale)push(hist.h,h.value);
if(!g.error)push(hist.g,g.filtered);
var now=new Date();lastIso=pad(now.getHours())+':'+pad(now.getMinutes())+':'+pad(now.getSeconds());
redraw()}

function tick(){
var age=lastOk?(Date.now()-lastOk)/1000:1e9,online=age<12;
$('pOnline').className='pill '+(online?'on':'off');txt('tOnline',online?'ESP32 ONLINE':(lastOk?'ESP32 OFFLINE':'CONNECTING'));
$('stale').style.display=(lastOk&&age>15)?'block':'none';
if(last)txt('up',fmtUp(last.uptime_s+(online?age:0)));
txt('lastU',lastOk?lastIso+' ('+Math.floor(age)+' s ago)':'--')}

function poll(){
var delay=POLL_MS,ctl=('AbortController' in window)?new AbortController():null,to=null;
if(ctl)to=setTimeout(function(){ctl.abort()},4000);
fetch('/api/status',{cache:'no-store',signal:ctl?ctl.signal:undefined})
.then(function(r){if(!r.ok)throw new Error('HTTP '+r.status);return r.json()})
.then(function(d){clearTimeout(to);fails=0;lastOk=Date.now();render(d);tick()})
.catch(function(){clearTimeout(to);fails++;delay=fails<4?2000:POLL_MS;tick()})
.then(function(){setTimeout(poll,delay)})}

window.addEventListener('resize',redraw);
setInterval(tick,1000);poll();
})();
</script></body></html>)rawliteral";

// ============================ HELPERS ================================

// Overflow-safe elapsed-time check (works across millis() rollover).
static inline bool elapsedMs(uint32_t since, uint32_t interval) {
  return (uint32_t)(millis() - since) >= interval;
}

// Safe printf-style append into jsonBuf.
static void jAdd(size_t &n, const char *fmt, ...) {
  if (n >= sizeof(jsonBuf) - 1) return;
  va_list ap;
  va_start(ap, fmt);
  int w = vsnprintf(jsonBuf + n, sizeof(jsonBuf) - n, fmt, ap);
  va_end(ap);
  if (w < 0) return;
  size_t room = sizeof(jsonBuf) - n - 1;
  n += ((size_t)w < room) ? (size_t)w : room;
}

// Number-or-null (NaN/Inf never reach JSON).
static void jNum(size_t &n, const char *key, float v, bool valid, int dec) {
  if (valid && !isnan(v) && !isinf(v)) jAdd(n, "\"%s\":%.*f", key, dec, (double)v);
  else jAdd(n, "\"%s\":null", key);
}

static inline const char *tf(bool b) { return b ? "true" : "false"; }

// ============================ SENSOR STATUS HELPERS ==================
static bool dhtError()  { return dhtFails >= DHT_FAIL_LIMIT; }
static bool dhtStale()  { return !dhtHave || (uint32_t)(millis() - dhtLastValidMs) >= DHT_STALE_MS; }
static bool dhtUsable() { return dhtHave && !dhtStale() && !dhtError(); }

static int calibrationPct() {
  if (!gasCalibrating) return 100;
  uint32_t e = (uint32_t)(millis() - gasCalStartMs);
  if (e >= GAS_CAL_MS) return 100;
  return (int)((uint64_t)e * 100 / GAS_CAL_MS);
}

static int pirStabPct() {
  if (!pirStabilizing) return 100;
  uint32_t e = (uint32_t)(millis() - bootMs);
  if (e >= PIR_WARMUP_MS) return 100;
  return (int)((uint64_t)e * 100 / PIR_WARMUP_MS);
}

// ============================ SENSOR UPDATES =========================
static void updateUptime() {
  uint32_t now = millis();
  uptimeMs += (uint32_t)(now - lastTickMs);
  lastTickMs = now;
}

static void updateDht() {
  if (!elapsedMs(tDht, DHT_INTERVAL_MS)) return;
  tDht = millis();

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  bool bad = isnan(h) || isnan(t) || t < -40.0f || t > 80.0f || h < 0.0f || h > 100.0f;

  if (bad) {
    if (dhtFails < 255) dhtFails++;
    if (dhtFails == DHT_FAIL_LIMIT) Serial.println(F("[DHT22] Sensor error: no valid readings"));
  } else {
    if (dhtFails >= DHT_FAIL_LIMIT) Serial.println(F("[DHT22] Sensor recovered"));
    dhtFails = 0;
    temperatureC = t;
    humidityPct = h;
    dhtHave = true;
    dhtLastValidMs = millis();
  }
}

static void restartGasCalibration(const __FlashStringHelper *why) {
  gasCalibrating = true;
  gasBaselineValid = false;
  gasCalStartMs = millis();
  gasCalSum = 0;
  gasCalCount = 0;
  gasAlarm = false;
  gasWarn = false;
  gasRelPct = 0;
  Serial.print(F("[MQ135] Calibration (re)started: "));
  Serial.println(why);
}

static void updateGas() {
  if (!elapsedMs(tGas, GAS_SAMPLE_MS)) return;
  tGas = millis();

  uint32_t sum = 0;
  for (uint8_t i = 0; i < GAS_OVERSAMPLE; i++) sum += analogRead(PIN_MQ);
  float raw = (float)sum / GAS_OVERSAMPLE;
  gasRaw = raw;

  bool bad = (raw < GAS_ADC_MIN_VALID) || (raw > GAS_ADC_MAX_VALID);
  if (bad) {
    if (gasBadCount < 255) gasBadCount++;
    if (gasBadCount >= GAS_BAD_LIMIT) {
      if (!gasError) {
        gasError = true;
        Serial.println(F("[MQ135] Sensor error: ADC reading out of valid range"));
        restartGasCalibration(F("sensor error"));
      }
      gasCalStartMs = millis();   // hold calibration at 0 while faulty
    }
    return;
  }
  gasBadCount = 0;
  if (gasError) {
    gasError = false;
    Serial.println(F("[MQ135] Sensor recovered"));
    restartGasCalibration(F("sensor recovered"));
    gasFilterInit = false;
  }

  // Exponential moving average on top of oversampling.
  if (!gasFilterInit) { gasFiltered = raw; gasFilterInit = true; }
  else gasFiltered += GAS_EMA_ALPHA * (raw - gasFiltered);

  if (gasCalibrating) {
    uint32_t e = (uint32_t)(millis() - gasCalStartMs);
    if (e >= GAS_SETTLE_MS) { gasCalSum += gasFiltered; gasCalCount++; }
    if (e >= GAS_CAL_MS) {
      float base = (gasCalCount > 0) ? (float)(gasCalSum / (double)gasCalCount) : 0.0f;
      if (gasCalCount >= GAS_MIN_CAL_SAMPLES && base >= GAS_MIN_BASELINE) {
        gasBaseline = base;
        gasBaselineValid = true;
        gasCalibrating = false;
        Serial.printf("[MQ135] Baseline established: %.1f ADC counts (relative indicator only)\n", (double)gasBaseline);
      } else {
        restartGasCalibration(F("invalid baseline"));
      }
    }
    gasAlarm = false;
    gasWarn = false;
    return;
  }

  // Relative change vs baseline (baseline guaranteed > 0 here).
  if (gasBaselineValid && gasBaseline > 0.0f) {
    gasRelPct = (gasFiltered - gasBaseline) / gasBaseline * 100.0f;
    if (!gasAlarm && gasRelPct >= GAS_ALARM_PCT) gasAlarm = true;
    else if (gasAlarm && gasRelPct < (GAS_ALARM_PCT - GAS_HYST_PCT)) gasAlarm = false;
    gasWarn = !gasAlarm && (gasRelPct >= GAS_ALARM_PCT * GAS_WARN_FRACTION);
  } else {
    gasAlarm = false;
    gasWarn = false;
  }
}

static void updatePir() {
  bool lvl = (digitalRead(PIN_PIR) == HIGH);

  if (pirStabilizing) {
    if (elapsedMs(bootMs, PIR_WARMUP_MS)) {
      pirStabilizing = false;
      pirPrev = lvl;                 // ignore a level already present at end of warm-up
      Serial.println(F("[PIR] Stabilization complete"));
    } else {
      pirActive = false;
      return;
    }
  }

  pirActive = lvl;
  if (lvl && !pirPrev) {             // rising edge = new motion event
    if (!motionEver || elapsedMs(lastMotionEventMs, MOTION_COOLDOWN_MS)) {
      motionCount++;
      motionEver = true;
      lastMotionEventMs = millis();
      lastMotionUptimeMs = uptimeMs;
      motionHoldActive = true;
      motionHoldStartMs = millis();
      Serial.printf("[PIR] Motion event #%lu\n", (unsigned long)motionCount);
    }
  }
  pirPrev = lvl;

  if (motionHoldActive && elapsedMs(motionHoldStartMs, MOTION_LED_HOLD_MS)) motionHoldActive = false;
}

// ============================ ALARM LOGIC ============================
static void updateAlarms() {
  if (!elapsedMs(tAlarm, ALARM_EVAL_MS)) return;
  tAlarm = millis();

  bool usable = dhtUsable();

  if (usable) {
    if (!tempAlarm && temperatureC >= TEMP_ALARM_C) tempAlarm = true;
    else if (tempAlarm && temperatureC < (TEMP_ALARM_C - TEMP_HYST_C)) tempAlarm = false;
    if (!humAlarm && humidityPct >= HUM_ALARM_PCT) humAlarm = true;
    else if (humAlarm && humidityPct < (HUM_ALARM_PCT - HUM_HYST_PCT)) humAlarm = false;
    tempWarn = !tempAlarm && temperatureC >= (TEMP_ALARM_C - TEMP_WARN_MARGIN_C);
    humWarn  = !humAlarm && humidityPct >= (HUM_ALARM_PCT - HUM_WARN_MARGIN_PCT);
  } else {
    tempAlarm = humAlarm = tempWarn = humWarn = false;
  }

  alarmMask = 0;
  if (tempAlarm)        alarmMask |= ALM_TEMP;
  if (humAlarm)         alarmMask |= ALM_HUM;
  if (gasAlarm)         alarmMask |= ALM_GAS;
  if (motionHoldActive) alarmMask |= ALM_MOTION;

  bool anyErr = dhtError() || gasError;
  bool calib  = gasCalibrating || pirStabilizing || (!dhtHave && !dhtError());
  bool warn   = tempWarn || humWarn || gasWarn || (dhtHave && dhtStale() && !dhtError());

  if (alarmMask)      sysState = ST_ALARM;
  else if (anyErr)    sysState = ST_ERROR;
  else if (calib)     sysState = ST_CALIBRATION;
  else if (warn)      sysState = ST_WARNING;
  else                sysState = ST_NORMAL;

  ledOn = (alarmMask != 0);
  digitalWrite(PIN_LED, ledOn ? HIGH : LOW);
}

// ============================ WI-FI ==================================
static void wifiService() {
  bool connected = (WiFi.status() == WL_CONNECTED);

  if (connected) {
    if (!wifiWasConnected) {
      wifiWasConnected = true;
      IPAddress ip = WiFi.localIP();
      Serial.printf("[WiFi] Connected. IP: %u.%u.%u.%u  RSSI: %d dBm\n", ip[0], ip[1], ip[2], ip[3], WiFi.RSSI());
      Serial.printf("[WiFi] Dashboard URL: http://%u.%u.%u.%u/\n", ip[0], ip[1], ip[2], ip[3]);
      if (!serverStarted) {
        server.begin();
        serverStarted = true;
        Serial.println(F("[HTTP] Web server started on port 80"));
      }
    }
    return;
  }

  if (wifiWasConnected) {
    wifiWasConnected = false;
    tWifi = millis();
    Serial.println(F("[WiFi] Connection lost. Monitoring continues; reconnecting..."));
  }

  if (elapsedMs(tWifi, WIFI_RETRY_MS)) {
    tWifi = millis();
    Serial.println(F("[WiFi] Attempting (re)connection..."));
    WiFi.disconnect(false, false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

// ============================ WEB SERVER =============================
static const char *dhtStatusStr() {
  if (dhtError()) return "error";
  if (!dhtHave) return "init";
  if (dhtStale()) return "stale";
  return "ok";
}

static void buildStatusJson() {
  size_t n = 0;
  jsonBuf[0] = '\0';

  bool conn = (WiFi.status() == WL_CONNECTED);
  char ipBuf[16] = "0.0.0.0";
  if (conn) {
    IPAddress ip = WiFi.localIP();
    snprintf(ipBuf, sizeof(ipBuf), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
  }

  bool tValid = dhtHave && !dhtError();
  bool tStale = dhtStale();
  long ageS = dhtHave ? (long)((uint32_t)(millis() - dhtLastValidMs) / 1000UL) : -1L;

  jAdd(n, "{\"project\":\"Smart Room Environment and Safety Monitor\",\"state\":\"%s\",\"uptime_s\":%lu,",
       STATE_NAMES[sysState], (unsigned long)(uptimeMs / 1000ULL));

  jAdd(n, "\"wifi\":{\"connected\":%s,", tf(conn));
  if (conn) jAdd(n, "\"rssi\":%d,", (int)WiFi.RSSI()); else jAdd(n, "\"rssi\":null,");
  jAdd(n, "\"ip\":\"%s\"},", ipBuf);

  jAdd(n, "\"temperature\":{");
  jNum(n, "value", temperatureC, tValid, 1);
  jAdd(n, ",\"valid\":%s,\"stale\":%s,\"age_s\":%ld,\"alarm\":%s,\"warning\":%s},",
       tf(tValid), tf(tStale), ageS, tf(tempAlarm), tf(tempWarn));

  jAdd(n, "\"humidity\":{");
  jNum(n, "value", humidityPct, tValid, 1);
  jAdd(n, ",\"valid\":%s,\"stale\":%s,\"age_s\":%ld,\"alarm\":%s,\"warning\":%s},",
       tf(tValid), tf(tStale), ageS, tf(humAlarm), tf(humWarn));

  jAdd(n, "\"gas\":{");
  jNum(n, "raw", gasRaw, true, 0);            jAdd(n, ",");
  jNum(n, "filtered", gasFiltered, true, 1);  jAdd(n, ",");
  jNum(n, "baseline", gasBaseline, gasBaselineValid, 1); jAdd(n, ",");
  jNum(n, "relative_pct", gasRelPct, gasBaselineValid && !gasCalibrating && !gasError, 1);
  jAdd(n, ",\"threshold_pct\":%.0f,\"calibrating\":%s,\"calibration_pct\":%d,\"baseline_valid\":%s,"
          "\"error\":%s,\"alarm\":%s,\"warning\":%s},",
       (double)GAS_ALARM_PCT, tf(gasCalibrating), calibrationPct(), tf(gasBaselineValid),
       tf(gasError), tf(gasAlarm), tf(gasWarn));

  long lastAgo = motionEver ? (long)((uptimeMs - lastMotionUptimeMs) / 1000ULL) : -1L;
  jAdd(n, "\"motion\":{\"active\":%s,\"events\":%lu,\"last_ago_s\":%ld,\"stabilizing\":%s,"
          "\"stabilization_pct\":%d,\"hold_active\":%s},",
       tf(pirActive), (unsigned long)motionCount, lastAgo, tf(pirStabilizing), pirStabPct(), tf(motionHoldActive));

  jAdd(n, "\"led\":{\"on\":%s},", tf(ledOn));

  jAdd(n, "\"alarms\":[");
  bool first = true;
  if (alarmMask & ALM_TEMP)   { jAdd(n, "%s\"temperature_high\"", first ? "" : ","); first = false; }
  if (alarmMask & ALM_HUM)    { jAdd(n, "%s\"humidity_high\"", first ? "" : ","); first = false; }
  if (alarmMask & ALM_GAS)    { jAdd(n, "%s\"gas_rise\"", first ? "" : ","); first = false; }
  if (alarmMask & ALM_MOTION) { jAdd(n, "%s\"motion_detected\"", first ? "" : ","); first = false; }
  jAdd(n, "],");

  const char *mqStr = gasError ? "error" : (gasCalibrating ? "calibrating" : "ok");
  const char *pirStr = pirStabilizing ? "stabilizing" : "ok";
  jAdd(n, "\"sensors\":{\"dht22\":\"%s\",\"mq135\":\"%s\",\"pir\":\"%s\"},", dhtStatusStr(), mqStr, pirStr);

  jAdd(n, "\"config\":{\"temp_alarm_c\":%.1f,\"hum_alarm_pct\":%.1f,\"gas_alarm_pct\":%.0f,\"motion_hold_s\":%lu},",
       (double)TEMP_ALARM_C, (double)HUM_ALARM_PCT, (double)GAS_ALARM_PCT, (unsigned long)(MOTION_LED_HOLD_MS / 1000UL));

  jAdd(n, "\"notice\":\"Educational prototype. Not a certified safety device. Gas values are relative, not calibrated.\"}");
}

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

static void handleStatus() {
  buildStatusJson();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", jsonBuf);
}

static void handleFavicon() {
  server.send(204, "text/plain", "");
}

static void handleNotFound() {
  server.send(404, "text/plain", "404 Not Found");
}

// ============================ SERIAL REPORT ==========================
static void serialReport() {
  if (!elapsedMs(tSerial, SERIAL_REPORT_MS)) return;
  tSerial = millis();
  Serial.printf("[STAT] up=%lus T=%.1fC H=%.1f%% gas=%.0f base=%.0f rel=%.1f%% motion=%lu alarms=0x%02X state=%s wifi=%s\n",
                (unsigned long)(uptimeMs / 1000ULL),
                dhtHave ? (double)temperatureC : -999.0, dhtHave ? (double)humidityPct : -999.0,
                (double)gasFiltered, (double)gasBaseline, (double)gasRelPct,
                (unsigned long)motionCount, alarmMask, STATE_NAMES[sysState],
                (WiFi.status() == WL_CONNECTED) ? "up" : "down");
}

// ============================ SETUP / LOOP ===========================
void setup() {
  Serial.begin(115200);
  delay(200);   // one-time startup settle only
  Serial.println();
  Serial.println(F("=== Smart Room Environment and Safety Monitor ==="));
  Serial.println(F("Educational prototype - NOT a certified safety device."));

  // GPIO
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_MQ, INPUT);

  // ADC: 12-bit, 11 dB attenuation (~0-3.3 V range)
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MQ, ADC_11db);

  // Sensors
  dht.begin();

  // Timers
  bootMs = millis();
  lastTickMs = bootMs;
  tDht = tGas = tAlarm = tSerial = tWifi = bootMs;
  gasCalStartMs = bootMs;

  // Routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/favicon.ico", HTTP_GET, handleFavicon);
  server.onNotFound(handleNotFound);

  // Wi-Fi (non-blocking start; monitoring begins immediately)
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("[WiFi] Connecting to \"%s\"...\n", WIFI_SSID);

  Serial.println(F("[MQ135] 60 s demonstration baseline started (relative indicator only)"));
  Serial.println(F("[PIR] 30 s stabilization started"));
}

void loop() {
  updateUptime();
  updateDht();
  updateGas();
  updatePir();
  updateAlarms();
  wifiService();
  if (serverStarted) server.handleClient();
  serialReport();
  yield();
}
