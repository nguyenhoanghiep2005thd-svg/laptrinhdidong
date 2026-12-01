#include <WiFi.h>
#include <WebServer.h>
#include <time.h>

// ====== SỬA 2 DÒNG NÀY ======
const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
const char* WIFI_PASS = "MAT_KHAU_WIFI";
// ============================

const int PIR_PIN = 13;   // chân OUT của PIR
const int LED_PIN = 4;    // chân LED (qua điện trở 220 ohm)

WebServer server(80);

enum Mode { AUTO, ALWAYS_ON, ALWAYS_OFF };
Mode mode = AUTO;
unsigned long holdMs = 10000;      // thời gian giữ đèn sau khi hết chuyển động
unsigned long lastMotionMs = 0;
bool everMotion = false;
bool ledOn = false;
int lastPir = LOW;

const int MAX_HIST = 20;
time_t hist[MAX_HIST];
int histCount = 0;

// >>> THÊM CORS: cho phép app chạy ở máy chủ khác (laptop/điện thoại) gọi API.
// Nếu app được phục vụ từ chính ESP32 thì các dòng này không bắt buộc nhưng vô hại.
static void addCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void addEvent() {
  if (histCount < MAX_HIST) histCount++;
  for (int i = histCount - 1; i > 0; i--) hist[i] = hist[i - 1];  // đẩy cũ xuống
  hist[0] = time(nullptr);                                        // mới nhất ở đầu
}

String fmt(time_t t, const char* f) {
  struct tm tmv;
  localtime_r(&t, &tmv);
  char buf[24];
  strftime(buf, sizeof(buf), f, &tmv);
  return String(buf);
}

int todayCount() {
  time_t now = time(nullptr);
  struct tm n, h;
  localtime_r(&now, &n);
  int c = 0;
  for (int i = 0; i < histCount; i++) {
    localtime_r(&hist[i], &h);
    if (h.tm_yday == n.tm_yday && h.tm_year == n.tm_year) c++;
  }
  return c;
}

const char* modeName() {
  return mode == AUTO ? "auto" : (mode == ALWAYS_ON ? "on" : "off");
}

