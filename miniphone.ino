#include <Adafruit_GFX.h>
#include <Adafruit_PCD8544.h>

Adafruit_PCD8544 display(8, 9, 10, 12, 11);

#define VRX A0
#define VRY A1
#define SW  2
#define BUZZER 3

enum GameState { MENU, SNAKE, TETRIS, SIMON, CALC };
GameState gameState = MENU;

int menuIndex = 0;
int score = 0;
unsigned long lastMenuMove = 0;
unsigned long swPressedTime = 0;

// --- ÇIKIŞ KONTROLÜ ---
void checkExit() {
  if (digitalRead(SW) == LOW) {
    if (swPressedTime == 0) swPressedTime = millis();
    if (millis() - swPressedTime > 3000) {
      tone(BUZZER, 200, 300);
      gameState = MENU;
      swPressedTime = 0;
      delay(500);
    }
  } else swPressedTime = 0;
}

void drawScore() {
  display.setCursor(62, 0);
  display.print("S:");
  display.print(score);
}

// ==================== MENU =======================
void menuLoop() {
  int y = analogRead(VRY);
  if (millis() - lastMenuMove > 200) {
    if (y < 300 && menuIndex > 0) { menuIndex--; lastMenuMove = millis(); }
    if (y > 700 && menuIndex < 3) { menuIndex++; lastMenuMove = millis(); }
  }

  if (digitalRead(SW) == LOW) {
    delay(300);
    score = 0;
    if (menuIndex == 0) startSnake();
    if (menuIndex == 1) startTetris();
    if (menuIndex == 2) startSimon();
    if (menuIndex == 3) startCalc();
  }

  display.clearDisplay();
  display.drawRect(0, 0, 84, 48, BLACK);
  display.setCursor(10, 3); display.print("MINI PHONE");
  display.setCursor(10, 15); display.print(menuIndex == 0 ? "> SNAKE" : "  SNAKE");
  display.setCursor(10, 25); display.print(menuIndex == 1 ? "> TETRIS" : "  TETRIS");
  display.setCursor(10, 35); display.print(menuIndex == 2 ? "> SIMON" : "  SIMON");
  display.setCursor(10, 45); display.print(menuIndex == 3 ? "> CALC" : "  CALC");
  display.display();
}

// ==================== SNAKE ======================
#define CELL 3
int snakeX[30], snakeY[30], snakeLen, appleX, appleY, dir, nextDir;
unsigned long snakeTimer;

void startSnake() {
  snakeLen = 4; dir = 0; nextDir = 0;
  for (int i = 0; i < snakeLen; i++) { snakeX[i] = 5 - i; snakeY[i] = 5; }
  appleX = random(0, 15); appleY = random(0, 15);
  gameState = SNAKE; snakeTimer = millis();
}

void snakeLoop() {
  checkExit();
  int x = analogRead(VRX); int y = analogRead(VRY);
  if (x > 700 && dir != 0) nextDir = 2;
  else if (x < 300 && dir != 2) nextDir = 0;
  else if (y < 300 && dir != 1) nextDir = 3;
  else if (y > 700 && dir != 3) nextDir = 1;

  if (millis() - snakeTimer > 150) {
    snakeTimer = millis(); dir = nextDir;
    for (int i = snakeLen - 1; i > 0; i--) { snakeX[i] = snakeX[i-1]; snakeY[i] = snakeY[i-1]; }
    if (dir == 0) snakeX[0]++; if (dir == 1) snakeY[0]++; if (dir == 2) snakeX[0]--; if (dir == 3) snakeY[0]--;
    if (snakeX[0] < 0 || snakeX[0] >= 20 || snakeY[0] < 0 || snakeY[0] >= 16) gameState = MENU;
    for(int i=1; i<snakeLen; i++) if(snakeX[0]==snakeX[i] && snakeY[0]==snakeY[i]) gameState = MENU;
    if (snakeX[0] == appleX && snakeY[0] == appleY) { 
      snakeLen++; score += 10; 
      appleX = random(0, 18); appleY = random(0, 14); 
      tone(BUZZER, 500, 50); 
    }
  }
  display.clearDisplay();
  drawScore();
  display.drawRect(0, 0, 61, 48, BLACK); 
  display.fillRect(appleX*CELL, appleY*CELL, CELL, CELL, BLACK);
  for (int i = 0; i < snakeLen; i++) display.fillRect(snakeX[i]*CELL, snakeY[i]*CELL, CELL, CELL, BLACK);
  display.display();
}

// ==================== TETRIS =====================
#define W 10
#define H 11
#define BS 4 
byte field[H][W];
int px, py; byte piece, rot;
unsigned long lastFall;

