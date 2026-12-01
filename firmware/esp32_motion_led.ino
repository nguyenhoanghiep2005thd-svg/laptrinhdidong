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
<!doctype html><html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Đèn cảm biến</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#14161a;color:#f2efe9;font-family:system-ui,Segoe UI,Roboto,sans-serif;max-width:430px;margin:auto;min-height:100vh;display:flex;flex-direction:column}
main{flex:1;padding:24px 20px;display:flex;flex-direction:column;gap:16px}
h1{margin:0;font-size:22px}
.card{background:#1e2127;border-radius:16px;padding:16px}
.muted{color:#a7adb8;font-size:13px}
.hero{text-align:center;padding:28px 16px}
.bulb{width:140px;height:140px;margin:0 auto 16px;border-radius:50%;background:#3a3f49;display:flex;align-items:center;justify-content:center;transition:.3s;font-size:14px;color:#a7adb8}
.bulb.on{background:#f5b942;box-shadow:0 0 60px #f5b94266;color:#14161a}
.seg{display:flex;gap:4px;background:#1e2127;border-radius:14px;padding:4px}
.seg button{flex:1;min-height:44px;border:0;border-radius:10px;background:transparent;color:#a7adb8;font-size:14px;font-weight:600}
.seg button.act{background:#f5b942;color:#14161a}
.row{display:flex;gap:12px}.row .card{flex:1}
.big{font-size:26px;font-weight:700;margin-top:4px}
.item{font-size:18px;font-weight:700;color:#f5b942;margin-bottom:8px}
select{background:#14161a;color:#f5b942;border:1px solid #3a3f49;border-radius:8px;padding:10px;font-size:15px}
nav{display:flex;gap:8px;border-top:1px solid #2a2e36;padding:12px 16px;position:sticky;bottom:0;background:#14161a}
nav button{flex:1;min-height:48px;border:0;border-radius:12px;background:transparent;color:#a7adb8;font-size:14px;font-weight:600}
nav button.act{background:#2a2e36;color:#f5b942}
.page{display:none;flex-direction:column;gap:16px}.page.show{display:flex}
#st{font-size:13px;color:#a7adb8}
</style></head><body>
<main>
<header style="display:flex;justify-content:space-between;align-items:center"><h1>Đèn cảm biến</h1><span id="st">Đang kết nối...</span></header>

<div id="home" class="page show">
 <section class="card hero"><div id="bulb" class="bulb">TẮT</div>
  <div id="t1" style="font-size:22px;font-weight:700">...</div>
  <div id="t2" class="muted" style="margin-top:6px"></div></section>
 <section><div class="muted" style="margin-bottom:8px">Chế độ</div>
  <div class="seg"><button id="m-auto" onclick="setMode('auto')">Tự động</button><button id="m-on" onclick="setMode('on')">Luôn bật</button><button id="m-off" onclick="setMode('off')">Tắt</button></div></section>
 <section class="row"><div class="card"><div class="muted">Hôm nay</div><div id="today" class="big">0</div><div class="muted">lần chuyển động</div></div>
  <div class="card"><div class="muted">Lần gần nhất</div><div id="last" class="big">--:--</div><div class="muted">ESP32</div></div></section>
</div>

<div id="history" class="page"><h1>Lịch sử</h1><section id="list" style="display:flex;flex-direction:column;gap:8px"></section></div>

<div id="settings" class="page"><h1>Cài đặt</h1>
 <section class="card" style="display:flex;justify-content:space-between;align-items:center;gap:12px">
  <div><div style="font-weight:600">Thời gian giữ đèn</div><div class="muted">Sáng thêm sau khi hết chuyển động</div></div>
<select id="hold" onchange="setHold(this.value)"><option value="5">5 giây</option><option value="10">10 giây</option><option value="30">30 giây</option><option value="60">60 giây</option><option value="180">3 phút</option></select></section>
</div>
</main>
<nav><button id="n-home" class="act" onclick="tab('home')">Trang chủ</button><button id="n-history" onclick="tab('history')">Lịch sử</button><button id="n-settings" onclick="tab('settings')">Cài đặt</button></nav>
<script>
const $=id=>document.getElementById(id);
function tab(t){for(const p of ['home','history','settings']){$(p).classList.toggle('show',p===t);$('n-'+p).classList.toggle('act',p===t)}}
function setMode(m){fetch('/api/mode?m='+m).then(poll)}
function setHold(v){fetch('/api/hold?s='+v).then(poll)}
async function poll(){
 try{
  const s=await (await fetch('/api/status')).json();
  $('st').textContent='ESP32 trực tuyến';
  $('bulb').className='bulb'+(s.led?' on':'');
  $('bulb').textContent=s.led?'SÁNG':'TẮT';
  $('t1').textContent=s.led?'Đèn đang sáng':'Đèn đang tắt';
  $('t2').textContent=s.motion?'Đang có chuyển động':(s.last?'Chuyển động gần nhất lúc '+s.last:'Chưa có chuyển động');
  $('today').textContent=s.today;
  $('last').textContent=s.last||'--:--';
  for(const m of ['auto','on','off'])$('m-'+m).classList.toggle('act',s.mode===m);
  if(document.activeElement!==$('hold'))$('hold').value=s.hold;
  $('list').innerHTML=s.history.length?s.history.map(h=>'<div class="card"><div class="item">'+h+'</div><div class="muted">Có chuyển động</div></div>').join(''):'<div class="card muted">Chưa có dữ liệu</div>';
 }catch(e){$('st').textContent='Mất kết nối'}
}
poll();setInterval(poll,1000);
</script></body></html>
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
