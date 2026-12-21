// display.h：OLED 畫面（主畫面、統計畫面、警告）＋右側「兩張疊牌」刷牌圖示
#pragma once
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool statsView = false;   // false = 主畫面，true = 統計畫面
bool showHint = true;     // 模式二要不要顯示爆牌機率＋建議（STATS 長按切換）

// 選單（邏輯在 menu.h，這裡只負責畫）
enum MenuItem { MI_MODE, MI_SHUFFLE, MI_RESET, MI_SOUND, MI_COUNT };
bool menuOpen = false;
int menuIdx = 0;
bool menuConfirm = false; // 正在問「確定嗎？YES/NO」
bool dirty = true;        // 需要重畫

// 警告訊息（顯示 WARN_SHOW_MS）
const char* warnTitle = nullptr;
const char* warnText = "";
unsigned long warnUntil = 0;

void warn(const char* title, const char* text) {
  warnTitle = title;
  warnText = text;
  warnUntil = millis() + WARN_SHOW_MS;
  beepWarn();
  dirty = true;
  Serial.printf("!! %s：%s\n", title, text);
}

// ---------- 刷牌圖示：每刷一張就順時針轉 90°（連刷同一張也看得出有讀到） ----------
const int ICON_X = 117, ICON_Y = 41;
const int SPIN_FRAMES = 8;
const unsigned long SPIN_FRAME_MS = 25;
float iconAngle = 0;      // 轉完後停的角度
float spinFrom = 0;
int spinFrame = SPIN_FRAMES;   // = SPIN_FRAMES 表示沒在轉
unsigned long spinAt = 0;

void iconSpin() {
  spinFrom = iconAngle >= 360 ? iconAngle - 360 : iconAngle;  // 上一次沒轉完也直接從終點接著轉
  iconAngle = spinFrom + 90;
  spinFrame = 0;
  spinAt = millis();
  dirty = true;
}

// 畫一張旋轉過的牌（cx,cy 為圖示中心，ox,oy 為這張牌相對中心的位移）
void drawMiniCard(float cx, float cy, float ox, float oy, float deg) {
  const float w = 4, h = 5.5;  // 半寬、半高（整張 8×11）
  float r = deg * PI / 180.0, c = cos(r), s = sin(r);
  float lx[4] = { ox - w, ox + w, ox + w, ox - w };
  float ly[4] = { oy - h, oy - h, oy + h, oy + h };
  float px[4], py[4];
  for (int i = 0; i < 4; i++) {
    px[i] = cx + lx[i] * c - ly[i] * s;
    py[i] = cy + lx[i] * s + ly[i] * c;
  }
  // 先塗黑（蓋住後面那張），再畫白框
  display.fillTriangle(px[0], py[0], px[1], py[1], px[2], py[2], SSD1306_BLACK);
  display.fillTriangle(px[0], py[0], px[2], py[2], px[3], py[3], SSD1306_BLACK);
  for (int i = 0; i < 4; i++) {
    int j = (i + 1) % 4;
    display.drawLine(px[i], py[i], px[j], py[j], SSD1306_WHITE);
  }
}

void drawIcon() {
  float deg = (spinFrame < SPIN_FRAMES) ? spinFrom + 90.0 * spinFrame / SPIN_FRAMES : iconAngle;
  drawMiniCard(ICON_X, ICON_Y, -2, -2, deg);  // 後面那張
  drawMiniCard(ICON_X, ICON_Y, 2, 2, deg);    // 前面那張
}

// ---------- 畫面元件 ----------
// 一手牌：每張 3 格（點數＋花色＋空格），最多放 4 張；超過時前面放 ".." 只留最後 3 張
void oledHand(int y, const char* label, const int* cards, int n, bool hideHole, bool showTotal) {
  display.setCursor(0, y);
  display.print(label);
  int start = 0;
  if (n > 4) { start = n - 3; display.print(".."); }
  for (int i = start; i < n; i++) {
    if (hideHole && i == 1) { display.print("?? "); continue; }
    display.write(RANK_CHAR[rankOf(cards[i])]);
    display.write(SUIT_CP437[suitOf(cards[i])]);
    display.print(' ');
  }
  if (showTotal && n > 0) {
    display.setCursor(104, y);
    display.print('=');
    display.print(handValue(cards, n, nullptr));
  }
}

// 標題列：左邊文字，右上角局數流水號 #N（覆蓋視窗如 MENU、STATS 不顯示流水號）
void oledHeader(const char* text, bool showRound = true) {
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(2, 1);
  display.print(text);
  if (showRound) {
    char no[8];
    snprintf(no, sizeof(no), "#%d", roundNumber());
    display.setCursor(127 - 6 * strlen(no), 1);
    display.print(no);
  }
  display.setTextColor(SSD1306_WHITE);
}

// 文字水平置中（size = 字體倍率，每個字 6×size 寬）
void printCenter(int y, const char* text, int size = 1) {
  display.setTextSize(size);
  display.setCursor((128 - (int)strlen(text) * 6 * size) / 2, y);
  display.print(text);
  display.setTextSize(1);
}

// 底部按鈕提示：四格對齊實體按鈕（由左到右 YES、NO、STATS、MENU），0 = 不顯示
const char SYM_OK = (char)0xFB;    // √
const char SYM_BACK = 27;          // ←
const char SYM_NEXT = 25;          // ↓
void oledFooter(char yes, char no, char stats, char menu) {
  display.drawLine(0, 52, 127, 52, SSD1306_WHITE);
  char syms[4] = { yes, no, stats, menu };
  for (int i = 0; i < 4; i++) {
    if (!syms[i]) continue;
    display.setCursor(32 * i + 13, 55);
    display.write(syms[i]);
  }
  for (int i = 1; i < 4; i++) display.drawLine(32 * i, 54, 32 * i, 63, SSD1306_WHITE);  // 分隔線
}

