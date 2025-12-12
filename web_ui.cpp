#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "config.h"
#include "data_model.h"
#include "sd_logger.h"

extern ApexState g_state;

WebServer httpServer(80);

// Прототипы всех обработчиков
static void handleRoot();
static void handleStatus();
static void handleSetMode();
static void handleSetLogging();
static void handleSetConfig();
static void handleConfigPage();
static void handleLogsPage();
static void handleDownload();
static void handleDeleteLog();

void webInit() {
  httpServer.on("/",          handleRoot);
  httpServer.on("/status",    handleStatus);
  httpServer.on("/set_mode",  handleSetMode);
  httpServer.on("/set_logging", handleSetLogging);
  httpServer.on("/set_config",  handleSetConfig);
  httpServer.on("/config",    handleConfigPage);   // ← ЭТОГО НЕ ХВАТАЛО
  httpServer.on("/logs",      handleLogsPage);
  httpServer.on("/download",  handleDownload);
  httpServer.on("/delete",    handleDeleteLog);

  httpServer.begin();
}

void webHandleClient() {
  httpServer.handleClient();
}

// ---------- HTML & JS: главная страница ----------

static void handleRoot() {
  String page = R"====(
<html>
<head>
  <meta charset="utf-8">
  <title>ApexSync</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <style>
    body { font-family: Arial; background:#111; color:#eee; margin:0; padding:8px; }
    h1 { color:#8A2BE2; margin:4px 0; }
    table { border-collapse: collapse; margin-bottom: 10px; width:100%; max-width:600px; }
    td, th { border:1px solid #444; padding:3px 6px; font-size:12px; }
    .ok { color:#0f0; }
    .warn { color:#ff0; }
    .bad { color:#f33; }
    canvas { background:#000; border:1px solid #444; margin:4px 0; max-width:100%; }
    .btn { display:inline-block; padding:4px 8px; margin:2px; background:#333; color:#eee; text-decoration:none; border-radius:4px; border:1px solid #555; font-size:12px; }
    .btn:hover { background:#444; }
    .top-bar { display:flex; flex-wrap:wrap; align-items:center; gap:6px; margin-bottom:6px; }
    .flag-table { max-width:400px; }
  </style>
</head>
<body>
<div class="top-bar">
  <h1 style="flex:1 1 auto;">ApexSync <span style="font-size:11px;color:#888;">by ossssty</span></h1>
  <button class="btn" onclick="toggleMode()">WiFi/USB</button>
  <button class="btn" onclick="toggleBridge()">Bridge</button>
  <button class="btn" onclick="toggleLogging()">Logging</button>
  <a class="btn" href="/config">Config</a>
  <a class="btn" href="/logs">Logs</a>
</div>
<div id="mode"></div>
<div id="bridge"></div>
<div id="logging"></div>

<h2>Realtime data</h2>
<table>
  <tr><th>Param</th><th>Value</th></tr>
  <tr><td>RPM</td><td id="rpm"></td></tr>
  <tr><td>KPH</td><td id="kph"></td></tr>
  <tr><td>Boost (raw)</td><td id="boost"></td></tr>
  <tr><td>Inj Duty %</td><td id="injDuty"></td></tr>
  <tr><td>Inj ms</td><td id="injMs"></td></tr>
  <tr><td>Water Temp C</td><td id="wtr"></td></tr>
  <tr><td>Air Temp C</td><td id="air"></td></tr>
  <tr><td>Fuel Temp C</td><td id="fuelT"></td></tr>
  <tr><td>IG Lead</td><td id="igl"></td></tr>
  <tr><td>IG Trail</td><td id="igt"></td></tr>
  <tr><td>Knock</td><td id="knock"></td></tr>
  <tr><td>Battery V</td><td id="batt"></td></tr>
  <tr><td>PIM</td><td id="pim"></td></tr>
  <tr><td>PIM V</td><td id="pimV"></td></tr>
  <tr><td>TPS1 %</td><td id="tps1"></td></tr>
  <tr><td>TPS2 %</td><td id="tps2"></td></tr>
  <tr><td>TPS V</td><td id="tpsV"></td></tr>
  <tr><td>VMOP</td><td id="vmop"></td></tr>
  <tr><td>Fuel (Sns)</td><td id="fuel"></td></tr>
  <tr><td>O2</td><td id="o2"></td></tr>
</table>

<h2>Flags</h2>
<table class="flag-table">
  <tr><th>Flag</th><th>State</th></tr>
  <tr><td>STR</td><td id="flag_str"></td></tr>
  <tr><td>A/C</td><td id="flag_ac"></td></tr>
  <tr><td>PWS</td><td id="flag_pws"></td></tr>
  <tr><td>NTR</td><td id="flag_ntr"></td></tr>
  <tr><td>CLT</td><td id="flag_clt"></td></tr>
  <tr><td>STP</td><td id="flag_stp"></td></tr>
  <tr><td>CAT</td><td id="flag_cat"></td></tr>
  <tr><td>ELD</td><td id="flag_eld"></td></tr>
  <tr><td>HWL</td><td id="flag_hwl"></td></tr>
  <tr><td>FPD</td><td id="flag_fpd"></td></tr>
  <tr><td>FPR</td><td id="flag_fpr"></td></tr>
  <tr><td>APR</td><td id="flag_apr"></td></tr>
  <tr><td>PAC</td><td id="flag_pac"></td></tr>
  <tr><td>CCN</td><td id="flag_ccn"></td></tr>
  <tr><td>TCN</td><td id="flag_tcn"></td></tr>
  <tr><td>PRC</td><td id="flag_prc"></td></tr>
</table>

<h2>Graphs</h2>
<div style="font-size:11px; margin-bottom:4px;">
  Графики можно включать/выключать в Config.
</div>
<div id="graph_rpm_block">
  <div>RPM</div>
  <canvas id="g_rpm" width="480" height="80"></canvas>
</div>
<div id="graph_boost_block">
  <div>Boost</div>
  <canvas id="g_boost" width="480" height="80"></canvas>
</div>
<div id="graph_knock_block">
  <div>Knock</div>
  <canvas id="g_knock" width="480" height="80"></canvas>
</div>
<div id="graph_air_block">
  <div>Air Temp</div>
  <canvas id="g_air" width="480" height="80"></canvas>
</div>
<div id="graph_wtr_block">
  <div>Water Temp</div>
  <canvas id="g_wtr" width="480" height="80"></canvas>
</div>

<script>
let histLen = 200;
let h_rpm   = [];
let h_boost = [];
let h_knock = [];
let h_air   = [];
let h_wtr   = [];

let gCfgGraphs = {
  rpm:true, boost:true, knock:true, air:true, water:true
};

let curBridge  = false;
let curMode    = "Wi-Fi";
let curLogging = false;

function pushHist(arr, val) {
  arr.push(val);
  if (arr.length > histLen) arr.shift();
}

function drawGraph(canvasId, data, color, minY, maxY) {
  let c = document.getElementById(canvasId);
  if (!c) return;
  let ctx = c.getContext('2d');
  ctx.fillStyle = 'black';
  ctx.fillRect(0,0,c.width,c.height);
  ctx.strokeStyle = color;
  ctx.beginPath();
  if (data.length == 0) return;
  for (let i=0; i<data.length; i++) {
    let x = i * (c.width / (histLen-1));
    let v = data[i];
    if (v < minY) v = minY;
    if (v > maxY) v = maxY;
    let y = c.height - ( (v - minY) / (maxY - minY) * c.height );
    if (i==0) ctx.moveTo(x,y);
    else ctx.lineTo(x,y);
  }
  ctx.stroke();
}

function setText(id, txt) {
  let el = document.getElementById(id);
  if (el) el.textContent = txt;
}

function setFlag(id, v) {
  let el = document.getElementById(id);
  if (!el) return;
  if (v) {
    el.textContent = "ON";
    el.className = "ok";
  } else {
    el.textContent = "OFF";
    el.className = "";
  }
}

async function toggleBridge() {
  let newVal = curBridge ? 0 : 1;
  try {
    let r = await fetch('/set_config?pure_bridge='+newVal);
    if (r.ok) {
      curBridge = !curBridge;
    }
  } catch(e) {
    console.log(e);
  }
}

async function toggleMode() {
  let target = (curMode === "Wi-Fi") ? "usb" : "wifi";
  try {
    let r = await fetch('/set_mode?mode='+target);
    if (!r.ok) console.log("set_mode HTTP", r.status);
  } catch(e) {
    console.log(e);
  }
}

async function toggleLogging() {
  let newVal = curLogging ? 0 : 1;
  try {
    let r = await fetch('/set_logging?en='+newVal);
    if (r.ok) {
      curLogging = !curLogging;
    }
  } catch(e) {
    console.log(e);
  }
}

async function poll() {
  try {
    let r = await fetch('/status');
    if (!r.ok) throw new Error("HTTP " + r.status);
    let j = await r.json();

    setText('mode',    'Mode: ' + j.mode);
    setText('bridge',  'Pure bridge: ' + (j.pure_bridge ? 'ON' : 'OFF'));
    setText('logging', 'Logging: ' + (j.logging_enabled ? 'ON' : 'OFF') +
                       " ("+j.log_interval_ms+" ms)");

    curMode    = j.mode;
    curBridge  = j.pure_bridge;
    curLogging = j.logging_enabled;
    gCfgGraphs = j.graphs || gCfgGraphs;

    setText('rpm',    j.rpm.toFixed(0));
    setText('kph',    j.kph.toFixed(0));
    setText('boost',  j.boost.toFixed(1));
    setText('injDuty',j.inj_duty.toFixed(1));
    setText('injMs',  j.inj_ms.toFixed(2));
    setText('wtr',    j.water_temp.toFixed(1));
    setText('air',    j.air_temp.toFixed(1));
    setText('fuelT',  j.fuel_temp.toFixed(1));
    setText('igl',    j.ig_lead.toFixed(1));
    setText('igt',    j.ig_trail.toFixed(1));
    setText('knock',  j.knock.toFixed(0));
    setText('batt',   j.batt_v.toFixed(2));
    setText('pim',    j.pim.toFixed(2));
    setText('pimV',   j.pim_v.toFixed(3));
    setText('tps1',   j.tps1.toFixed(1));
    setText('tps2',   j.tps2.toFixed(1));
    setText('tpsV',   j.tps_v.toFixed(3));
    setText('vmop',   j.vmop.toFixed(2));
    setText('fuel',   j.fuel.toFixed(2));
    setText('o2',     j.o2.toFixed(2));

    setFlag('flag_str', j.flags.STR);
    setFlag('flag_ac',  j.flags.AC);
    setFlag('flag_pws', j.flags.PWS);
    setFlag('flag_ntr', j.flags.NTR);
    setFlag('flag_clt', j.flags.CLT);
    setFlag('flag_stp', j.flags.STP);
    setFlag('flag_cat', j.flags.CAT);
    setFlag('flag_eld', j.flags.ELD);
    setFlag('flag_hwl', j.flags.HWL);
    setFlag('flag_fpd', j.flags.FPD);
    setFlag('flag_fpr', j.flags.FPR);
    setFlag('flag_apr', j.flags.APR);
    setFlag('flag_pac', j.flags.PAC);
    setFlag('flag_ccn', j.flags.CCN);
    setFlag('flag_tcn', j.flags.TCN);
    setFlag('flag_prc', j.flags.PRC);

    let rpmBlock   = document.getElementById('graph_rpm_block');
    let bstBlock   = document.getElementById('graph_boost_block');
    let knkBlock   = document.getElementById('graph_knock_block');
    let airBlock   = document.getElementById('graph_air_block');
    let wtrBlock   = document.getElementById('graph_wtr_block');

    if (rpmBlock) rpmBlock.style.display   = gCfgGraphs.rpm   ? 'block' : 'none';
    if (bstBlock) bstBlock.style.display   = gCfgGraphs.boost ? 'block' : 'none';
    if (knkBlock) knkBlock.style.display   = gCfgGraphs.knock ? 'block' : 'none';
    if (airBlock) airBlock.style.display   = gCfgGraphs.air   ? 'block' : 'none';
    if (wtrBlock) wtrBlock.style.display   = gCfgGraphs.water ? 'block' : 'none';

    pushHist(h_rpm,   j.rpm);
    pushHist(h_boost, j.boost);
    pushHist(h_knock, j.knock);
    pushHist(h_air,   j.air_temp);
    pushHist(h_wtr,   j.water_temp);

    if (gCfgGraphs.rpm)   drawGraph('g_rpm',   h_rpm,   '#0f0', 0, 10000);
    if (gCfgGraphs.boost) drawGraph('g_boost', h_boost, '#0ff', 0, 2000);
    if (gCfgGraphs.knock) drawGraph('g_knock', h_knock, '#f00', 0, 300);
    if (gCfgGraphs.air)   drawGraph('g_air',   h_air,   '#ff0', -20, 80);
    if (gCfgGraphs.water) drawGraph('g_wtr',   h_wtr,   '#f80', -20, 120);

  } catch(e) {
    console.log(e);
  }
  setTimeout(poll, 200);
}
poll();
</script>
</body>
</html>
)====";

  httpServer.send(200, "text/html", page);
}

// ---------- /status ----------

static void handleStatus() {
  String json = "{";

  json += "\"mode\":\"";
  json += (g_state.wifiMode ? "Wi-Fi" : "USB");
  json += "\",";

  json += "\"pure_bridge\":";
  json += (g_state.pureBridge ? "true" : "false");
  json += ",";

  json += "\"logging_enabled\":";
  json += (g_state.loggingEnabled ? "true" : "false");
  json += ",";

  json += "\"log_interval_ms\":";
  json += g_state.logIntervalMs;
  json += ",";

  const auto &rt = g_state.rt;

  json += "\"rpm\":";        json += rt.rpm;        json += ",";
  json += "\"kph\":";        json += rt.kph;        json += ",";
  json += "\"boost\":";      json += rt.boostRaw;   json += ",";
  json += "\"inj_duty\":";   json += rt.injDuty;    json += ",";
  json += "\"inj_ms\":";     json += rt.injFP_ms;   json += ",";
  json += "\"water_temp\":"; json += rt.waterTemp;  json += ",";
  json += "\"air_temp\":";   json += rt.airTemp;    json += ",";
  json += "\"fuel_temp\":";  json += rt.fuelTemp;   json += ",";
  json += "\"ig_lead\":";    json += rt.igLead;     json += ",";
  json += "\"ig_trail\":";   json += rt.igTrail;    json += ",";
  json += "\"knock\":";      json += rt.knock;      json += ",";
  json += "\"batt_v\":";     json += rt.battV;      json += ",";
  json += "\"pim\":";        json += rt.pim;        json += ",";
  json += "\"pim_v\":";      json += rt.pimV;       json += ",";
  json += "\"tps1\":";       json += rt.tps1;       json += ",";
  json += "\"tps2\":";       json += rt.tps2;       json += ",";
  json += "\"tps_v\":";      json += rt.tpsV;       json += ",";
  json += "\"vmop\":";       json += rt.vmop;       json += ",";
  json += "\"fuel\":";       json += rt.fuel;       json += ",";
  json += "\"o2\":";         json += rt.o2;         json += ",";

  json += "\"flags\":{";
  #define FFLAG(name) json += "\"" #name "\":"; json += (rt.flags.name ? "true" : "false"); json += ",";
  FFLAG(STR); FFLAG(AC);  FFLAG(PWS); FFLAG(NTR);
  FFLAG(CLT); FFLAG(STP); FFLAG(CAT); FFLAG(ELD);
  FFLAG(HWL); FFLAG(FPD); FFLAG(FPR); FFLAG(APR);
  FFLAG(PAC); FFLAG(CCN); FFLAG(TCN); FFLAG(PRC);
  #undef FFLAG
  if (json.endsWith(",")) json.remove(json.length()-1);
  json += "},";

  json += "\"graphs\":{";
  json += "\"rpm\":";   json += (g_state.graphs.rpm   ? "true":"false"); json += ",";
  json += "\"boost\":"; json += (g_state.graphs.boost ? "true":"false"); json += ",";
  json += "\"knock\":"; json += (g_state.graphs.knock ? "true":"false"); json += ",";
  json += "\"air\":";   json += (g_state.graphs.air   ? "true":"false"); json += ",";
  json += "\"water\":"; json += (g_state.graphs.water ? "true":"false");
  json += "}";

  json += "}";

  httpServer.send(200, "application/json", json);
}

// ---------- /set_mode?mode=wifi|usb ----------

static void handleSetMode() {
  String m = httpServer.arg("mode");
  if (m == "wifi") g_state.wifiMode = true;
  else if (m == "usb") g_state.wifiMode = false;

  httpServer.send(200, "text/plain", "OK");
}

// ---------- /set_logging?en=0|1 ----------

static void handleSetLogging() {
  String e = httpServer.arg("en");
  if (e == "1") g_state.loggingEnabled = true;
  else g_state.loggingEnabled = false;

  httpServer.send(200, "text/plain", "OK");
}

// ---------- /set_config (графики, pure_bridge, log_interval) ----------

static void handleSetConfig() {
  if (httpServer.hasArg("rpm"))   g_state.graphs.rpm   = true;  else g_state.graphs.rpm   = false;
  if (httpServer.hasArg("boost")) g_state.graphs.boost = true;  else g_state.graphs.boost = false;
  if (httpServer.hasArg("knock")) g_state.graphs.knock = true;  else g_state.graphs.knock = false;
  if (httpServer.hasArg("air"))   g_state.graphs.air   = true;  else g_state.graphs.air   = false;
  if (httpServer.hasArg("water")) g_state.graphs.water = true;  else g_state.graphs.water = false;

  if (httpServer.hasArg("pure_bridge")) {
    String v = httpServer.arg("pure_bridge");
    g_state.pureBridge = (v == "1" || v == "on");
  } else {
    g_state.pureBridge = false;
  }

  if (httpServer.hasArg("log_interval")) {
    uint32_t iv = httpServer.arg("log_interval").toInt();
    if (iv < LOG_INTERVAL_MIN) iv = LOG_INTERVAL_MIN;
    if (iv > LOG_INTERVAL_MAX) iv = LOG_INTERVAL_MAX;
    g_state.logIntervalMs = iv;
  }

  httpServer.sendHeader("Location", "/config");
  httpServer.send(303);
}

// ---------- /config (HTML-форма настроек) ----------

static void handleConfigPage() {
  String page = R"====(
<html><head>
<meta charset="utf-8">
<title>ApexSync Config</title>
<style>
 body { background:#111; color:#eee; font-family:Arial; }
 .btn { padding:6px 12px; background:#333; border:1px solid #555;
        color:#fff; text-decoration:none; border-radius:5px; }
 .btn:hover { background:#444; }
 label { display:block; margin:4px 0; }
</style>
</head><body>
<h1>Config</h1>

<form method="GET" action="/set_config">
  <h3>Graphs</h3>
  <label><input type="checkbox" name="rpm"   %RPM%> RPM</label>
  <label><input type="checkbox" name="boost" %BOOST%> Boost</label>
  <label><input type="checkbox" name="knock" %KNOCK%> Knock</label>
  <label><input type="checkbox" name="air"   %AIR%> Air temp</label>
  <label><input type="checkbox" name="water" %WATER%> Water temp</label>

  <h3>Pure bridge</h3>
  <label><input type="checkbox" name="pure_bridge" %PBRIDGE%> Enable pure bridge</label>

  <h3>Logging interval (ms)</h3>
  <input type="number" name="log_interval" min="50" max="2000" value="%LOGIV%"><br><br>

  <input type="submit" class="btn" value="Save">
</form>

<br><a class="btn" href="/">Back</a>
</body></html>
)====";

  page.replace("%RPM%",    g_state.graphs.rpm   ? "checked" : "");
  page.replace("%BOOST%",  g_state.graphs.boost ? "checked" : "");
  page.replace("%KNOCK%",  g_state.graphs.knock ? "checked" : "");
  page.replace("%AIR%",    g_state.graphs.air   ? "checked" : "");
  page.replace("%WATER%",  g_state.graphs.water ? "checked" : "");
  page.replace("%PBRIDGE%",g_state.pureBridge   ? "checked" : "");
  page.replace("%LOGIV%",  String(g_state.logIntervalMs));

  httpServer.send(200, "text/html", page);
}

// ---------- /logs ----------

static void handleLogsPage() {
  String page = R"=====(
<html><head>
<meta charset='utf-8'>
<title>ApexSync • Logs</title>
<style>
  body { background:#111; color:#eee; font-family:Arial; }
  .btn { padding:6px 12px; background:#333; border:1px solid #555;
         color:#fff; text-decoration:none; border-radius:5px; }
  .btn:hover { background:#444; }
  table { border-collapse: collapse; width:100%; }
  td,th { border:1px solid #444; padding:6px; }
</style>
</head><body>
<h1>Log Files</h1>
<table>
<tr><th>File</th><th>Actions</th></tr>
)=====";

  String rows;
  sdListFilesHTML(rows);
  page += rows;

  page += R"=====(
</table>
<br><a class='btn' href='/'>Back</a>
</body></html>
)=====";

  httpServer.send(200, "text/html", page);
}

// ---------- /download?file=... ----------

static void handleDownload() {
  String fn = httpServer.arg("file");
  if (fn.isEmpty()) {
    httpServer.send(400, "text/plain", "file param required");
    return;
  }

  WiFiClient client = httpServer.client();
  httpServer.setContentLength(CONTENT_LENGTH_UNKNOWN);
  httpServer.send(200, "application/octet-stream", "");

  sdSendFile(client, fn);
}

// ---------- /delete?file=... ----------

static void handleDeleteLog() {
  String fn = httpServer.arg("file");
  if (!fn.isEmpty()) {
    sdDeleteFile(fn);
  }
  httpServer.sendHeader("Location", "/logs");
  httpServer.send(303);
}