const byte shapes[5][4][4] = {
  {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
  {{1,1,0,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
  {{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
  {{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
  {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}
};

void startTetris() { memset(field, 0, sizeof(field)); spawnPiece(); gameState = TETRIS; }

void tetrisLoop() {
  checkExit();
  int x = analogRead(VRX); int y = analogRead(VRY);
  static unsigned long lastMove = 0;
  if(millis() - lastMove > 150) {
    if (x < 300) movePiece(1, 0); if (x > 700) movePiece(-1, 0); if (y > 700) movePiece(0, 1);
    lastMove = millis();
  }
  static bool lastSW = HIGH; bool sw = digitalRead(SW);
  if (lastSW == HIGH && sw == LOW) rotatePiece(); lastSW = sw;

  if (millis() - lastFall > 600) {
    if (!movePiece(0, 1)) { lockPiece(); clearLines(); spawnPiece(); }
    lastFall = millis();
  }
  display.clearDisplay();
  drawScore();
  display.drawRect(10, 1, (W * BS) + 2, (H * BS) + 2, BLACK);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (field[y][x]) display.fillRect(11 + x * BS, 2 + y * BS, BS - 1, BS - 1, BLACK);
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      if (getBlock(piece, rot, i, j))
        display.fillRect(11 + (px + j) * BS, 2 + (py + i) * BS, BS - 1, BS - 1, BLACK);
  display.display();
}

void spawnPiece() { piece = random(0, 5); rot = 0; px = 3; py = 0; if (collision(px, py, rot)) gameState = MENU; }
bool movePiece(int dx, int dy) { if (!collision(px + dx, py + dy, rot)) { px += dx; py += dy; return true; } return false; }
void rotatePiece() { byte nr = (rot + 1) % 4; if (!collision(px, py, nr)) rot = nr; }
bool collision(int x, int y, byte r) {
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      if (getBlock(piece, r, i, j)) {
        int fx = x + j, fy = y + i;
        if (fx < 0 || fx >= W || fy >= H) return true;
        if (fy >= 0 && field[fy][fx]) return true;
      }
  return false;
}
bool getBlock(byte p, byte r, int i, int j) {
  if (r == 0) return shapes[p][i][j]; if (r == 1) return shapes[p][3 - j][i];
  if (r == 2) return shapes[p][3 - i][3 - j]; return shapes[p][j][3 - i];
}
void lockPiece() {
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      if (getBlock(piece, rot, i, j)) { int fx = px + j, fy = py + i; if (fy >= 0) field[fy][fx] = 1; }
}
void clearLines() {
  for (int y = 0; y < H; y++) {
    bool full = true; for (int x = 0; x < W; x++) if (!field[y][x]) full = false;
    if (full) { score += 100; tone(BUZZER, 800, 80); for (int yy = y; yy > 0; yy--) for (int x = 0; x < W; x++) field[yy][x] = field[yy - 1][x]; }
  }
}

// ==================== SIMON ======================
int seq[50], seqLen, userI;
unsigned long lastIn;

void startSimon() { 
  seqLen = 0; userI = 0; score = 0;
  randomSeed(analogRead(A5));
  addStep(); 
  gameState = SIMON; 
  showSeq(); 
}

void simonLoop() {
  checkExit();
  int in = readSimon(); 
  if (in == -1) return;

  flashBox(in);
  if (in == seq[userI]) {
    userI++;
    if (userI >= seqLen) { 
      score++;
      delay(600); 
      addStep(); 
      showSeq(); 
      userI = 0; 
    }
  } else { 
    tone(BUZZER, 100, 600); 
    delay(1000); 
    gameState = MENU; 
  }
}

void addStep() { if(seqLen < 50) seq[seqLen++] = random(0, 5); }

int readSimon() {
  if (millis() - lastIn < 400) return -1;
  int x = analogRead(VRX), y = analogRead(VRY);
  if (digitalRead(SW) == LOW) return regS(4);
  if (y < 300) return regS(0);
  if (x > 700) return regS(3);
  if (y > 700) return regS(2);
  if (x < 300) return regS(1);
  return -1;
}
int regS(int v) { lastIn = millis(); return v; }

void flashBox(int d) {
  display.clearDisplay();
  drawSimonUI();
  int bx, by; getSimonPos(d, bx, by);
  display.fillRect(bx, by, 10, 10, BLACK);
  display.display();
  tone(BUZZER, 200 + d * 100, 100);
  delay(250);
}

void drawSimonUI() {
  drawScore();
  for (int i = 0; i < 5; i++) {
    int bx, by; getSimonPos(i, bx, by);
    display.drawRect(bx, by, 10, 10, BLACK);
  }
  display.display();
}

void getSimonPos(int id, int &x, int &y) {
  int cx = 30 - 5, cy = 24 - 5;
  if (id == 0) { x = cx; y = cy - 12; }
  if (id == 1) { x = cx + 12; y = cy; }
  if (id == 2) { x = cx; y = cy + 12; }
  if (id == 3) { x = cx - 12; y = cy; }
  if (id == 4) { x = cx; y = cy; }
}

void showSeq() {
  delay(200);
  for (int i = 0; i < seqLen; i++) {
    flashBox(seq[i]);
    delay(200);
  }
  display.clearDisplay();                                 
  drawSimonUI();
  display.display();
}

// ==================== CALCULATOR ==================
int calcMode = 0; // 0:first num, 1:operator, 2:second num, 3:result
long num1 = 0, num2 = 0;
char op = '+';
int cursorX = 0, cursorY = 0; // numpad pozisyonu

const char numpad[4][3] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'+','0','-'}
};

const char ops[4] = {'+','-','*','/'}; // işlemler ve =

void startCalc() {
  num1 = 0; num2 = 0; op = '+'; calcMode = 0;
  cursorX = 0; cursorY = 0;
  gameState = CALC;
}

void calcLoop() {
  checkExit();
  int x = analogRead(VRX), y = analogRead(VRY);
  static bool lastSW = HIGH;
  bool sw = digitalRead(SW);

  // joystick hareketi
  static unsigned long lastMove = 0;
  if (millis() - lastMove > 150) {
    if (y < 300 && cursorY > 0) cursorY--;
    if (y > 700 && cursorY < 3) cursorY++;
    if (x > 700) { // sola git
      if(cursorX>0) cursorX--;
    }
    if (x < 300) { // sağa git
      if(cursorX<3) cursorX++;
    }
    lastMove = millis();
  }

  // SW basınca seçilen değeri uygula
  if(lastSW==HIGH && sw==LOW){
    if(cursorX<3){ // numpad
      char val = numpad[cursorY][cursorX];
      if(val>='0' && val<='9'){
        if(calcMode==0) num1 = num1*10 + (val-'0');
        else if(calcMode==2) num2 = num2*10 + (val-'0');
      } else { op = val; if(calcMode==0) calcMode=1; else if(calcMode==1) calcMode=2; else if(calcMode==2) calcMode=3; }
    } else { // işlem sütunu
      char val = ops[cursorY];
      op = val;
      if(calcMode==0) calcMode=1; 
      else if(calcMode==1) calcMode=2; 
      else if(calcMode==2) calcMode=3; 
    }
  }
  lastSW = sw;

  // Sonuç hesaplama
  long res = 0;
  if(calcMode==3){
    switch(op){
      case '+': res=num1+num2; break;
      case '-': res=num1-num2; break;
      case '*': res=num1*num2; break;
      case '/': if(num2!=0) res=num1/num2; else res=0; break;
    }
  }

  // Ekran çizimi
  display.clearDisplay();


  display.setCursor(0,3);
  display.print(num1);
  if(calcMode>0){ display.print(" "); display.print(op); }
  if(calcMode>1){ display.print(" "); display.print(num2); }
  if(calcMode==3){ display.print(" = "); display.print(res); }

  // Numpad
  int startX = 10, startY = 15;
  for(int i=0;i<4;i++){
    for(int j=0;j<3;j++){
      int xPos = startX + j*14;
      int yPos = startY + i*8;
      if(cursorY==i && cursorX==j) display.fillRect(xPos-1,yPos-1,12,10,BLACK);
      display.setTextColor((cursorY==i && cursorX==j)?WHITE:BLACK);
      display.setCursor(xPos,yPos);
      display.print(numpad[i][j]);
      display.setTextColor(BLACK);
    }
  }

  // İşlem sütunu sağda
  for(int i=0;i<4;i++){
    int xPos = startX + 60;
    int yPos = startY + i*8;
    if(cursorY==i && cursorX==3) display.fillRect(xPos-1,yPos-1,12,10,BLACK);
    display.setTextColor((cursorY==i && cursorX==3)?WHITE:BLACK);
    display.setCursor(xPos,yPos);
    display.print(ops[i]);
    display.setTextColor(BLACK);
  }

  display.display();
}

// ==================== SETUP / LOOP ===============
void setup() {
  display.begin(); display.setContrast(70); display.clearDisplay();
  pinMode(SW, INPUT_PULLUP); pinMode(BUZZER, OUTPUT);
}

void loop() {
  if (gameState == MENU) menuLoop();
  else if (gameState == SNAKE) snakeLoop();
  else if (gameState == TETRIS) tetrisLoop();
  else if (gameState == SIMON) simonLoop();
  else if (gameState == CALC) calcLoop();
}