void oledCount(int y) {
  display.setCursor(0, y);
  display.printf("RC %+d  TC %+.1f", runningCount(), trueCount());
}

// DEALING 後面的動態點點：. → .. → ... → (空) 循環
const unsigned long DOT_MS = 400;
const char* DOTS[4] = { "", ".", "..", "..." };
int dealDots() { return (millis() / DOT_MS) % 4; }

void drawMain() {
  char head[24];
  snprintf(head, sizeof(head), "M%d %s%s", mode, PHASE_TXT[phase], phase == PH_DEALING ? DOTS[dealDots()] : "");
  oledHeader(head);

  if (phase == PH_WAIT) {
    display.setCursor(4, 20);
    display.print(mode == 1 ? "Mode 1: Dealer view" : "Mode 2: Player view");
    display.setCursor(4, 34);
    display.print("Deal a card to start");
    if (mode == 2) oledCount(46);
  } else if (phase == PH_RESULT) {
    oledHand(12, "P: ", pCards, pN, false, true);
    oledHand(22, "D: ", dCards, dN, false, true);
    display.setTextSize(2);
    display.setCursor(0, 33);
    display.print(outcome == OUT_WIN ? "WIN" : outcome == OUT_BJ_WIN ? "BJ WIN" : outcome == OUT_LOSE ? "LOSE" : "PUSH");
    display.setTextSize(1);
    display.setCursor(0, 55);
    display.print(reason);
  } else {
    oledHand(12, "P: ", pCards, pN, false, true);
    oledHand(22, "D: ", dCards, dN, !holeShown, holeShown);
    if (mode == 2) {
      oledCount(34);
      if (phase == PH_PLAYER && showHint) {
        display.setCursor(0, 44);
        display.printf("Bust%d%% Adv:%s", bustPercent(), advice());
      }
    } else if (phase == PH_PLAYER) {
      display.setCursor(0, 38);
      display.print("Hit or STAND");
    } else if (phase == PH_DEALER) {
      display.setCursor(0, 38);
      display.print("Dealer to 17");
    }
  }
  if (phase != PH_RESULT) {
    display.setCursor(0, 55);
    display.printf("Cards left: %d", cardsLeft());
  }
  if (phase != PH_WAIT) drawIcon();
}

void drawStats() {
  oledHeader("< STATS", false);
  int seen[10] = { 0 };  // A,2..9,T
  for (int i = 0; i < 52; i++) if (visible(i)) seen[pointOf(i) - 1]++;
  const char* lbl = "A23456789T";
  for (int k = 0; k < 10; k++) {
    display.setCursor((k % 5) * 25, 14 + (k / 5) * 10);
    display.printf("%c:%d", lbl[k], seen[k]);
  }
  display.drawLine(0, 36, 127, 36, SSD1306_WHITE);
  display.setCursor(0, 42);
  display.printf("W %d  L %d  Push %d", totalWins(), totalLosses(), totalPushes());
  display.setCursor(0, 55);
  display.printf("Cards left: %d", cardsLeft());
}

void drawMenu() {
  oledHeader("< MENU", false);
  if (menuConfirm) {
    // 確認頁：外框＋置中文字
    display.drawRect(2, 12, 124, 38, SSD1306_WHITE);
    printCenter(17, menuIdx == MI_SHUFFLE ? "Shuffle?" : "Reset?", 2);
    printCenter(37, menuIdx == MI_SHUFFLE ? "Clear deck record" : "Clear stats & #");
    oledFooter(SYM_OK, SYM_BACK, 0, 0);
    return;
  }
  for (int i = 0; i < MI_COUNT; i++) {
    int y = 13 + i * 9;
    if (i == menuIdx) {
      display.fillRect(0, y - 1, 128, 9, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    }
    display.setCursor(2, y);
    display.print(i == menuIdx ? ">" : " ");
    switch (i) {
      case MI_MODE: display.printf("Mode: %d", mode); break;
      case MI_SHUFFLE: display.print("Shuffle deck"); break;
      case MI_RESET: display.print("Reset all"); break;
      case MI_SOUND: display.printf("Sound: %s", soundOn ? "ON" : "OFF"); break;
    }
    display.setTextColor(SSD1306_WHITE);
  }
  oledFooter(SYM_OK, 'x', 0, SYM_NEXT);
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (warnTitle) {
    oledHeader("! WARNING");
    display.setTextSize(2);
    display.setCursor(4, 20);
    display.print(warnTitle);
    display.setTextSize(1);
    display.setCursor(4, 46);
    display.print(warnText);
  } else if (menuOpen) {
    drawMenu();
  } else if (statsView) {
    drawStats();
  } else {
    drawMain();
  }
  display.display();
}

void displayBegin() {
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) Serial.println("OLED 找不到，請檢查接線");
  Wire.setClock(400000);  // I2C 加速，圖示轉起來比較順
  display.cp437(true);
}

// loop() 一直呼叫：處理警告到期、圖示動畫、需要時重畫
void displayUpdate() {
  unsigned long now = millis();
  if (warnTitle && (long)(now - warnUntil) >= 0) { warnTitle = nullptr; dirty = true; }
  if (spinFrame < SPIN_FRAMES && now - spinAt >= SPIN_FRAME_MS) {
    spinFrame++;
    spinAt = now;
    dirty = true;
  }
  static int lastDots = -1;
  if (phase == PH_DEALING && !statsView && !menuOpen && !warnTitle && dealDots() != lastDots) {
    lastDots = dealDots();
    dirty = true;
  }
  static unsigned long lastDraw = 0;
  if (dirty && now - lastDraw >= 20) {
    dirty = false;
    lastDraw = now;
    drawScreen();
  }
}
