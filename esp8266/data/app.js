// E-bike controller web UI: live telemetry + max speed setting + log stream
// + console. Data source: Server-Sent Events on /events ("state", "tel",
// "esp", "log", "cmd"); REST fallback /api/state + /api/log; commands
// POST /api/maxspeed and POST /api/console (output arrives as "log" events).
"use strict";

const STATES = ["INIT", "ARMING", "READY", "DRIVE", "BRAKE", "FAULT"];
const SOURCES = ["Potentiometer", "External throttle", "Remote"];
const FAULTS = [
  [0, "Battery undervoltage"], [1, "Battery overvoltage"], [2, "Overcurrent"],
  [3, "Throttle signal out of range"], [4, "Motor controller fault"], [5, "Hall sensor invalid"],
  [6, "ADC stalled"], [7, "Remote link lost"], [8, "Sensor noise"], [9, "Last reset: watchdog"],
  [10, "EEPROM error"],
];
const MODULE_FAULTS = {
  1: "short circuit", 2: "undervoltage", 3: "overvoltage", 4: "locked rotor", 5: "system bias",
  6: "MOS over-temperature", 7: "MOS low temperature", 8: "battery over-temperature",
  9: "battery low temperature", 10: "overcurrent", 11: "phase failure", 12: "MOS self-test failure",
};
const MAX_LOG_LINES = 400;
const CON_HISTORY_MAX = 20;

const $ = (id) => document.getElementById(id);
const model = { tel: {}, info: {}, esp: {} };
let pendingKmh = null;   // value being edited (not yet applied)
let pendingCmd = null;   // { id, kmh, timer }
let logPaused = false;
let logBacklog = [];
let lastEvent = 0;
const conPending = new Map();   // request id -> { line, timer }
const conHistory = [];          // newest last
let conHistPos = 0;

// ---------------------------------------------------------------- helpers --
function setText(id, text, cls) {
  const el = $(id);
  if (el.textContent !== text) el.textContent = text;
  if (cls !== undefined) el.className = cls;
}
function pct(permille) {
  return (typeof permille === "number") ? (permille / 10).toFixed(1) + " %" : "--";
}
function fmtUptime(s) {
  if (typeof s !== "number") return "--";
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60;
  return (h ? h + "h " : "") + (h || m ? m + "m " : "") + sec + "s";
}
function speedRange() {
  const lo = model.info.smin || model.esp.smin || 10;
  const hi = model.info.smax || model.esp.smax || 35;
  return [lo, hi];
}

// --------------------------------------------------------------- rendering --
function renderTelemetry() {
  const t = model.tel;
  const st = STATES[t.st] || "--";
  setText("st", st, "state " + st);
  setText("spd", (t.spdok === 1 && typeof t.spd === "number") ? (t.spd / 10).toFixed(1) : "--.-");
  setText("maxs", typeof t.maxs === "number" ? String(t.maxs) : "--");
  $("lim").hidden = t.lim !== 1;

  $("thr-b").style.width = (t.dem || 0) / 10 + "%";
  $("duty-b").style.width = (t.duty || 0) / 10 + "%";
  setText("thr-v", typeof t.dem === "number" ? Math.round(t.dem / 10) + "%" : "--");
  setText("duty-v", typeof t.duty === "number" ? Math.round(t.duty / 10) + "%" : "--");

  setText("src", SOURCES[t.src] || "--");
  setText("rpm", typeof t.rpm === "number" ? t.rpm + " rpm" : "--");
  setText("vb", typeof t.vb === "number" ? (t.vb / 1000).toFixed(1) + " V" : "n/a");
  setText("ib", typeof t.ib === "number" ? (t.ib / 1000).toFixed(1) + " A" : "n/a");
  if (typeof t.hall === "number") {
    const bits = t.hall.toString(2).padStart(3, "0");
    const bad = t.hall === 0 || t.hall === 7;
    setText("hall", bits + (bad ? " invalid" : " ok") + (t.hrpm ? " · " + t.hrpm + " rpm" : ""), bad ? "err" : "");
  } else {
    setText("hall", "n/a", "");
  }
  setText("brk", t.brk === 1 ? "ON" : "off", t.brk === 1 ? "warn" : "");
  setText("arm", t.arm === 1 ? "yes" : "no");
  setText("up", fmtUptime(t.up));

  const names = [];
  const flt = typeof t.flt === "number" ? t.flt : 0;
  for (const [bit, name] of FAULTS) {
    if (flt & (1 << bit)) {
      names.push(bit === 4 && t.mfc ? `${name}: ${MODULE_FAULTS[t.mfc] || "code " + t.mfc}` : name);
    }
  }
  const cutting = (flt & 0b11011111) !== 0; // UV OV OC THR MOD ADC LINK
  if (!names.length && t.st === 1 && t.dem > 0) names.push("Release the throttle to arm");
  setText("flt", names.length ? names.join(", ") : "none", cutting ? "err" : (names.length ? "warn" : ""));

  // Max speed editor follows the controller unless the user is editing.
  if (pendingKmh === null && typeof t.maxs === "number") showSetValue(t.maxs);
}

