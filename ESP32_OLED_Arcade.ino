#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <U8g2lib.h>

// External SSD1306 128x64 OLED: SDA=GPIO27, SCL=GPIO14.
const char* AP_SSID = "ESP32-OLED-Arcade";
const char* AP_PASSWORD = "arcadeplay32";

WebServer server(80);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(
  U8G2_R0, U8X8_PIN_NONE, 14, 27  // SCL, SDA
);

enum GameMode { MENU, FLAPPY, RACE, SPACE };
GameMode currentGame = MENU;

struct Pipe { int x; int gapTop; bool scored; };
struct Obstacle { int8_t lane; int8_t y; bool active; };
struct Alien { int x; int y; bool alive; };
struct Shot { int x; int y; bool active; };

const int BIRD_X = 25;
const int BIRD_SIZE = 6;
const int PIPE_W = 11;
const int GAP_H = 25;
const int PLAY_TOP = 13;
const int GROUND_Y = 62;

Pipe pipes[2];
Obstacle obstacles[4];
Alien aliens[4];
Shot shots[5];

float birdY = 32.0f;
float birdVelocity = 0.0f;
int playerLane = 1;
int playerX = 64;
int alienDirection = 1;
int score = 0;
int bestScore = 0;
int speedValue = 0;
bool playing = false;
bool gameOver = false;
unsigned long lastFrame = 0;
unsigned long lastSpawn = 0;
unsigned long lastShot = 0;

