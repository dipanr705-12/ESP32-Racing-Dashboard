#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <U8g2lib.h>

// External I2C OLED on ESP32 FM DevKit: SDA=GPIO27 (D4), SCL=GPIO14 (D5).
// The webpage sends controls to the game drawn on the OLED.
const char* AP_SSID = "ESP32-Race-Dash";
const char* AP_PASSWORD = "racegame32";

WebServer server(80);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, 14, 27);
bool oledReady = false;

struct Obstacle { int8_t lane; int8_t y; bool active; };
Obstacle obstacles[4];
int playerLane = 1;
int score = 0;
int speedValue = 0;
bool racing = false;
bool crashed = false;
unsigned long lastFrame = 0;
unsigned long lastSpawn = 0;
unsigned long lastOledFrame = 0;

const char PAGE[] PROGMEM = R"RACEPAGE(
<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no"><meta name="theme-color" content="#101820"><title>OLED Race Controller</title><style>
:root{--bg:#101820;--panel:#182631;--line:#314552;--cyan:#37e0d0;--lime:#c9fa58;--muted:#9aafb7}*{box-sizing:border-box}body{margin:0;min-height:100vh;padding:18px;background:radial-gradient(ellipse at 50% -20%,#25414b,#101820 60%);color:#f4f7f5;font:16px system-ui,Segoe UI,sans-serif}.app{max-width:480px;margin:auto}.top{display:flex;justify-content:space-between;align-items:center;margin:3px 2px 14px}.brand{font-weight:900;letter-spacing:.12em}.brand b{color:var(--cyan)}.link{font-size:11px;color:var(--lime);letter-spacing:.1em}.link:before{content:"";display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--lime);margin-right:7px}.panel{padding:15px;background:linear-gradient(145deg,#1c2c36,#14212a);border:1px solid #324753;border-radius:18px;box-shadow:0 18px 50px #0006}.screen{background:#061014;border:1px solid #30454d;border-radius:13px;padding:16px;text-align:center;min-height:132px;display:grid;place-content:center}.screen h1{font-size:22px;margin:0 0 8px;color:var(--cyan)}.screen p{margin:0;color:#adbec2;font-size:13px;line-height:1.5}.stats{display:grid;grid-template-columns:1fr 1fr;gap:9px;margin:11px 0}.stat{background:#0d171d;border:1px solid #273c46;border-radius:12px;padding:10px}.label{font-size:10px;color:var(--muted);letter-spacing:.15em}.value{font:800 22px ui-monospace,monospace;margin-top:2px}.controls{display:grid;grid-template-columns:1fr 1.25fr 1fr;gap:9px;margin-top:12px}button{border:1px solid #47616a;border-radius:12px;padding:15px 7px;background:#223843;color:#f4f7f5;font-size:15px;font-weight:900;touch-action:manipulation;cursor:pointer}button:active{transform:scale(.97)}button.main{border:0;background:var(--lime);color:#102027}.note{margin:13px 2px 0;text-align:center;color:#9aafb7;font-size:12px}.ssid{font:12px ui-monospace,monospace;color:#d7e4e2}
</style></head><body><main class="app"><header class="top"><div class="brand">APEX <b>OLED RACER</b></div><div class="link" id="link">CONNECTING</div></header><section class="panel"><div class="screen"><h1 id="state">READY, DRIVER?</h1><p id="hint">The race appears on the ESP32's OLED.<br>Use these webpage buttons to steer.</p></div><div class="stats"><div class="stat"><div class="label">DISTANCE</div><div class="value"><span id="score">0000</span> m</div></div><div class="stat"><div class="label">SPEED</div><div class="value"><span id="speed">000</span> km/h</div></div></div><div class="controls"><button id="left">◀ LEFT</button><button class="main" id="start">START RACE</button><button id="right">RIGHT ▶</button></div><p class="note">Connect to <span class="ssid">ESP32-Race-Dash</span> and keep this page open.</p></section></main><script>
const $=s=>document.querySelector(s);let active=false;async function cmd(move){try{await fetch('/cmd?move='+move,{cache:'no-store'})}catch(e){$('#link').textContent='OFFLINE'}}async function poll(){try{const r=await fetch('/state',{cache:'no-store'});const s=await r.json();$('#link').textContent='ESP32 LINK';$('#score').textContent=String(s.score).padStart(4,'0');$('#speed').textContent=String(s.speed).padStart(3,'0');$('#state').textContent=s.state==='racing'?'RACING':s.state==='crashed'?'CRASH!':'READY, DRIVER?';$('#hint').innerHTML=s.state==='crashed'?'You hit traffic. Tap RACE AGAIN to restart.':s.state==='racing'?'Steer here; watch the OLED for traffic.':'The race appears on the ESP32 OLED.<br>Use these webpage buttons to steer.';$('#start').textContent=s.state==='racing'?'PAUSE':s.state==='crashed'?'RACE AGAIN':'START RACE';active=true}catch(e){$('#link').textContent='OFFLINE'}}$('#left').onclick=()=>cmd('left');$('#right').onclick=()=>cmd('right');$('#start').onclick=()=>cmd('start');addEventListener('keydown',e=>{if(e.key==='ArrowLeft'||e.key.toLowerCase()==='a')cmd('left');if(e.key==='ArrowRight'||e.key.toLowerCase()==='d')cmd('right');if(e.key===' '){e.preventDefault();cmd('start')}});setInterval(poll,400);poll();
</script></body></html>
)RACEPAGE";

