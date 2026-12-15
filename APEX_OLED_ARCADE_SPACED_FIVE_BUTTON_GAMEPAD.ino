#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <U8g2lib.h>

// ESP32 FM DevKit + SSD1306 128x64 I2C OLED
// OLED: VCC -> 3.3V, GND -> GND, SDA -> GPIO27, SCL -> GPIO14
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, 14, 27);

const char* AP_SSID = "ESP32-dipan";
const char* AP_PASSWORD = "12345678";
WebServer server(80);

enum Game { MENU, SNAKE, PONG, BREAKOUT, FLAPPY, RACE, SPACE };
Game game = MENU;

bool gameOver = false;
int score = 0;
int bestScore = 0;
unsigned long lastFrame = 0;
unsigned long frameDelay = 110;

// Snake
int sx[100], sy[100], snakeLen = 4, snakeDX = 1, snakeDY = 0;
int foodX = 80, foodY = 32;

// Pong
int pongBallX = 64, pongBallY = 32, pongDX = -2, pongDY = 1;
int pongPlayerY = 25, pongCpuY = 25;

// Breakout
int bx = 64, by = 45, bdx = 2, bdy = -2, breakoutPaddle = 54;
bool bricks[4][8];

// Flappy
int birdY = 30, birdVelocity = 0, pipeX = 110, pipeGapY = 32;
bool passedPipe = false;

// Racing
int raceLane = 1, trafficLane = 0, trafficY = -24;
int roadOffset = 0;

// Space shooter
int shipX = 64, alienX[4] = {18, 46, 74, 102}, alienY = 18;
bool alienAlive[4] = {true, true, true, true};
int bulletX = -1, bulletY = -1;
int alienDirection = 1;