function renderLink() {
  const e = model.esp;
  const linkOk = e.link === true;
  setText("b-link", "Controller: " + (linkOk ? "online" : "offline"), "badge " + (linkOk ? "on" : "off"));
  const [lo, hi] = speedRange();
  const s = $("slider");
  if (Number(s.min) !== lo || Number(s.max) !== hi) {
    s.min = lo; s.max = hi;
    setText("smin", String(lo)); setText("smax", String(hi));
  }
  const fw = model.info.fw ? "STM32 fw " + model.info.fw : "STM32 fw --";
  const heap = typeof e.heap === "number" ? " · ESP heap " + Math.round(e.heap / 1024) + " kB" : "";
  const cl = typeof e.clients === "number" ? " · Wi-Fi clients " + e.clients : "";
  const err = typeof e.crc === "number" ? " · frames " + e.rx + " (" + e.crc + " bad)" : "";
  setText("foot", fw + cl + heap + err);
}

// ------------------------------------------------------------------- log ---
function appendLog(entries) {
  const box = $("log");
  const frag = document.createDocumentFragment();
  for (const e of entries) {
    const row = document.createElement("div");
    row.className = e.l || "";
    const t = document.createElement("span");
    t.className = "t";
    t.textContent = ((e.t || 0) / 1000).toFixed(3).padStart(9, " ") + " ";
    const g = document.createElement("span");
    g.className = "g";
    g.textContent = (e.l || "?") + " " + (e.g || "") + " ";
    row.append(t, g, document.createTextNode(e.m || ""));
    frag.appendChild(row);
  }
  box.appendChild(frag);
  while (box.childElementCount > MAX_LOG_LINES) box.removeChild(box.firstChild);
  if ($("autoscroll").checked) box.scrollTop = box.scrollHeight;
}
function onLog(entry) {
  if (logPaused) {
    logBacklog.push(entry);
    if (logBacklog.length > MAX_LOG_LINES) logBacklog.shift();
  } else {
    appendLog([entry]);
  }
}

// ----------------------------------------------------- max speed command ---
function showSetValue(v) {
  setText("set-v", String(v));
  const s = $("slider");
  if (Number(s.value) !== v) s.value = v;
  $("apply").disabled = pendingKmh === null || pendingCmd !== null;
}
function edit(v) {
  const [lo, hi] = speedRange();
  v = Math.min(hi, Math.max(lo, Math.round(v)));
  pendingKmh = (v === model.tel.maxs) ? null : v;
  showSetValue(v);
  setMsg(pendingKmh === null ? "" : "Not applied yet", "");
}
function setMsg(text, cls) { setText("cmd-msg", text, "msg " + (cls || "")); }

async function apply() {
  if (pendingKmh === null || pendingCmd) return;
  const kmh = pendingKmh;
  $("apply").disabled = true;
  setMsg("Sending " + kmh + " km/h…", "");
  try {
    const r = await fetch("/api/maxspeed", {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded" },
      body: new URLSearchParams({ kmh: String(kmh) }),
    });
    const j = await r.json().catch(() => ({}));
    if (r.status !== 202) throw new Error(j.error || "HTTP " + r.status);
    pendingCmd = { id: j.id, kmh, timer: setTimeout(() => finishCmd(false, "no confirmation"), 4000) };
  } catch (err) {
    setMsg("Failed: " + err.message, "err");
    $("apply").disabled = false;
  }
}
function finishCmd(ok, text) {
  if (!pendingCmd) return;
  clearTimeout(pendingCmd.timer);
  const kmh = pendingCmd.kmh;
  pendingCmd = null;
  if (ok) {
    pendingKmh = null;
    setMsg("Max speed set to " + kmh + " km/h (saved in EEPROM)", "ok");
  } else {
    setMsg("Not applied: " + text, "err");
  }
  showSetValue(pendingKmh !== null ? pendingKmh : (model.tel.maxs ?? kmh));
}

// ------------------------------------------------------------- console ---
function setConMsg(text, cls) { setText("con-msg", text, "msg " + (cls || "")); }