const char PAGE[] PROGMEM = R"ARCADEHTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#101820">
<title>ESP32 OLED Arcade</title>
<style>
:root{--bg:#101820;--panel:#182631;--cyan:#37e0d0;--lime:#c9fa58;--muted:#9aafb7}
*{box-sizing:border-box}body{margin:0;min-height:100vh;padding:18px;background:radial-gradient(ellipse at 50% -20%,#25414b,#101820 60%);color:#f4f7f5;font:16px system-ui,Segoe UI,sans-serif}
.app{max-width:480px;margin:auto}.top{display:flex;justify-content:space-between;align-items:center;margin:3px 2px 14px}.brand{font-weight:900;letter-spacing:.12em}.brand b{color:var(--cyan)}.link{font-size:11px;color:var(--lime);letter-spacing:.1em}
.panel{padding:15px;background:linear-gradient(145deg,#1c2c36,#14212a);border:1px solid #324753;border-radius:18px;box-shadow:0 18px 50px #0006}.screen{background:#061014;border:1px solid #30454d;border-radius:13px;padding:16px;text-align:center;min-height:118px;display:grid;place-content:center}.screen h1{font-size:22px;margin:0 0 8px;color:var(--cyan)}.screen p{margin:0;color:#adbec2;font-size:13px;line-height:1.5}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:9px;margin:11px 0}.stat{background:#0d171d;border:1px solid #273c46;border-radius:12px;padding:10px}.label{font-size:10px;color:var(--muted);letter-spacing:.15em}.value{font:800 22px ui-monospace,monospace;margin-top:2px}
.choices{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}.controls{display:grid;grid-template-columns:1fr 1fr;gap:9px;margin-top:12px}.raceControls,.spaceControls{display:grid;grid-template-columns:1fr 1fr;gap:9px;margin-top:12px}
button{border:1px solid #47616a;border-radius:12px;padding:15px 8px;background:#223843;color:#f4f7f5;font-size:14px;font-weight:900;touch-action:manipulation;cursor:pointer}button:active{transform:scale(.97)}button.main{border:0;background:var(--lime);color:#102027}button.flap{grid-column:1/-1;background:var(--cyan);border:0;color:#102027;font-size:20px;padding:20px}button.fire{grid-column:1/-1;background:#ff8b54;color:#201108;font-size:20px;padding:20px}.back{width:100%;margin-top:10px;background:#2a414c;color:#f4f7f5;border-color:#5a7480}.hidden{display:none!important}.note{margin:13px 2px 0;text-align:center;color:#9aafb7;font-size:12px}.ssid{font:12px ui-monospace,monospace;color:#d7e4e2}
</style>
</head>
<body><main class="app">
<header class="top"><div class="brand">APEX <b>OLED ARCADE</b></div><div class="link" id="link">CONNECTING</div></header>
<section class="panel">
  <div class="screen"><h1 id="title">CHOOSE A GAME</h1><p id="hint">Choose a game below.<br>It will start on the OLED.</p></div>
  <div class="stats"><div class="stat"><div class="label">SCORE / DISTANCE</div><div class="value" id="score">0</div></div><div class="stat"><div class="label">BEST THIS SESSION</div><div class="value" id="best">0</div></div></div>
  <div id="select" class="choices"><button class="main" id="chooseFlappy">FLAPPY BIRD</button><button class="main" id="chooseRace">CAR RACING</button><button class="main" id="chooseSpace" style="grid-column:1/-1">SPACE SHOOTER</button></div>
  <button id="back" class="back hidden">← CHOOSE ANOTHER GAME</button>
  <div id="flappyControls" class="controls hidden"><button id="flappyAgain">RESTART</button><button class="flap" id="flap">TAP TO FLAP</button></div>
  <div id="raceControls" class="raceControls hidden"><button id="left">◀ LEFT</button><button id="right">RIGHT ▶</button><button class="main" id="raceAgain" style="grid-column:1/-1">RESTART RACE</button></div>
  <div id="spaceControls" class="spaceControls hidden"><button id="spaceLeft">◀ LEFT</button><button id="spaceRight">RIGHT ▶</button><button class="main" id="spaceAgain" style="grid-column:1/-1">RESTART SPACE SHOOTER</button><button class="fire" id="fire">HOLD TO FIRE</button></div>
  <p class="note">Join <span class="ssid">ESP32-OLED-Arcade</span> · Space / ↑ flaps or fires · ← / → moves</p>
</section></main>
<script>
const $=s=>document.querySelector(s);let fireTimer=null;let keyFireTimer=null;let activeGame='menu';
async function cmd(action){try{await fetch('/cmd?action='+action,{cache:'no-store'});}catch(e){$('#link').textContent='OFFLINE';}}
async function poll(){try{const r=await fetch('/state',{cache:'no-store'});const s=await r.json();activeGame=s.game;$('#link').textContent='ESP32 LINK';$('#score').textContent=s.score;$('#best').textContent=s.best;
  $('#select').classList.toggle('hidden',s.game!=='menu');$('#back').classList.toggle('hidden',s.game==='menu');$('#flappyControls').classList.toggle('hidden',s.game!=='flappy');$('#raceControls').classList.toggle('hidden',s.game!=='race');$('#spaceControls').classList.toggle('hidden',s.game!=='space');
  if(s.game==='menu'){$('#title').textContent='CHOOSE A GAME';$('#hint').innerHTML='Choose a game below.<br>It will start on the OLED.';}
  else if(s.game==='flappy'){$('#title').textContent=s.state==='over'?'FLAPPY: GAME OVER':'FLAPPY BIRD';$('#hint').textContent=s.state==='playing'?'Tap to fly through the pipe gaps.':'Tap RESTART, then flap to fly.';}
  else if(s.game==='race'){$('#title').textContent=s.state==='over'?'RACE: CRASH!':'CAR RACING';$('#hint').textContent=s.state==='playing'?'Use LEFT and RIGHT to dodge traffic.':'Tap RESTART RACE to drive.';}
  else{$('#title').textContent=s.state==='over'?'SPACE SHOOTER: GAME OVER':'SPACE SHOOTER';$('#hint').textContent=s.state==='playing'?'Move left/right and hold FIRE to hit aliens.':'Tap restart to launch the next wave.';}
 }catch(e){$('#link').textContent='OFFLINE';}}
function startFire(e){e.preventDefault();if(fireTimer===null){cmd('fire');fireTimer=setInterval(()=>cmd('fire'),220);}}
function stopFire(){if(fireTimer!==null){clearInterval(fireTimer);fireTimer=null;}}
$('#chooseFlappy').onclick=()=>cmd('flappy');$('#chooseRace').onclick=()=>cmd('race');$('#chooseSpace').onclick=()=>cmd('space');$('#back').onclick=()=>{stopFire();cmd('menu');};
$('#flap').onpointerdown=e=>{e.preventDefault();cmd('flap');};$('#flappyAgain').onclick=()=>cmd('restart');$('#left').onclick=()=>cmd('left');$('#right').onclick=()=>cmd('right');$('#raceAgain').onclick=()=>cmd('restart');
$('#spaceLeft').onclick=()=>cmd('left');$('#spaceRight').onclick=()=>cmd('right');$('#spaceAgain').onclick=()=>cmd('restart');$('#fire').onpointerdown=startFire;$('#fire').onpointerup=stopFire;$('#fire').onpointercancel=stopFire;$('#fire').onpointerleave=stopFire;
addEventListener('keydown',e=>{if(e.code==='Space'||e.code==='ArrowUp'){e.preventDefault();if(activeGame==='space'){cmd('fire');if(keyFireTimer===null)keyFireTimer=setInterval(()=>cmd('fire'),220);}else if(!e.repeat)cmd('flap');}if(e.key==='ArrowLeft'||e.key.toLowerCase()==='a'){if(!e.repeat)cmd('left');}if(e.key==='ArrowRight'||e.key.toLowerCase()==='d'){if(!e.repeat)cmd('right');}if(e.key.toLowerCase()==='m'&&!e.repeat)cmd('menu');});
addEventListener('keyup',e=>{if((e.code==='Space'||e.code==='ArrowUp')&&keyFireTimer!==null){clearInterval(keyFireTimer);keyFireTimer=null;}});
setInterval(poll,350);poll();
</script></body></html>
)ARCADEHTML";

void resetFlappy() {
  score = 0;
  birdY = 32.0f;
  birdVelocity = 0.0f;
  pipes[0] = {82, random(18, 35), false};
  pipes[1] = {143, random(18, 35), false};
  for (int i = 0; i < 4; i++) obstacles[i].active = false;
  gameOver = false;
  playing = true;
  lastFrame = millis();
}

void resetRace() {
  score = 0;
  speedValue = 40;
  playerLane = 1;
  for (int i = 0; i < 4; i++) obstacles[i].active = false;
  gameOver = false;
  playing = true;
  lastSpawn = millis();
  lastFrame = millis();
}

void resetSpace() {
  score = 0;
  playerX = 64;
  alienDirection = 1;
  for (int i = 0; i < 4; i++) {
    aliens[i] = {16 + i * 28, 18, true};
  }
  for (int i = 0; i < 5; i++) shots[i].active = false;
  gameOver = false;
  playing = true;
  lastFrame = millis();
  lastShot = 0;
}

void drawBird(int y) {
  oled.setDrawColor(1);
  oled.drawDisc(BIRD_X + 3, y + 3, 3);
  oled.drawPixel(BIRD_X + 5, y + 2);
  oled.drawPixel(BIRD_X + 6, y + 3);
  oled.drawPixel(BIRD_X + 5, y + 4);
  oled.drawPixel(BIRD_X + 2, y + 2);
  oled.drawPixel(BIRD_X + 2, y + 4);
}

void drawPipe(const Pipe& pipe) {
  oled.setDrawColor(1);
  int gapBottom = pipe.gapTop + GAP_H;
  oled.drawBox(pipe.x, PLAY_TOP, PIPE_W, pipe.gapTop - PLAY_TOP);
  oled.drawBox(pipe.x, gapBottom, PIPE_W, GROUND_Y - gapBottom);
  oled.drawBox(pipe.x - 2, pipe.gapTop - 3, PIPE_W + 4, 3);
  oled.drawBox(pipe.x - 2, gapBottom, PIPE_W + 4, 3);
}

void drawCar(int x, int y) {
  oled.setDrawColor(1);
  oled.drawRBox(x - 5, y - 7, 10, 14, 2);
  oled.setDrawColor(0);
  oled.drawBox(x - 3, y - 3, 6, 4);
  oled.setDrawColor(1);
  oled.drawBox(x - 7, y - 5, 2, 4);
  oled.drawBox(x + 5, y - 5, 2, 4);
  oled.drawBox(x - 7, y + 2, 2, 4);
  oled.drawBox(x + 5, y + 2, 2, 4);
}

void drawAlien(const Alien& alien) {
  if (!alien.alive) return;
  oled.setDrawColor(1);
  oled.drawBox(alien.x + 1, alien.y, 6, 5);
  oled.drawBox(alien.x, alien.y + 2, 8, 3);
  oled.drawPixel(alien.x + 1, alien.y + 6);
  oled.drawPixel(alien.x + 6, alien.y + 6);
  oled.setDrawColor(0);
  oled.drawPixel(alien.x + 2, alien.y + 2);
  oled.drawPixel(alien.x + 5, alien.y + 2);
  oled.setDrawColor(1);
}

void drawMenu() {
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(25, 9, "APEX ARCADE");
  oled.drawHLine(0, 12, 128);
  oled.drawFrame(2, 16, 61, 22);
  oled.drawFrame(65, 16, 61, 22);
  oled.drawFrame(2, 41, 124, 17);
  oled.setFont(u8g2_font_5x8_tf);
  oled.drawStr(10, 25, "FLAPPY");
  oled.drawStr(10, 34, "BIRD");
  oled.drawStr(73, 25, "CAR");
  oled.drawStr(73, 34, "RACING");
  oled.drawStr(31, 52, "SPACE SHOOTER");
  oled.drawStr(19, 63, "CHOOSE ON WEBPAGE");
}

void drawFlappy() {
  oled.setFont(u8g2_font_5x8_tf);
  char hud[22];
  snprintf(hud, sizeof(hud), "FLAPPY  SCORE %03d", score);
  oled.drawStr(0, 8, hud);
  oled.drawHLine(0, 11, 128);
  oled.drawHLine(0, GROUND_Y, 128);
  if (playing || gameOver) {
    drawPipe(pipes[0]);
    drawPipe(pipes[1]);
  } else {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(15, 31, "TAP RESTART ON WEB");
  }
  drawBird((int)birdY);
  if (gameOver) {
    oled.setDrawColor(0);
    oled.drawBox(30, 22, 68, 19);
    oled.setDrawColor(1);
    oled.drawFrame(30, 22, 68, 19);
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(42, 35, "GAME OVER");
  }
}

void drawRace() {
  oled.setFont(u8g2_font_5x8_tf);
  char hud[22];
  snprintf(hud, sizeof(hud), "SPD %02d DIST %04d", speedValue, score);
  oled.drawStr(0, 8, hud);
  oled.drawHLine(0, 11, 128);
  oled.drawVLine(20, 13, 49);
  oled.drawVLine(107, 13, 49);
  for (int y = 14; y < 62; y += 12) {
    oled.drawVLine(49, y, 6);
    oled.drawVLine(78, y, 6);
  }
  const int laneX[3] = {35, 64, 92};
  for (int i = 0; i < 4; i++) {
    if (obstacles[i].active) drawCar(laneX[obstacles[i].lane], obstacles[i].y);
  }
  drawCar(laneX[playerLane], 54);
  if (!playing && !gameOver) {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(22, 36, "RACE READY");
  }
  if (gameOver) {
    oled.setDrawColor(0);
    oled.drawBox(29, 22, 70, 19);
    oled.setDrawColor(1);
    oled.drawFrame(29, 22, 70, 19);
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(39, 35, "RACE OVER");
  }
}

void drawSpace() {
  oled.setFont(u8g2_font_5x8_tf);
  char hud[22];
  snprintf(hud, sizeof(hud), "SPACE  SCORE %03d", score);
  oled.drawStr(0, 8, hud);
  oled.drawHLine(0, 11, 128);

  if (!playing && !gameOver) {
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(20, 31, "SPACE READY");
  }

  for (int i = 0; i < 4; i++) drawAlien(aliens[i]);

  for (int i = 0; i < 5; i++) {
    if (shots[i].active) oled.drawVLine(shots[i].x, shots[i].y, 4);
  }

  // Simple pixel ship.
  oled.drawVLine(playerX, 51, 5);
  oled.drawBox(playerX - 3, 55, 7, 6);
  oled.drawHLine(playerX - 6, 61, 13);

  if (gameOver) {
    oled.setDrawColor(0);
    oled.drawBox(25, 22, 78, 19);
    oled.setDrawColor(1);
    oled.drawFrame(25, 22, 78, 19);
    oled.setFont(u8g2_font_6x10_tf);
    oled.drawStr(35, 35, "GAME OVER");
  }
}

void drawDisplay() {
  oled.clearBuffer();
  oled.setDrawColor(1);
  if (currentGame == MENU) drawMenu();
  else if (currentGame == FLAPPY) drawFlappy();
  else if (currentGame == RACE) drawRace();
  else drawSpace();
  oled.sendBuffer();
}

bool birdHitsPipe(const Pipe& pipe) {
  int birdLeft = BIRD_X;
  int birdRight = BIRD_X + BIRD_SIZE;
  int pipeLeft = pipe.x - 2;
  int pipeRight = pipe.x + PIPE_W + 2;
  if (birdRight < pipeLeft || birdLeft > pipeRight) return false;
  int birdTop = (int)birdY;
  int birdBottom = birdTop + BIRD_SIZE;
  int gapBottom = pipe.gapTop + GAP_H;
  return birdTop < pipe.gapTop || birdBottom > gapBottom;
}

void startSelectedGame(GameMode mode) {
  currentGame = mode;
  if (mode == FLAPPY) resetFlappy();
  else if (mode == RACE) resetRace();
  else if (mode == SPACE) resetSpace();
}

void fireShot() {
  if (!playing || currentGame != SPACE) return;
  unsigned long now = millis();
  if (now - lastShot < 180) return;
  for (int i = 0; i < 5; i++) {
    if (!shots[i].active) {
      shots[i] = {playerX, 49, true};
      lastShot = now;
      return;
    }
  }
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE);
}

void handleState() {
  const char* gameName = currentGame == MENU ? "menu" : currentGame == FLAPPY ? "flappy" : currentGame == RACE ? "race" : "space";
  const char* stateName = currentGame == MENU ? "menu" : gameOver ? "over" : playing ? "playing" : "ready";
  String json = "{\"game\":\"" + String(gameName) +
                "\",\"state\":\"" + String(stateName) +
                "\",\"score\":" + String(score) +
                ",\"best\":" + String(bestScore) + "}";
  server.send(200, "application/json", json);
}

void handleCommand() {
  String action = server.arg("action");
  if (action == "flappy") startSelectedGame(FLAPPY);
  else if (action == "race") startSelectedGame(RACE);
  else if (action == "space") startSelectedGame(SPACE);
  else if (action == "menu") {
    currentGame = MENU;
    playing = false;
    gameOver = false;
    score = 0;
    speedValue = 0;
  } else if (action == "restart" && currentGame == FLAPPY) resetFlappy();
  else if (action == "restart" && currentGame == RACE) resetRace();
  else if (action == "restart" && currentGame == SPACE) resetSpace();
  else if (action == "flap" && currentGame == FLAPPY && playing) birdVelocity = -2.0f;
  else if (action == "fire") fireShot();
  else if (action == "left" && currentGame == RACE && playing) playerLane = max(0, playerLane - 1);
  else if (action == "right" && currentGame == RACE && playing) playerLane = min(2, playerLane + 1);
  else if (action == "left" && currentGame == SPACE && playing) playerX = max(6, playerX - 8);
  else if (action == "right" && currentGame == SPACE && playing) playerX = min(122, playerX + 8);
  drawDisplay();
  server.send(200, "text/plain", "ok");
}

void updateFlappy() {
  birdVelocity += 0.12f;
  if (birdVelocity > 1.8f) birdVelocity = 1.8f;
  birdY += birdVelocity;
  for (int i = 0; i < 2; i++) {
    pipes[i].x -= 1;
    if (!pipes[i].scored && pipes[i].x + PIPE_W < BIRD_X) {
      pipes[i].scored = true;
      score++;
      if (score > bestScore) bestScore = score;
    }
    if (pipes[i].x + PIPE_W + 2 < 0) {
      int other = 1 - i;
      pipes[i].x = pipes[other].x + 61;
      pipes[i].gapTop = random(18, 35);
      pipes[i].scored = false;
    }
    if (birdHitsPipe(pipes[i])) {
      playing = false;
      gameOver = true;
    }
  }
  if (birdY < PLAY_TOP || birdY + BIRD_SIZE >= GROUND_Y) {
    playing = false;
    gameOver = true;
  }
}

void updateRace() {
  int pace = 1 + min(score / 600, 1);
  score++;
  speedValue = 25 + pace * 15;
  for (int i = 0; i < 4; i++) {
    if (!obstacles[i].active) continue;
    obstacles[i].y += pace;
    if (obstacles[i].lane == playerLane && abs((int)obstacles[i].y - 54) < 14) {
      playing = false;
      gameOver = true;
      speedValue = 0;
    }
    if (obstacles[i].y > 68) obstacles[i].active = false;
  }
  unsigned long spawnEvery = max(2000, 3300 - score);
  unsigned long now = millis();
  if (!gameOver && now - lastSpawn > spawnEvery) {
    for (int i = 0; i < 4; i++) {
      if (!obstacles[i].active) {
        obstacles[i].active = true;
        obstacles[i].lane = random(0, 3);
        obstacles[i].y = 14;
        lastSpawn = now;
        break;
      }
    }
  }
  if (score > bestScore) bestScore = score;
}

void updateSpace() {
  for (int i = 0; i < 5; i++) {
    if (!shots[i].active) continue;
    int oldY = shots[i].y;
    shots[i].y -= 4;
    if (shots[i].y < PLAY_TOP) shots[i].active = false;
    for (int a = 0; a < 4; a++) {
      if (!aliens[a].alive) continue;
      bool xHit = shots[i].x >= aliens[a].x - 1 && shots[i].x <= aliens[a].x + 8;
      bool yHit = oldY >= aliens[a].y && shots[i].y <= aliens[a].y + 6;
      if (xHit && yHit) {
        shots[i].active = false;
        aliens[a].alive = false;
        score++;
        if (score > bestScore) bestScore = score;
        break;
      }
    }
  }

  bool edge = false;
  bool anyAlive = false;
  for (int i = 0; i < 4; i++) {
    if (!aliens[i].alive) continue;
    anyAlive = true;
    if ((alienDirection > 0 && aliens[i].x >= 118) || (alienDirection < 0 && aliens[i].x <= 2)) edge = true;
  }

  if (!anyAlive) {
    score += 5;
    if (score > bestScore) bestScore = score;
    for (int i = 0; i < 4; i++) aliens[i] = {16 + i * 28, 18, true};
    alienDirection = -alienDirection;
  } else {
    if (edge) {
      alienDirection = -alienDirection;
      for (int i = 0; i < 4; i++) if (aliens[i].alive) aliens[i].y += 3;
    } else {
      for (int i = 0; i < 4; i++) if (aliens[i].alive) aliens[i].x += alienDirection;
    }
  }

  for (int i = 0; i < 4; i++) {
    if (aliens[i].alive && aliens[i].y + 6 >= 53) {
      playing = false;
      gameOver = true;
    }
  }
}

void updateGame() {
  unsigned long now = millis();
  unsigned long frameDelay = currentGame == FLAPPY ? 45 : currentGame == SPACE ? 75 : 140;
  if (now - lastFrame < frameDelay) return;
  lastFrame = now;
  if (playing && currentGame == FLAPPY) updateFlappy();
  else if (playing && currentGame == RACE) updateRace();
  else if (playing && currentGame == SPACE) updateSpace();
  drawDisplay();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(27, 14);  // SDA, SCL
  oled.setI2CAddress(0x3C << 1);
  oled.begin();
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
  server.onNotFound([]() {
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  updateGame();
}