const char PAGE[] PROGMEM = R"APEXPAGE(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>APEX OLED ARCADE</title>
<style>
*{box-sizing:border-box}html,body{margin:0;width:100%;min-height:100%;background:#071b27;color:#f4f7f5;font-family:system-ui,Arial;touch-action:manipulation;overscroll-behavior:none}
body{padding:0}main{width:100%;min-height:100vh;margin:0}.panel{position:relative;width:100%;min-height:100vh;background:#071b27;padding:24px;border:0;border-radius:0;overflow:hidden}
h2{text-align:center;color:#37e0d0;margin:4px 0 8px;font-size:22px}p{color:#b9c8cc;text-align:center;font-size:13px;margin:8px 0}
#status{min-height:18px}.gameGrid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:14px}
main:has(#controllerScreen:not(.hidden)) #homeTitle{display:none}
main:has(#controllerScreen:not(.hidden)) #status{position:absolute;z-index:4;top:68px;left:30%;width:40%;text-align:center;color:#b9c8cc}
button{border:0;cursor:pointer;user-select:none;-webkit-user-select:none;-webkit-tap-highlight-color:transparent;font-weight:800}
.gameBtn{min-height:54px;border-radius:13px;background:#c9fa58;color:#102027;font-size:14px;padding:10px}
.wide{grid-column:1/-1}.hidden{display:none!important}
.topbar{position:absolute;z-index:3;left:3%;right:3%;top:28px;display:flex;align-items:center;justify-content:space-between;gap:12px}
.smallBtn{background:#153642;color:#fff;border-radius:20px;padding:16px 24px;min-height:64px;font-size:18px}
#gameTitle{position:absolute;top:102px;left:50%;transform:translateX(-50%);width:min(70vw,600px);color:#15d4d1;font-weight:800;text-align:center;font-size:34px;white-space:nowrap}
.padArea{position:absolute;inset:0;display:flex;justify-content:center;align-items:center;padding:120px 0 35px;min-height:100vh}
.dpad{width:100%;min-width:0;height:min(38vh,300px);position:relative;flex:0 0 100%}
.padBtn{position:absolute;width:126px;height:110px;border-radius:28px;background:#ff8b08;color:#fff;font-size:52px;box-shadow:inset 0 -9px 0 #bd6100,0 5px 10px #03131d;display:grid;place-items:center;touch-action:none}.centerAction{left:50%;top:43%;transform:translate(-50%,-50%);border-radius:50%;font-size:37px;background:#ff9914;width:124px;height:120px;z-index:2}
.padBtn:active{filter:brightness(1.25)}
.up{left:50%;top:0;transform:translateX(-50%)}.down{left:50%;top:100%;transform:translate(-50%,-100%)}.left{left:7%;top:50%;transform:translateY(-50%)}.right{right:7%;top:50%;transform:translateY(-50%)}
.face{width:174px;height:174px;position:relative;flex:0 0 174px}
.faceBtn{position:absolute;width:62px;height:62px;border-radius:50%;background:#e58a22;color:#fff;font-size:28px;box-shadow:inset 0 -4px 0 #a95612;display:grid;place-items:center}
.triangle{left:56px;top:0}.circle{right:0;top:56px}.cross{left:56px;bottom:0}.square{left:0;top:56px}
.footer{display:none}.padArea p{display:none}
@media(max-width:700px){.panel{padding:14px}.topbar{top:14px;left:3%;right:3%}.smallBtn{padding:12px 16px;min-height:48px;font-size:15px;border-radius:16px}main:has(#controllerScreen:not(.hidden)) #status{top:58px}#gameTitle{top:82px;font-size:clamp(19px,5vw,28px);width:96vw}.padArea{padding:120px 0 15px}.dpad{height:min(38vh,300px)}.padBtn{width:clamp(68px,18vw,100px);height:clamp(64px,16vw,92px);font-size:clamp(30px,7vw,43px);border-radius:22px}.centerAction{width:clamp(68px,18vw,100px);height:clamp(68px,18vw,100px);font-size:30px;top:50%}.left,.right{top:50%}.left{left:2%;right:auto}.right{right:2%;left:auto}}
@media(max-height:500px){.topbar{top:8px}.smallBtn{min-height:42px;padding:8px 14px}main:has(#controllerScreen:not(.hidden)) #status{top:26px}#gameTitle{top:48px;font-size:clamp(18px,4vw,26px)}.padArea{padding:78px 0 8px}.dpad{height:260px}.padBtn{height:clamp(54px,16vh,78px);width:clamp(64px,12vw,94px);font-size:clamp(26px,7vh,36px)}.centerAction{height:clamp(56px,16vh,84px);width:clamp(56px,12vw,84px);font-size:30px}}
</style></head><body><main><section class="panel">
<h2 id="homeTitle">APEX OLED ARCADE</h2><p id="status">Connect to ESP32 Wi-Fi and choose a game.</p>
<div id="selectScreen"><div class="gameGrid">
<button class="gameBtn" data-game="snake">SNAKE</button><button class="gameBtn" data-game="pong">PONG</button>
<button class="gameBtn" data-game="breakout">BREAKOUT</button><button class="gameBtn" data-game="flappy">FLAPPY BIRD</button>
<button class="gameBtn" data-game="race">CAR RACING</button><button class="gameBtn" data-game="space">SPACE SHOOTER</button>
</div></div>
<div id="controllerScreen" class="hidden">
<div class="topbar"><button class="smallBtn" id="backBtn">&#8592; GAMES</button><div id="gameTitle">GAME CONTROLLER</div><button class="smallBtn" id="restartBtn">&#8635;</button></div>
<div class="padArea">
<div class="dpad" aria-label="Five-button gamepad">
<button class="padBtn up" data-cmd="up" aria-label="Up">&#9650;</button>
<button class="padBtn down" data-cmd="down" aria-label="Down">&#9660;</button>
<button class="padBtn left" data-cmd="left" aria-label="Left">&#9664;</button>
<button class="padBtn right" data-cmd="right" aria-label="Right">&#9654;</button>
<button class="padBtn centerAction" data-cmd="action" aria-label="Fire and OK">&#9679;</button>
</div></div>
<div class="footer"><button class="smallBtn" id="menuBtn">MAIN MENU</button></div>
</div>
</section></main>
<script>
const selectScreen=document.getElementById('selectScreen');
const controllerScreen=document.getElementById('controllerScreen');
const statusText=document.getElementById('status');
const title=document.getElementById('gameTitle');
const names={snake:'SNAKE',pong:'PONG',breakout:'BREAKOUT',flappy:'FLAPPY BIRD',race:'CAR RACING',space:'SPACE SHOOTER'};
let currentGame='';
async function sendCommand(action){try{const r=await fetch('/cmd?action='+encodeURIComponent(action),{cache:'no-store'});if(!r.ok)throw Error('HTTP');statusText.textContent='Controller connected';}catch(e){statusText.textContent='Connection lost — reconnect to ESP32 Wi-Fi';}}
function openController(game){currentGame=game;title.textContent=names[game]+' CONTROLLER';selectScreen.classList.add('hidden');controllerScreen.classList.remove('hidden');sendCommand(game);}
document.querySelectorAll('[data-game]').forEach(b=>b.addEventListener('click',()=>openController(b.dataset.game)));
document.getElementById('backBtn').addEventListener('click',()=>{sendCommand('menu');controllerScreen.classList.add('hidden');selectScreen.classList.remove('hidden');});
document.getElementById('menuBtn').addEventListener('click',()=>{sendCommand('menu');controllerScreen.classList.add('hidden');selectScreen.classList.remove('hidden');});
document.getElementById('restartBtn').addEventListener('click',()=>sendCommand('restart'));
// Each press sends one command, even when the button is held.
function stopHold(){}
document.querySelectorAll('[data-cmd]').forEach(b=>{
 const action=b.dataset.cmd;
 b.addEventListener('pointerdown',e=>{e.preventDefault();sendCommand(action);});
 ['pointerup','pointerleave','pointercancel','contextmenu'].forEach(ev=>b.addEventListener(ev,e=>{if(ev==='contextmenu')e.preventDefault();stopHold();}));
});
const keyMap={ArrowLeft:'left',ArrowRight:'right',ArrowUp:'up',ArrowDown:'down',Space:'action'};
addEventListener('keydown',e=>{if(!controllerScreen.classList.contains('hidden')&&keyMap[e.code]){e.preventDefault();if(!e.repeat)sendCommand(keyMap[e.code]);}});
addEventListener('keyup',e=>{if(keyMap[e.code])stopHold();});
</script></body></html>
)APEXPAGE";

void handleRoot();
void handleCommand();
void resetGame();
void updateGame();
void showMenu();
void drawHud();
void endGame();
void startGame(Game selected);

void drawHud() {
  char text[28];
  oled.setFont(u8g2_font_5x8_tf);
  snprintf(text, sizeof(text), "SCORE %03d BEST %03d", score, bestScore);
  oled.drawStr(0, 8, text);
  oled.drawHLine(0, 11, 128);
}

void showMenu() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(34, 9, "APEX ARCADE");
  oled.drawHLine(0, 12, 128);
  const char* names[6] = {"SNAKE", "PONG", "BREAKOUT", "FLAPPY BIRD", "CAR RACING", "SPACE SHOOTER"};
  for (int i = 0; i < 6; i++) {
    int x = (i % 2) * 64 + 2;
    int y = 25 + (i / 2) * 13;
    oled.drawFrame(x, y - 9, 61, 12);
    oled.drawStr(x + 3, y, names[i]);
  }
  oled.setFont(u8g2_font_5x8_tf);
  oled.drawStr(14, 63, "SELECT GAME ON PHONE WEBPAGE");
  oled.sendBuffer();
}

void startGame(Game selected) {
  game = selected;
  resetGame();
}

void resetGame() {
  score = 0;
  gameOver = false;
  lastFrame = 0;
  switch (game) {
    case SNAKE:
      snakeLen = 4; snakeDX = 1; snakeDY = 0;
      for (int i = 0; i < snakeLen; i++) { sx[i] = 40 - i * 5; sy[i] = 30; }
      foodX = random(2, 24) * 5; foodY = random(3, 12) * 5;
      frameDelay = 130;
      break;
    case PONG:
      pongBallX = 64; pongBallY = 32; pongDX = -2; pongDY = 1;
      pongPlayerY = 25; pongCpuY = 25; frameDelay = 35;
      break;
    case BREAKOUT:
      bx = 64; by = 45; bdx = 2; bdy = -2; breakoutPaddle = 54;
      for (int r = 0; r < 4; r++) for (int c = 0; c < 8; c++) bricks[r][c] = true;
      frameDelay = 35;
      break;
    case FLAPPY:
      birdY = 32; birdVelocity = 0; pipeX = 110; pipeGapY = random(25, 43);
      passedPipe = false; frameDelay = 55;
      break;
    case RACE:
      raceLane = 1; trafficLane = random(0, 3); trafficY = -24; roadOffset = 0;
      frameDelay = 55;
      break;
    case SPACE:
      shipX = 64; alienY = 18; bulletX = -1; bulletY = -1; alienDirection = 1;
      for (int i = 0; i < 4; i++) { alienX[i] = 18 + i * 28; alienAlive[i] = true; }
      frameDelay = 45;
      break;
    default: break;
  }
}

void endGame() {
  gameOver = true;
  if (score > bestScore) bestScore = score;
}

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleCommand() {
  String action = server.arg("action");
  if (action == "snake") startGame(SNAKE);
  else if (action == "pong") startGame(PONG);
  else if (action == "breakout") startGame(BREAKOUT);
  else if (action == "flappy") startGame(FLAPPY);
  else if (action == "race") startGame(RACE);
  else if (action == "space") startGame(SPACE);
  else if (action == "menu") { game = MENU; gameOver = false; showMenu(); }
  else if (action == "restart") { if (game != MENU) resetGame(); }
  else if (!gameOver) {
    if (game == SNAKE) {
      if (action == "left" && snakeDX != 1) { snakeDX = -1; snakeDY = 0; }
      if (action == "right" && snakeDX != -1) { snakeDX = 1; snakeDY = 0; }
      if (action == "up" && snakeDY != 1) { snakeDX = 0; snakeDY = -1; }
      if (action == "down" && snakeDY != -1) { snakeDX = 0; snakeDY = 1; }
    } else if (game == PONG) {
      if (action == "up") pongPlayerY -= 7;
      if (action == "down") pongPlayerY += 7;
    } else if (game == BREAKOUT) {
      if (action == "left") breakoutPaddle -= 9;
      if (action == "right") breakoutPaddle += 9;
    } else if (game == FLAPPY && (action == "up" || action == "action")) {
      birdVelocity = -4;
    } else if (game == RACE) {
      if (action == "left") raceLane = max(0, raceLane - 1);
      if (action == "right") raceLane = min(2, raceLane + 1);
    } else if (game == SPACE) {
      if (action == "left") shipX = max(5, shipX - 8);
      if (action == "right") shipX = min(123, shipX + 8);
      if (action == "action" && bulletY < 0) { bulletX = shipX; bulletY = 49; }
    }
  }
  server.send(200, "text/plain", "OK");
}

void drawGameOver() {
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawBox(22, 22, 84, 25);
  oled.setDrawColor(0);
  oled.drawStr(34, 33, "GAME OVER");
  char s[18]; snprintf(s, sizeof(s), "SCORE %d", score);
  oled.drawStr(40, 43, s);
  oled.setDrawColor(1);
  oled.setFont(u8g2_font_5x8_tf);
  oled.drawStr(10, 62, "RESTART OR MAIN MENU ON PHONE");
}

void updateSnake() {
  for (int i = snakeLen - 1; i > 0; i--) { sx[i] = sx[i-1]; sy[i] = sy[i-1]; }
  sx[0] += snakeDX * 5; sy[0] += snakeDY * 5;
  if (sx[0] < 0 || sx[0] > 123 || sy[0] < 12 || sy[0] > 59) { endGame(); return; }
  for (int i = 1; i < snakeLen; i++) if (sx[0] == sx[i] && sy[0] == sy[i]) { endGame(); return; }
  if (abs(sx[0] - foodX) < 5 && abs(sy[0] - foodY) < 5) {
    if (snakeLen < 99) snakeLen++;
    score += 10; foodX = random(0, 25) * 5; foodY = random(3, 12) * 5;
  }
  oled.drawBox(foodX, foodY, 4, 4);
  for (int i = 0; i < snakeLen; i++) oled.drawBox(sx[i], sy[i], 4, 4);
}

void updatePong() {
  pongPlayerY = constrain(pongPlayerY, 13, 48);
  pongBallX += pongDX; pongBallY += pongDY;
  if (pongBallY < 14 || pongBallY > 61) pongDY = -pongDY;
  if (pongBallX < 9 && pongBallY >= pongPlayerY - 3 && pongBallY <= pongPlayerY + 15) { pongDX = abs(pongDX); score++; }
  if (pongBallX > 119 && pongBallY >= pongCpuY - 3 && pongBallY <= pongCpuY + 15) pongDX = -abs(pongDX);
  if (pongCpuY + 7 < pongBallY) pongCpuY += 1;
  if (pongCpuY + 7 > pongBallY) pongCpuY -= 1;
  if (pongBallX < 0 || pongBallX > 128) endGame();
  oled.drawFrame(2, pongPlayerY, 4, 15);
  oled.drawFrame(122, pongCpuY, 4, 15);
  oled.drawDisc(pongBallX, pongBallY, 2);
}

void updateBreakout() {
  bx += bdx; by += bdy;
  if (bx < 2 || bx > 125) bdx = -bdx;
  if (by < 14) bdy = abs(bdy);
  if (by > 55 && bx >= breakoutPaddle && bx <= breakoutPaddle + 20) { bdy = -abs(bdy); score++; }
  if (by > 63) { endGame(); return; }
  bool any = false;
  for (int r = 0; r < 4; r++) for (int c = 0; c < 8; c++) {
    if (bricks[r][c]) {
      any = true;
      int x = c * 16, y = 14 + r * 7;
      oled.drawFrame(x + 1, y, 14, 6);
      if (bx >= x && bx <= x + 16 && by >= y && by <= y + 7) {
        bricks[r][c] = false; bdy = -bdy; score += 5;
      }
    }
  }
  if (!any) { endGame(); return; }
  breakoutPaddle = constrain(breakoutPaddle, 0, 108);
  oled.drawBox(breakoutPaddle, 58, 20, 3);
  oled.drawDisc(bx, by, 2);
}

void updateFlappy() {
  // Gentler gravity and a wider gap make the game playable on a small OLED.
  birdVelocity = min(4, birdVelocity + 1);
  birdY += birdVelocity;
  pipeX -= 2;

  if (pipeX < -8) {
    pipeX = 128;
    pipeGapY = random(25, 43);
    passedPipe = false;
  }

  // Check collision for the full time the pipe overlaps the bird, not just its left edge.
  bool pipeOverBird = (pipeX < 23 && pipeX + 8 > 17);
  if (pipeOverBird && (birdY < pipeGapY - 13 || birdY > pipeGapY + 13)) {
    endGame();
    return;
  }

  // Award one point only after the pipe has completely passed the bird.
  if (!passedPipe && pipeX + 8 < 20) {
    score++;
    passedPipe = true;
  }

  if (birdY < 15 || birdY > 61) { endGame(); return; }
  oled.drawDisc(20, birdY, 3);
  int topHeight = pipeGapY - 13 - 12;
  int bottomY = pipeGapY + 13;
  oled.drawBox(pipeX, 12, 8, topHeight);
  oled.drawBox(pipeX, bottomY, 8, 64 - bottomY);
}

// Draw a clearly recognizable top-down racing car inside the narrow OLED track.
void drawRaceCar(int x, int y, bool player) {
  // Body and bumpers
  oled.drawRBox(x, y, 16, 21, 3);
  oled.drawHLine(x + 3, y + 1, 10);
  oled.drawHLine(x + 3, y + 19, 10);
  // Windscreen and rear window
  oled.drawRFrame(x + 3, y + 4, 10, 5, 1);
  oled.drawRFrame(x + 3, y + 12, 10, 4, 1);
  // Wheels
  oled.setDrawColor(0);
  oled.drawBox(x - 1, y + 4, 3, 5);
  oled.drawBox(x + 14, y + 4, 3, 5);
  oled.drawBox(x - 1, y + 13, 3, 5);
  oled.drawBox(x + 14, y + 13, 3, 5);
  // Headlights for player; tail lamps for traffic
  oled.setDrawColor(1);
  if (player) {
    oled.drawPixel(x + 4, y + 2);
    oled.drawPixel(x + 11, y + 2);
  } else {
    oled.drawPixel(x + 4, y + 18);
    oled.drawPixel(x + 11, y + 18);
  }
}

void updateRace() {
  // Three wide, evenly spaced lanes with visible road shoulders.
  const int laneCenter[3] = {39, 64, 89};
  const int carW = 16, carH = 21;
  const int playerY = 41;

  trafficY += 2;
  roadOffset = (roadOffset + 2) % 12;

  // Road surface, edge lines and shoulders
  oled.drawVLine(20, 13, 51);
  oled.drawVLine(22, 13, 51);
  oled.drawVLine(105, 13, 51);
  oled.drawVLine(107, 13, 51);
  // Dashed lane dividers
  for (int y = 14 + roadOffset; y < 64; y += 12) {
    oled.drawVLine(51, y, 6);
    oled.drawVLine(77, y, 6);
  }

  int playerX = laneCenter[raceLane] - carW / 2;
  int enemyX = laneCenter[trafficLane] - carW / 2;

  // Respawn traffic only after it has fully left the screen.
  if (trafficY > 64) {
    trafficY = -carH;
    trafficLane = random(0, 3);
    score++;
  }

  drawRaceCar(playerX, playerY, true);
  drawRaceCar(enemyX, trafficY, false);

  // Accurate rectangle collision check using the visible car dimensions.
  bool xOverlap = playerX < enemyX + carW && playerX + carW > enemyX;
  bool yOverlap = playerY < trafficY + carH && playerY + carH > trafficY;
  if (xOverlap && yOverlap) endGame();
}

void updateSpace() {
  if (bulletY >= 0) {
    bulletY -= 4;
    oled.drawVLine(bulletX, bulletY, 5);
    if (bulletY < 13) bulletY = -1;
  }
  alienX[0] += alienDirection; alienX[1] += alienDirection;
  alienX[2] += alienDirection; alienX[3] += alienDirection;
  if (alienX[0] < 5 || alienX[3] > 122) { alienDirection = -alienDirection; alienY += 4; }
  for (int i = 0; i < 4; i++) {
    if (alienAlive[i]) {
      oled.drawFrame(alienX[i] - 5, alienY, 10, 7);
      if (bulletY >= 0 && abs(bulletX - alienX[i]) < 7 && abs(bulletY - alienY) < 8) {
        alienAlive[i] = false; bulletY = -1; score += 10;
      }
      if (alienY > 48) endGame();
    }
  }
  bool remaining = false;
  for (int i = 0; i < 4; i++) if (alienAlive[i]) remaining = true;
  if (!remaining) {
    alienY = 18; alienDirection = 1;
    for (int i = 0; i < 4; i++) { alienX[i] = 18 + i * 28; alienAlive[i] = true; }
  }
  oled.drawTriangle(shipX, 48, shipX - 6, 60, shipX + 6, 60);
}

void updateGame() {
  if (game == MENU) return;
  if (millis() - lastFrame < frameDelay) return;
  lastFrame = millis();
  oled.clearBuffer();
  drawHud();
  if (!gameOver) {
    switch (game) {
      case SNAKE: updateSnake(); break;
      case PONG: updatePong(); break;
      case BREAKOUT: updateBreakout(); break;
      case FLAPPY: updateFlappy(); break;
      case RACE: updateRace(); break;
      case SPACE: updateSpace(); break;
      default: break;
    }
  }
  if (gameOver) drawGameOver();
  oled.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(27, 14);
  oled.begin();
  oled.setContrast(255);
  randomSeed(esp_random());
  showMenu();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.print("Wi-Fi AP started. Connect to: ");
  Serial.println(AP_SSID);
  Serial.print("Open webpage: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCommand);
  server.begin();
  Serial.println("Web server started");
}

void loop() {
  server.handleClient();
  updateGame();
}