async function sendConsole(line) {
  line = line.trim();
  if (!line) return;
  if (/[,*$]/.test(line) || !/^[\x20-\x7e]+$/.test(line)) {
    setConMsg("Not sent: use plain ASCII without , * $", "err");
    return;
  }
  if (conHistory[conHistory.length - 1] !== line) {
    conHistory.push(line);
    if (conHistory.length > CON_HISTORY_MAX) conHistory.shift();
  }
  conHistPos = conHistory.length;
  // Show the output: resume a paused log and follow it.
  if (logPaused) $("pause").click();
  $("autoscroll").checked = true;
  setConMsg("Sending '" + line + "'…", "");
  try {
    const r = await fetch("/api/console", {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded" },
      body: new URLSearchParams({ line }),
    });
    const j = await r.json().catch(() => ({}));
    if (r.status !== 202) throw new Error(j.error || "HTTP " + r.status);
    const timer = setTimeout(() => finishConsole(j.id, false, "no confirmation"), 4000);
    conPending.set(j.id, { line, timer });
  } catch (err) {
    setConMsg("Failed: " + err.message, "err");
  }
}
function finishConsole(id, ok, text) {
  const p = conPending.get(id);
  if (!p) return false;
  clearTimeout(p.timer);
  conPending.delete(id);
  if (ok) setConMsg("'" + p.line + "' sent - output in the log above", "ok");
  else setConMsg("'" + p.line + "' failed: " + text, "err");
  return true;
}

// ---------------------------------------------------------------- events ---
function handleState(s) {
  if (s.tel) model.tel = s.tel;
  if (s.info) model.info = s.info;
  if (s.esp) model.esp = s.esp;
  renderTelemetry();
  renderLink();
}

function connect() {
  if (!("EventSource" in window)) { poll(); return; }
  const es = new EventSource("/events");
  const live = () => { lastEvent = Date.now(); setText("b-web", "Web: live", "badge on"); };
  es.addEventListener("open", live);
  es.addEventListener("error", () => setText("b-web", "Web: reconnecting", "badge off"));
  es.addEventListener("state", (ev) => { live(); handleState(JSON.parse(ev.data)); });
  es.addEventListener("tel", (ev) => { live(); model.tel = JSON.parse(ev.data); renderTelemetry(); });
  es.addEventListener("esp", (ev) => { live(); model.esp = JSON.parse(ev.data); renderLink(); });
  es.addEventListener("log", (ev) => { live(); onLog(JSON.parse(ev.data)); });
  es.addEventListener("cmd", (ev) => {
    live();
    const c = JSON.parse(ev.data);
    if (finishConsole(c.id, c.ok, c.text || "code " + c.code)) return;
    if (pendingCmd && c.id === pendingCmd.id) finishCmd(c.ok, c.text || "code " + c.code);
  });
  // Watchdog: refresh via REST if the stream went silent.
  setInterval(() => { if (Date.now() - lastEvent > 5000) refreshState(); }, 2500);
}

async function refreshState() {
  try {
    const r = await fetch("/api/state", { cache: "no-store" });
    handleState(await r.json());
  } catch (_) { /* offline */ }
}
function poll() { refreshState(); setInterval(refreshState, 1000); }

async function loadLogHistory() {
  try {
    const r = await fetch("/api/log", { cache: "no-store" });
    appendLog(await r.json());
  } catch (_) { /* ignore */ }
}

// ----------------------------------------------------------------- init ----
$("dec").addEventListener("click", () => edit(Number($("slider").value) - 1));
$("inc").addEventListener("click", () => edit(Number($("slider").value) + 1));
$("slider").addEventListener("input", (e) => edit(Number(e.target.value)));
$("apply").addEventListener("click", apply);
$("pause").addEventListener("click", () => {
  logPaused = !logPaused;
  $("pause").textContent = logPaused ? "Resume" : "Pause";
  if (!logPaused && logBacklog.length) { appendLog(logBacklog); logBacklog = []; }
});
$("clear").addEventListener("click", () => { $("log").textContent = ""; logBacklog = []; });
$("con").addEventListener("submit", (e) => {
  e.preventDefault();
  const v = $("con-in").value;
  $("con-in").value = "";
  sendConsole(v);
});
$("con-in").addEventListener("keydown", (e) => {
  if (e.key !== "ArrowUp" && e.key !== "ArrowDown") return;
  e.preventDefault();
  conHistPos = Math.max(0, Math.min(conHistory.length, conHistPos + (e.key === "ArrowUp" ? -1 : 1)));
  $("con-in").value = conHistory[conHistPos] || "";
});
document.querySelectorAll(".quick button").forEach((b) =>
  b.addEventListener("click", () => sendConsole(b.dataset.cmd)));

refreshState();
loadLogHistory();
connect();