void handleStatus() {
  addCors();                       // >>> CORS
  String j = "{";
  j += "\"led\":" + String(ledOn ? 1 : 0);
  j += ",\"motion\":" + String(lastPir == HIGH ? 1 : 0);
  j += ",\"mode\":\"" + String(modeName()) + "\"";
  j += ",\"hold\":" + String(holdMs / 1000);
  j += ",\"today\":" + String(todayCount());
  j += ",\"last\":\"" + (histCount ? fmt(hist[0], "%H:%M") : String("")) + "\"";
  j += ",\"history\":[";
  for (int i = 0; i < histCount; i++) {
    if (i) j += ",";
    j += "\"" + fmt(hist[i], "%H:%M  %d/%m") + "\"";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleMode() {
  addCors();                       // >>> CORS
  String m = server.arg("m");
  if (m == "auto") mode = AUTO;
  else if (m == "on") mode = ALWAYS_ON;
  else if (m == "off") mode = ALWAYS_OFF;
  server.send(200, "text/plain", "ok");
}

void handleHold() {
  addCors();                       // >>> CORS
  int s = server.arg("s").toInt();
  if (s >= 1 && s <= 600) holdMs = (unsigned long)s * 1000UL;
  server.send(200, "text/plain", "ok");
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="vi">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#14161a">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="apple-mobile-web-app-title" content="Đèn cảm biến">
<title>Đèn cảm biến</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Ccircle cx='16' cy='16' r='14' fill='%23f5b942'/%3E%3C/svg%3E">
<style>
:root{
  --bg:#14161a;--card:#1e2127;--card2:#252a32;--line:#2e333d;
  --txt:#f2efe9;--muted:#a7adb8;--amber:#f5b942;--ok:#3ddc84;--bad:#ff5d5d;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{height:100%}
body{margin:0;background:var(--bg);color:var(--txt);
  font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
  display:flex;justify-content:center;overscroll-behavior:none}
#app{width:100%;max-width:480px;min-height:100dvh;display:flex;flex-direction:column;position:relative}
header{display:flex;align-items:center;justify-content:space-between;gap:10px;
  padding:calc(env(safe-area-inset-top) + 14px) 20px 8px}
h1{font-size:20px;margin:0;font-weight:800;letter-spacing:-.02em}
.pill{font-size:12px;font-weight:700;padding:7px 11px;border-radius:999px;
  display:inline-flex;align-items:center;gap:6px;cursor:pointer;user-select:none}
.pill::before{content:"";width:7px;height:7px;border-radius:50%;background:currentColor;flex-shrink:0}
.pill.ok{color:var(--ok);background:rgba(61,220,132,.12)}
.pill.bad{color:var(--bad);background:rgba(255,93,93,.12)}
.pill.wait{color:var(--muted);background:rgba(167,173,184,.12)}
main{flex:1;overflow-y:auto;padding:8px 16px 120px;-webkit-overflow-scrolling:touch}
.page{display:none;flex-direction:column;gap:14px}
.page.show{display:flex;animation:fade .25s ease}
@keyframes fade{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
.muted{color:var(--muted)}
.small{font-size:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:16px}
.hero{display:flex;flex-direction:column;align-items:center;text-align:center;padding:28px 16px 22px}
.bulb{width:150px;height:150px;border-radius:50%;display:flex;align-items:center;justify-content:center;
  font-weight:800;font-size:15px;letter-spacing:.05em;color:var(--muted);transition:.35s;margin-bottom:18px;
  background:radial-gradient(circle at 50% 38%,#3a3f49,#2a2e37);border:1px solid #3a3f49}
.bulb.on{background:radial-gradient(circle at 50% 36%,#ffe08a,#f5b942);color:#4a3500;
  box-shadow:0 0 70px 6px rgba(245,185,66,.35),inset 0 0 22px rgba(255,255,255,.45)}
.h-status{font-size:21px;font-weight:800}
.live-dot{display:inline-flex;align-items:center;gap:7px;font-size:12px;color:var(--muted);margin-top:10px}
.live-dot i{width:8px;height:8px;border-radius:50%;background:#4a505c;flex-shrink:0}
.live-dot.live i{background:var(--ok);animation:pulse 1.4s infinite}
@keyframes pulse{0%{box-shadow:0 0 0 0 rgba(61,220,132,.55)}70%{box-shadow:0 0 0 10px rgba(61,220,132,0)}100%{box-shadow:0 0 0 0 rgba(61,220,132,0)}}
.stats{display:flex;gap:12px}
.stat{flex:1;background:var(--card);border:1px solid var(--line);border-radius:18px;padding:14px 16px}
.big{font-size:26px;font-weight:800;margin-top:2px}
.label{font-size:11px;font-weight:800;color:var(--muted);text-transform:uppercase;
  letter-spacing:.07em;margin:2px 4px 8px}
.seg{display:flex;gap:6px;background:var(--card);border:1px solid var(--line);border-radius:16px;padding:5px}
.seg button{flex:1;min-height:46px;border:0;border-radius:11px;background:transparent;
  color:var(--muted);font-size:14px;font-weight:700;transition:.18s;cursor:pointer}
.seg button.act{background:var(--amber);color:#14161a;box-shadow:0 4px 16px rgba(245,185,66,.3)}
.chips{display:flex;flex-wrap:wrap;gap:8px}
.chip{min-height:42px;padding:0 15px;border-radius:12px;border:1px solid var(--line);
  background:var(--card);color:var(--muted);font-weight:700;font-size:13px;cursor:pointer;transition:.18s}
.chip.act{background:var(--amber);color:#14161a;border-color:var(--amber)}
.hist-item{display:flex;align-items:center;gap:12px;background:var(--card);
  border:1px solid var(--line);border-radius:14px;padding:12px 14px;animation:fade .2s ease}
.hist-item .dot{width:9px;height:9px;border-radius:50%;background:var(--amber);
  box-shadow:0 0 10px rgba(245,185,66,.6);flex-shrink:0}
.h-time{font-weight:800;font-size:16px}
.h-tag{margin-left:auto;font-size:11px;font-weight:700;color:var(--muted);
  background:var(--card2);padding:4px 9px;border-radius:999px}
.empty{text-align:center;color:var(--muted);font-size:14px;padding:34px 16px;line-height:1.6}
.field{display:flex;flex-direction:column;gap:8px;margin-bottom:14px}
input[type=text],select{width:100%;min-height:48px;background:var(--bg);border:1px solid var(--line);
  border-radius:12px;color:var(--txt);padding:0 14px;font-size:15px;outline:none;font-family:inherit}
input[type=text]:focus,select:focus{border-color:var(--amber)}
.btn{min-height:48px;border:0;border-radius:12px;font-weight:800;font-size:15px;cursor:pointer;padding:0 16px;font-family:inherit}
.btn.primary{background:var(--amber);color:#14161a}
.btn.ghost{background:var(--card2);color:var(--txt);border:1px solid var(--line)}
.switch{display:flex;align-items:center;justify-content:space-between;gap:14px;padding:13px 0}
.switch + .switch{border-top:1px solid var(--line)}
.toggle{position:relative;width:50px;height:30px;border-radius:999px;background:#3a3f49;
  transition:.2s;flex-shrink:0;cursor:pointer}
.toggle::after{content:"";position:absolute;top:3px;left:3px;width:24px;height:24px;
  border-radius:50%;background:#fff;transition:.2s}
.toggle.on{background:var(--amber)}
.toggle.on::after{left:23px}
code{background:var(--card2);padding:1px 5px;border-radius:5px;font-size:.9em}
nav{position:fixed;bottom:0;left:50%;transform:translateX(-50%);width:100%;max-width:480px;
  display:flex;gap:6px;padding:10px 16px calc(env(safe-area-inset-bottom) + 10px);
  background:linear-gradient(to top,var(--bg) 72%,transparent);z-index:20}
nav button{flex:1;min-height:54px;border:0;border-radius:14px;background:transparent;
  color:var(--muted);font-size:11px;font-weight:700;display:flex;flex-direction:column;
  align-items:center;justify-content:center;gap:3px;cursor:pointer;font-family:inherit}
nav button.act{background:var(--card);color:var(--amber)}
nav button svg{width:21px;height:21px}
.modal{position:fixed;inset:0;background:rgba(0,0,0,.62);display:none;align-items:flex-end;
  justify-content:center;z-index:50;backdrop-filter:blur(2px)}
.modal.show{display:flex}
.sheet{width:100%;max-width:480px;background:var(--card);border:1px solid var(--line);
  border-radius:22px 22px 0 0;padding:14px 20px calc(env(safe-area-inset-bottom) + 22px);
  animation:up .25s ease}
@keyframes up{from{transform:translateY(30px);opacity:.4}to{transform:none;opacity:1}}
.grip{width:40px;height:5px;border-radius:3px;background:#3a3f49;margin:0 auto 16px}
#toast{position:fixed;left:50%;bottom:96px;transform:translate(-50%,20px);background:#2a2f38;
  color:var(--txt);padding:12px 18px;border-radius:12px;font-size:14px;font-weight:600;
  opacity:0;transition:.25s;z-index:60;pointer-events:none;border:1px solid var(--line);
  max-width:calc(100% - 32px);text-align:center}
#toast.show{opacity:1;transform:translate(-50%,0)}
#toast.err{background:#3a1f22;border-color:#6b2b30;color:#ffb3b3}
</style>
</head>
<body>
<div id="app">
  <header>
    <h1>Đèn cảm biến</h1>
    <span id="conn" class="pill wait" onclick="poll()">Đang kết nối…</span>
  </header>

  <main>
    <!-- HOME -->
    <section id="view-home" class="page show">
      <div class="card hero">
        <div id="bulb" class="bulb">TẮT</div>
        <div id="h-status" class="h-status">Đang kết nối…</div>
        <div id="h-sub" class="muted small" style="margin-top:6px">—</div>
        <div id="motionLine" class="live-dot"><i></i><span id="motionText">Chờ dữ liệu</span></div>
      </div>

      <div class="stats">
        <div class="stat">
          <div class="muted small">Hôm nay</div>
          <div id="s-today" class="big">0</div>
          <div class="muted small">lần chuyển động</div>
        </div>
        <div class="stat">
          <div class="muted small">Lần gần nhất</div>
          <div id="s-last" class="big">--:--</div>
          <div class="muted small">giờ:phút</div>
        </div>
      </div>

      <div>
        <div class="label">Chế độ</div>
        <div class="seg">
          <button id="mode-auto" onclick="setMode('auto')">Tự động</button>
          <button id="mode-on" onclick="setMode('on')">Luôn bật</button>
          <button id="mode-off" onclick="setMode('off')">Tắt</button>
        </div>
      </div>

      <div>
        <div class="label">Giữ đèn sau chuyển động</div>
        <div class="chips" id="holdRow">
          <button class="chip" data-hold="5" onclick="setHold(5)">5 giây</button>
          <button class="chip" data-hold="10" onclick="setHold(10)">10 giây</button>
          <button class="chip" data-hold="30" onclick="setHold(30)">30 giây</button>
          <button class="chip" data-hold="60" onclick="setHold(60)">1 phút</button>
          <button class="chip" data-hold="180" onclick="setHold(180)">3 phút</button>
        </div>
      </div>
    </section>

    <!-- HISTORY -->
    <section id="view-history" class="page">
      <div style="display:flex;align-items:flex-end;justify-content:space-between;margin:4px 2px 0">
        <div>
          <h2 style="margin:0;font-size:19px">Lịch sử chuyển động</h2>
          <div class="muted small" style="margin-top:2px">
            <span id="hist-count">0</span> lần gần nhất
          </div>
        </div>
        <button class="btn ghost" style="min-height:38px;padding:0 14px;font-size:13px" onclick="poll()">Làm mới</button>
      </div>
      <div id="hist-list" style="display:flex;flex-direction:column;gap:10px;margin-top:2px"></div>
    </section>

    <!-- SETTINGS -->
    <section id="view-settings" class="page">
      <div>
        <div class="label">Kết nối ESP32</div>
        <div class="card">
          <div class="field">
            <label class="muted small">Địa chỉ IP của ESP32</label>
            <input id="baseInput" type="text" inputmode="url" placeholder="192.168.1.50"
                   autocomplete="off" spellcheck="false">
          </div>
          <div style="display:flex;gap:10px">
            <button class="btn primary" style="flex:1" onclick="saveBase()">Lưu &amp; kiểm tra</button>
            <button class="btn ghost" style="flex:1" onclick="disconnect()">Ngắt</button>
          </div>
          <div class="muted small" style="margin-top:12px;line-height:1.55">
            Nhập IP hiện trên Serial Monitor của ESP32. Điện thoại và ESP32 phải cùng một mạng WiFi.
            Firmware cần bật CORS — xem <code>README.md</code>.
          </div>
        </div>
      </div>

      <div class="card" style="padding-top:6px;padding-bottom:6px">
        <div class="switch">
          <div>
            <div style="font-weight:700">Dữ liệu mẫu (Demo)</div>
            <div class="muted small">Xem thử giao diện khi chưa có thiết bị</div>
          </div>
          <div id="demoToggle" class="toggle" onclick="toggleDemo()"></div>
        </div>
        <div class="switch">
          <div>
            <div style="font-weight:700">Tần suất cập nhật</div>
            <div class="muted small">Nhỏ hơn = mượt hơn, tốn pin hơn</div>
          </div>
          <select id="intervalSel" style="width:auto;min-height:44px" onchange="setPollInterval(this.value)">
            <option value="1000">1 giây</option>
            <option value="2000">2 giây</option>
            <option value="5000">5 giây</option>
          </select>
        </div>
      </div>

      <div class="card">
        <div style="font-weight:700;margin-bottom:6px">Về ứng dụng</div>
        <div class="muted small" style="line-height:1.65">
          Đèn cảm biến chuyển động · ESP32 + PIR.<br>
          Ứng dụng gọi trực tiếp <code>/api/status</code>, <code>/api/mode</code>,
          <code>/api/hold</code> của thiết bị theo thời gian thực.
        </div>
      </div>
    </section>
  </main>

  <nav>
    <button data-tab="home" class="act" onclick="tab('home')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3 10.5 12 3l9 7.5"/><path d="M5 9.5V21h14V9.5"/></svg>
      Trang chủ
    </button>
    <button data-tab="history" onclick="tab('history')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M3 12a9 9 0 1 0 3-6.7L3 8"/><path d="M3 3v5h5"/><path d="M12 7v5l3 2"/></svg>
      Lịch sử
    </button>
    <button data-tab="settings" onclick="tab('settings')">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .3 1.9l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-1.9-.3 1.7 1.7 0 0 0-1 1.5V21a2 2 0 1 1-4 0v-.1a1.7 1.7 0 0 0-1.1-1.5 1.7 1.7 0 0 0-1.9.3l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1a1.7 1.7 0 0 0 .3-1.9 1.7 1.7 0 0 0-1.5-1H3a2 2 0 1 1 0-4h.1a1.7 1.7 0 0 0 1.5-1.1 1.7 1.7 0 0 0-.3-1.9l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1a1.7 1.7 0 0 0 1.9.3H9a1.7 1.7 0 0 0 1-1.5V3a2 2 0 1 1 4 0v.1a1.7 1.7 0 0 0 1 1.5 1.7 1.7 0 0 0 1.9-.3l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1a1.7 1.7 0 0 0-.3 1.9V9a1.7 1.7 0 0 0 1.5 1H21a2 2 0 1 1 0 4h-.1a1.7 1.7 0 0 0-1.5 1z"/></svg>
      Cài đặt
    </button>
  </nav>
</div>

<div id="modal" class="modal">
  <div class="sheet">
    <div class="grip"></div>
    <h2 style="margin:0 0 6px;font-size:20px">Kết nối tới đèn cảm biến</h2>
    <p class="muted small" style="margin:0 0 16px;line-height:1.55">
      Nhập địa chỉ IP hiện trên Serial Monitor của ESP32.
      Điện thoại và ESP32 phải cùng một mạng WiFi.
    </p>
    <div class="field">
      <input id="modalBase" type="text" inputmode="url" placeholder="192.168.1.50"
             autocomplete="off" spellcheck="false">
    </div>
    <button class="btn primary" style="width:100%;margin-bottom:10px" onclick="modalConnect()">Kết nối</button>
    <button class="btn ghost" style="width:100%" onclick="startDemo()">Dùng dữ liệu mẫu (Demo)</button>
    <div class="muted small" style="margin-top:14px;text-align:center">
      Bạn có thể đổi IP bất cứ lúc nào trong tab Cài đặt
    </div>
  </div>
</div>

<div id="toast"></div>

<script>
"use strict";

/* ────────────── Cấu hình lưu trên máy ────────────── */
const STORE = "ledapp.v1";
let cfg = { base: null, demo: false, interval: 1000 };
try { Object.assign(cfg, JSON.parse(localStorage.getItem(STORE) || "{}")); } catch (e) {}
function saveCfg() { try { localStorage.setItem(STORE, JSON.stringify(cfg)); } catch (e) {} }

/* ────────────── Trạng thái ứng dụng ────────────── */
let app = {
  connected: false,
  tried: false,
  esp: { led: 0, motion: 0, mode: "auto", hold: 10, today: 0, last: "", history: [] },
};
let pollTimer = null;
let polling = false;

const $ = (id) => document.getElementById(id);

function normBase(v) {
  if (!v) return "";
  v = v.trim();
  if (!/^https?:\/\//i.test(v)) v = "http://" + v;
  return v.replace(/\/+$/, "");
}
function withTimeout(ms) {
  const c = new AbortController();
  const t = setTimeout(() => c.abort(), ms);
  return { signal: c.signal, done: () => clearTimeout(t) };
}
function splitHist(h) {
  const parts = String(h).split(/\s{2,}/);
  return { t: parts[0] || h, d: parts[1] || "" };
}
function hm(ts) {
  const d = new Date(ts), p = (n) => String(n).padStart(2, "0");
  return p(d.getHours()) + ":" + p(d.getMinutes());
}

/* ────────────── Chế độ Demo (mô phỏng ESP32) ────────────── */
const demo = { events: [], lastMotionAt: 0, everMotion: false, mode: "auto", hold: 10 };
function resetDemo() {
  demo.events = []; demo.lastMotionAt = 0; demo.everMotion = false;
  demo.mode = "auto"; demo.hold = 10;
}
function demoStatus() {
  const now = Date.now();
  if (now - demo.lastMotionAt > 5000 && Math.random() < 0.12) {
    demo.lastMotionAt = now;
    demo.everMotion = true;
    const d = new Date(now), p = (n) => String(n).padStart(2, "0");
    demo.events.unshift({ t: now, s: p(d.getHours()) + ":" + p(d.getMinutes()) + "  " + p(d.getDate()) + "/" + (d.getMonth() + 1) });
    demo.events = demo.events.slice(0, 20);
  }
  const motion = now - demo.lastMotionAt < 1500 ? 1 : 0;
  let led;
  if (demo.mode === "on") led = 1;
  else if (demo.mode === "off") led = 0;
  else led = (motion || (demo.everMotion && now - demo.lastMotionAt < demo.hold * 1000)) ? 1 : 0;
  const todayStr = new Date().toDateString();
  const today = demo.events.filter((e) => new Date(e.t).toDateString() === todayStr).length;
  return {
    led, motion, mode: demo.mode, hold: demo.hold, today,
    last: demo.events[0] ? hm(demo.events[0].t) : "",
    history: demo.events.map((e) => e.s),
  };
}

/* ────────────── Gọi API thiết bị ────────────── */
async function getStatus() {
  if (cfg.demo) return demoStatus();
  const { signal, done } = withTimeout(4000);
  try {
    const res = await fetch((cfg.base || "") + "/api/status", { signal, cache: "no-store" });
    done();
    if (!res.ok) throw new Error("HTTP " + res.status);
    const txt = await res.text();
    return JSON.parse(txt);
  } catch (e) { done(); throw e; }
}

async function sendCmd(path) {
  if (cfg.demo) return true;
  const { signal, done } = withTimeout(4000);
  try {
    const res = await fetch((cfg.base || "") + path, { signal, cache: "no-store" });
    done();
    if (!res.ok) throw new Error("HTTP " + res.status);
    return true;
  } catch (e) { done(); throw e; }
}

/* ────────────── Vòng lặp lấy dữ liệu ────────────── */
async function poll() {
  if (polling) return;
  polling = true;
  app.tried = true;
  try {
    const s = await getStatus();
    app.esp = s;
    app.connected = true;
  } catch (e) {
    app.connected = false;
  } finally {
    polling = false;
    render();
    clearTimeout(pollTimer);
    pollTimer = setTimeout(poll, app.connected ? cfg.interval : 3000);
  }
}
function pollNow() { clearTimeout(pollTimer); poll(); }

/* ────────────── Điều khiển ────────────── */
function modeLabel(m) { return m === "auto" ? "Tự động" : m === "on" ? "Luôn bật" : "Tắt"; }

async function setMode(m) {
  const prev = app.esp.mode;
  app.esp.mode = m;
  render();
  try {
    if (cfg.demo) demo.mode = m;
    else await sendCmd("/api/mode?m=" + m);
    toast("Đã chuyển: " + modeLabel(m));
  } catch (e) {
    app.esp.mode = prev;
    render();
    toast("Không gửi được lệnh tới ESP32", true);
  }
}

async function setHold(s) {
  const prev = app.esp.hold;
  app.esp.hold = s;
  render();
  try {
    if (cfg.demo) demo.hold = s;
    else await sendCmd("/api/hold?s=" + s);
    toast("Giữ đèn " + s + " giây");
  } catch (e) {
    app.esp.hold = prev;
    render();
    toast("Không gửi được lệnh tới ESP32", true);
  }
}

/* ────────────── Kết nối ────────────── */
function openModal() {
  $("modalBase").value = cfg.base || "";
  $("modal").classList.add("show");
}
function closeModal() { $("modal").classList.remove("show"); }

async function connect(baseRaw) {
  const base = normBase(baseRaw);
  if (!base) throw new Error("empty");
  const { signal, done } = withTimeout(4500);
  let j;
  try {
    const res = await fetch(base + "/api/status", { signal, cache: "no-store" });
    done();
    if (!res.ok) throw new Error("HTTP " + res.status);
    j = await res.json();
  } catch (e) { done(); throw e; }
  cfg.base = base;
  cfg.demo = false;
  saveCfg();
  closeModal();
  app.esp = j;
  app.connected = true;
  app.tried = true;
  syncSettingsFields();
  render();
  pollNow();
  toast("Đã kết nối ESP32");
}

async function modalConnect() {
  const v = $("modalBase").value;
  if (!normBase(v)) { toast("Nhập địa chỉ IP của ESP32", true); return; }
  try {
    await connect(v);
  } catch (e) {
    toast("Không kết nối được. Kiểm tra IP và WiFi.", true);
  }
}

async function saveBase() {
  const v = $("baseInput").value;
  if (!normBase(v)) { toast("Nhập địa chỉ IP của ESP32", true); return; }
  try {
    await connect(v);
  } catch (e) {
    toast("Không kết nối được. Kiểm tra IP và WiFi.", true);
  }
}

function startDemo() {
  cfg.demo = true;
  saveCfg();
  resetDemo();
  closeModal();
  syncSettingsFields();
  app.connected = true;
  app.tried = true;
  render();
  pollNow();
  toast("Đang xem dữ liệu mẫu");
}

function toggleDemo() {
  cfg.demo = !cfg.demo;
  saveCfg();
  syncSettingsFields();
  if (cfg.demo) {
    resetDemo();
    app.connected = true;
    app.tried = true;
    closeModal();
    render();
    pollNow();
    toast("Đã bật dữ liệu mẫu");
  } else {
    app.connected = false;
    app.tried = false;
    render();
    clearTimeout(pollTimer);
    if (!cfg.base) openModal();
    else pollNow();
    toast("Đã tắt dữ liệu mẫu");
  }
}

function disconnect() {
  cfg.demo = false;
  cfg.base = null;
  saveCfg();
  app.connected = false;
  app.tried = false;
  app.esp = { led: 0, motion: 0, mode: "auto", hold: 10, today: 0, last: "", history: [] };
  clearTimeout(pollTimer);
  render();
  syncSettingsFields();
  boot();
}

function setPollInterval(v) {
  cfg.interval = parseInt(v, 10) || 1000;
  saveCfg();
}

function syncSettingsFields() {
  if (document.activeElement !== $("baseInput")) $("baseInput").value = cfg.base || "";
  $("demoToggle").className = "toggle" + (cfg.demo ? " on" : "");
  $("intervalSel").value = String(cfg.interval);
}

/* ────────────── Điều hướng tab ────────────── */
function tab(t) {
  document.querySelectorAll(".page").forEach((p) => p.classList.toggle("show", p.id === "view-" + t));
  document.querySelectorAll("nav button").forEach((b) => b.classList.toggle("act", b.dataset.tab === t));
}

/* ────────────── Toast ────────────── */
let toastTimer = null;
function toast(msg, isErr) {
  const el = $("toast");
  el.textContent = msg;
  el.className = "show" + (isErr ? " err" : "");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { el.className = isErr ? "err" : ""; }, 2200);
}

/* ────────────── Vẽ giao diện ────────────── */
function render() {
  const e = app.esp;

  // Trạng thái kết nối
  const conn = $("conn");
  if (app.connected) {
    conn.className = "pill ok";
    conn.textContent = cfg.demo ? "Dữ liệu mẫu" : "Trực tuyến";
  } else if (app.tried) {
    conn.className = "pill bad";
    conn.textContent = "Mất kết nối";
  } else {
    conn.className = "pill wait";
    conn.textContent = "Đang kết nối…";
  }

  // Hero
  const bulb = $("bulb");
  if (app.connected) {
    bulb.className = "bulb" + (e.led ? " on" : "");
    bulb.textContent = e.led ? "SÁNG" : "TẮT";
    $("h-status").textContent = e.led ? "Đèn đang sáng" : "Đèn đang tắt";
    $("h-sub").textContent = e.motion
      ? "Đang có chuyển động"
      : (e.last ? "Chuyển động gần nhất lúc " + e.last : "Chưa có chuyển động");
  } else {
    bulb.className = "bulb";
    bulb.textContent = "—";
    $("h-status").textContent = app.tried ? "Không có kết nối" : "Đang kết nối…";
    $("h-sub").textContent = app.tried ? "Mở Cài đặt để kiểm tra IP ESP32" : "—";
  }

  // Chỉ báo chuyển động trực tiếp
  const ml = $("motionLine");
  ml.classList.toggle("live", !!(app.connected && e.motion));
  $("motionText").textContent = !app.connected
    ? "Chờ dữ liệu"
    : (e.motion ? "Đang phát hiện chuyển động" : "Không có chuyển động");

  // Thống kê
  $("s-today").textContent = app.connected ? (e.today || 0) : 0;
  $("s-last").textContent = (app.connected && e.last) ? e.last : "--:--";

  // Chế độ
  ["auto", "on", "off"].forEach((m) => $("mode-" + m).classList.toggle("act", e.mode === m));

  // Thời gian giữ
  document.querySelectorAll("[data-hold]").forEach((b) => {
    b.classList.toggle("act", parseInt(b.dataset.hold, 10) === parseInt(e.hold, 10));
  });

  // Lịch sử
  const hist = app.connected ? (e.history || []) : [];
  $("hist-count").textContent = hist.length;
  const list = $("hist-list");
  if (hist.length) {
    list.innerHTML = hist.map((h) => {
      const { t, d } = splitHist(h);
      return '<div class="hist-item"><span class="dot"></span><div>' +
        '<div class="h-time">' + t + '</div>' +
        '<div class="muted small">' + (d || "Hôm nay") + '</div></div>' +
        '<div class="h-tag">Chuyển động</div></div>';
    }).join("");
  } else {
    list.innerHTML = '<div class="empty">' +
      (app.connected ? "Chưa có chuyển động nào được ghi nhận." : "Chưa kết nối tới thiết bị.") +
      '</div>';
  }

  syncSettingsFields();
}

/* ────────────── Khởi động ────────────── */
// Nếu app được phục vụ trực tiếp từ ESP32 (cùng origin) thì tự kết nối,
// không bắt người dùng nhập IP.
async function probeSameOrigin() {
  if (location.protocol !== "http:" && location.protocol !== "https:") return false;
  try {
    const { signal, done } = withTimeout(2500);
    const res = await fetch("/api/status", { signal, cache: "no-store" });
    done();
    if (!res.ok) return false;
    const j = await res.json();
    if (!("led" in j) || !("motion" in j)) return false;
    cfg.base = location.origin;
    saveCfg();
    app.esp = j;
    app.connected = true;
    app.tried = true;
    syncSettingsFields();
    render();
    pollNow();
    return true;
  } catch (e) {
    return false;
  }
}

async function boot() {
  render();
  if (cfg.demo) {
    app.connected = true;
    app.tried = true;
    render();
    poll();
    return;
  }
  if (cfg.base) {
    poll();
    return;
  }
  if (await probeSameOrigin()) return;
  openModal();
}

boot();
</script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Dang ket noi WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Mo dia chi nay tren dien thoai: http://");
  Serial.println(WiFi.localIP());

  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");  // giờ Việt Nam (UTC+7)

  server.on("/", []() { server.send_P(200, "text/html; charset=utf-8", INDEX_HTML); });
  server.on("/api/status", handleStatus);
  server.on("/api/mode", handleMode);
  server.on("/api/hold", handleHold);
  server.begin();

  delay(2000);  // thực tế nên chờ 30-60 giây cho PIR ổn định
}

void loop() {
  server.handleClient();

  int pir = digitalRead(PIR_PIN);
  if (pir == HIGH && lastPir == LOW) addEvent();  // ghi lịch sử khi bắt đầu chuyển động
  if (pir == HIGH) {
    lastMotionMs = millis();
    everMotion = true;
  }
  lastPir = pir;

  if (mode == AUTO) {
    ledOn = (pir == HIGH) || (everMotion && millis() - lastMotionMs < holdMs);
  } else {
    ledOn = (mode == ALWAYS_ON);
  }
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
}