void drawCar(int x, int y, bool player) {
  oled.drawRBox(x - 5, y - 7, 10, 14, 2);
  oled.setDrawColor(0);
  oled.drawBox(x - 3, y - 3, 6, 4);
  oled.setDrawColor(1);
  oled.drawBox(x - 7, y - 5, 2, 4);
  oled.drawBox(x + 5, y - 5, 2, 4);
  oled.drawBox(x - 7, y + 2, 2, 4);
  oled.drawBox(x + 5, y + 2, 2, 4);
  if (player) {
    oled.drawPixel(x - 2, y + 5);
    oled.drawPixel(x + 2, y + 5);
  }
}

void drawDisplay() {
  if (!oledReady) return;
  oled.clearBuffer();
  oled.setFont(u8g2_font_5x8_tf);
  char hud[24];
  snprintf(hud, sizeof(hud), "SPD %03d  DIST %04d", speedValue, score);
  oled.drawStr(0, 8, hud);
  oled.drawHLine(0, 11, 128);
  // Road occupies the lower 52 pixels; lane markers are dashed.
  oled.drawVLine(20, 13, 51);
  oled.drawVLine(107, 13, 51);
  for (int y = 14; y < 63; y += 12) {
    oled.drawVLine(49, y, 6);
    oled.drawVLine(78, y, 6);
  }
  const int laneX[3] = {35, 64, 92};
  if (!racing && !crashed) {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(30, 34, "RACE READY");
    oled.drawStr(22, 47, "USE WEB BUTTONS");
  }
  for (int i = 0; i < 4; i++) {
    if (obstacles[i].active) drawCar(laneX[obstacles[i].lane], obstacles[i].y, false);
  }
  drawCar(laneX[playerLane], 55, true);
  if (crashed) {
    oled.setDrawColor(0);
    oled.drawBox(22, 23, 84, 20);
    oled.setDrawColor(1);
    oled.drawFrame(22, 23, 84, 20);
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(36, 36, "CRASH! RESTART");
  }
  oled.sendBuffer();
}

void handleRoot() { server.send_P(200, "text/html; charset=utf-8", PAGE); }

void handleState() {
  const char* state = crashed ? "crashed" : racing ? "racing" : "ready";
  String json = "{\"state\":\"" + String(state) + "\",\"score\":" + String(score) + ",\"speed\":" + String(speedValue) + "}";
  server.send(200, "application/json", json);
}

void handleCommand() {
  String move = server.arg("move");
  if (move == "left" && racing) playerLane = max(0, playerLane - 1);
  else if (move == "right" && racing) playerLane = min(2, playerLane + 1);
  else if (move == "start") {
    if (crashed || !racing) {
      score = 0;
      speedValue = 25;
      playerLane = 1;
      for (int i = 0; i < 4; i++) obstacles[i].active = false;
      crashed = false;
      racing = true;
      lastSpawn = millis();
    } else {
      racing = false; // start button doubles as pause
      speedValue = 0;
    }
  }
  drawDisplay();
  server.send(200, "text/plain", "ok");
}

void updateGame() {
  unsigned long now = millis();
  if (now - lastFrame < 140) return;
  lastFrame = now;
  if (racing) {
    // Easy mode: traffic moves slowly and only speeds up once after a while.
    int pace = 1 + min(score / 500, 1);
    score += 1 + pace;
    speedValue = 25 + pace * 15;
    for (int i = 0; i < 4; i++) {
      if (!obstacles[i].active) continue;
      obstacles[i].y += pace;
      if (obstacles[i].lane == playerLane && obstacles[i].y >= 53) {
        racing = false;
        crashed = true;
        speedValue = 0;
      }
      if (obstacles[i].y > 68) obstacles[i].active = false;
    }
    // Keep a generous gap between traffic cars, even later in the race.
    unsigned long spawnEvery = max(1800, 2800 - score);
    if (!crashed && now - lastSpawn > spawnEvery) {
      for (int i = 0; i < 4; i++) {
        if (!obstacles[i].active) {
          obstacles[i].active = true;
          obstacles[i].lane = random(0, 3);
          obstacles[i].y = 15;
          lastSpawn = now;
          break;
        }
      }
    }
  }
  if (now - lastOledFrame >= 140) {
    lastOledFrame = now;
    drawDisplay();
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(27, 14); // external OLED SDA, SCL
  oled.setI2CAddress(0x3C << 1);
  oled.begin();
  oledReady = true;
  randomSeed(esp_random());
  drawDisplay();

  WiFi.mode(WIFI_AP);
  bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD);
  if (apStarted) {
    Serial.print("Wi-Fi: "); Serial.println(AP_SSID);
    Serial.print("Password: "); Serial.println(AP_PASSWORD);
    Serial.print("Open http://"); Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("ERROR: Wi-Fi access point failed to start");
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/state", HTTP_GET, handleState);
  server.on("/cmd", HTTP_GET, handleCommand);
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.begin();
}

void loop() {
  server.handleClient();
  updateGame();
}
