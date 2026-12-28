// display.h：OLED 畫面（主畫面、統計畫面、選單、警告）
#pragma once
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool statsView = false;   // false = 主畫面，true = 統計畫面
bool showHint = true;     // 提示模式要不要顯示爆牌機率＋建議（STATS 長按切換）

// 選單（邏輯在 menu.h，這裡只負責畫）
enum MenuItem { MI_MODE, MI_SHUFFLE, MI_SOUND, MI_WIFI, MI_RESET, MI_COUNT };
bool menuOpen = false;
int menuIdx = 0;
bool menuConfirm = false; // 正在問「確定嗎？YES/NO」；Wi-Fi 則是打開網址頁
bool dirty = true;        // 需要重畫

// 現在在哪一頁（切換的邏輯在 screens.h）
enum Screen { SC_TITLE, SC_SELECT, SC_CONNECT, SC_GAME };
Screen screen = SC_TITLE;
bool pickOnline = true;    // 選擇頁：線上／離線
bool askReconnect = false; // 正在問「要不要重新連 Wi-Fi」

// 警告訊息（顯示 WARN_SHOW_MS）
const char* warnTitle = nullptr;
const char* warnText = "";
unsigned long warnUntil = 0;

void warn(const char* title, const char* text) {
  warnTitle = title;
  warnText = text;
  warnUntil = millis() + WARN_SHOW_MS;
  beepWarn();
  ledError();
  dirty = true;
  Serial.printf("!! %s：%s%s\n", title, text, readInfo);
  readInfo[0] = 0;
}

// ---------- 畫面元件 ----------
// 一手牌：每張 3 格（點數＋花色＋空格），最多放 5 張；超過時前面放 ".." 只留最後 3 張
void oledHand(int y, const char* label, const int* cards, int n, bool hideHole, bool showTotal) {
  display.setCursor(0, y);
  display.print(label);
  int start = 0;
  if (n > 5) { start = n - 3; display.print(".."); }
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
const char SYM_OK = 1;             // 打勾（自己畫，CP437 的 √ 像根號）
const char SYM_CLOSE = 2;          // 叉叉（自己畫，跟打勾一樣大）
const char SYM_BACK = 27;          // ←
const char SYM_DOWN = 25;          // ↓
const char SYM_UP = 24;            // ↑
void oledFooter(char yes, char no, char stats, char menu) {
  display.drawLine(0, 52, 127, 52, SSD1306_WHITE);
  char syms[4] = { yes, no, stats, menu };
  for (int i = 0; i < 4; i++) {
    if (!syms[i]) continue;
    if (syms[i] == SYM_OK) {
      int x = 32 * i + 12, y = 58;     // 打勾，兩條線疊兩次比較粗
      for (int t = 0; t < 2; t++) {
        display.drawLine(x, y + t, x + 2, y + 2 + t, SSD1306_WHITE);
        display.drawLine(x + 2, y + 2 + t, x + 7, y - 3 + t, SSD1306_WHITE);
      }
      continue;
    }
    if (syms[i] == SYM_CLOSE) {
      int x = 32 * i + 13, y = 55;     // 6×6 叉叉，橫向疊兩次比較粗
      for (int t = 0; t < 2; t++) {
        display.drawLine(x + t, y, x + 5 + t, y + 5, SSD1306_WHITE);
        display.drawLine(x + t, y + 5, x + 5 + t, y, SSD1306_WHITE);
      }
      continue;
    }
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

// 結算後該洗牌時，最下面一行在「結算原因」和「洗牌提醒」之間輪流
bool showShuffleLine() { return shuffleDue() && (phase == PH_WAIT || (millis() / REMIND_SWAP_MS) % 2 == 1); }

void drawMain() {
  char head[24];
  snprintf(head, sizeof(head), "M%d %s%s", mode, PHASE_TXT[phase], phase == PH_DEALING ? DOTS[dealDots()] : "");
  oledHeader(head);

  if (phase == PH_WAIT) {
    display.setCursor(4, 20);
    display.print(mode == 1 ? "Mode 1: Normal" : "Mode 2: With hints");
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
    if (showShuffleLine()) display.printf("Shuffle! %d left", cardsLeft());
    else display.print(reason);
  } else {
    oledHand(12, "P: ", pCards, pN, false, true);
    oledHand(22, "D: ", dCards, dN, !holeShown, holeShown);
    if (mode == 2) {
      oledCount(34);
      if (phase == PH_PLAYER && showHint) {
        display.setCursor(0, 44);
        display.printf("Bust%d%% Adv:%s%s", bustPercent(), advice(), adviceByCount() ? "*" : "");  // * = 因為 TC 改變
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
    if (showShuffleLine()) display.printf("Shuffle! %d left", cardsLeft());
    else display.printf("Cards left: %d", cardsLeft());
  }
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
  char wlp[24];
  snprintf(wlp, sizeof(wlp), "W %d  L %d  P %d", totalWins(), totalLosses(), totalPushes());
  printCenter(42, wlp);
  display.setCursor(0, 55);
  display.printf("Cards left: %d", cardsLeft());
}

// Wi-Fi 頁：現在連哪個 Wi-Fi、另一台電腦的網址打什麼
void drawWifi() {
  oledHeader("< WI-FI", false);
  if (netState == NET_JOINED) {
    display.setCursor(0, 13);
    display.printf("WiFi: %.14s", netSsid);
    display.setCursor(0, 26);
    display.print(netIp);
  } else {
    printCenter(20, netState == NET_LOST ? "Disconnected" : "Offline");
  }
  printCenter(40, netState == NET_JOINED ? "YES = reconnect" : "YES = connect");
  oledFooter(SYM_OK, SYM_BACK, 0, 0);
}

// ---------- 開機到開始玩 ----------
const unsigned long PRESS_BLINK_MS = 600;
bool pressShown() { return (millis() / PRESS_BLINK_MS) % 3 != 2; }   // 亮久一點、暗一下

void drawTitle() {
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  printCenter(7, "SMART", 2);
  printCenter(26, "POKER", 2);
  for (int i = 0; i < 4; i++) {        // 兩邊各兩個花色
    display.setCursor(i < 2 ? 13 : 109, i % 2 ? 30 : 11);
    display.write(SUIT_CP437[i]);
  }
  if (pressShown()) printCenter(50, "Press any button");
}

// 底部三格文字，對齊第 1～3 顆按鈕
void drawSelect() {
  oledHeader("SELECT MODE", false);
  display.setCursor(4, 14);
  display.print("1: Normal");
  display.setCursor(4, 25);
  display.print("2: With hints");
  display.setCursor(4, 39);
  display.printf("Net: %s", pickOnline ? "ONLINE" : "OFFLINE");
  oledFooter(0, 0, 0, 0);
  const char* lbl[3] = { "M1", "M2", "NET" };
  for (int i = 0; i < 3; i++) {
    display.setCursor(32 * i + 16 - 3 * strlen(lbl[i]), 56);
    display.print(lbl[i]);
  }
}

void drawConnect() {
  oledHeader("WI-FI", false);
  if (netState == NET_FAILED) {
    printCenter(18, "Can't connect");
    printCenter(33, "Try again?");
    oledFooter(SYM_OK, SYM_BACK, 0, 0);
    return;
  }
  char line[24];
  snprintf(line, sizeof(line), "Connecting%s", DOTS[dealDots()]);
  display.setCursor(31, 18);
  display.print(line);
  snprintf(line, sizeof(line), "%.20s", netSsid);
  printCenter(33, line);
  oledFooter(0, SYM_BACK, 0, 0);
}

void drawReconnect() {
  oledHeader("! WI-FI LOST", false);
  printCenter(20, "Reconnect", 2);
  printCenter(40, "Wi-Fi?");
  oledFooter(SYM_OK, SYM_BACK, 0, 0);
}

void drawMenu() {
  if (menuConfirm && menuIdx == MI_WIFI) { drawWifi(); return; }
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
    int y = 11 + i * 8;
    char item[20];
    switch (i) {
      case MI_MODE: snprintf(item, sizeof(item), "Mode: %d", mode); break;
      case MI_SHUFFLE: snprintf(item, sizeof(item), "Shuffle deck"); break;
      case MI_RESET: snprintf(item, sizeof(item), "Reset all"); break;
      case MI_SOUND: snprintf(item, sizeof(item), "Sound: %s", soundOn ? "ON" : "OFF"); break;
      default: snprintf(item, sizeof(item), "Wi-Fi: %s", netState == NET_JOINED ? "ON" : netState == NET_LOST ? "LOST" : "OFF"); break;
    }
    const int X = 14;   // 選項往內縮，左邊留給 >
    if (i == menuIdx) {
      display.setCursor(4, y);
      display.print('>');
      display.fillRect(X - 2, y - 1, strlen(item) * 6 + 3, 9, SSD1306_WHITE);  // 只反白文字
      display.setTextColor(SSD1306_BLACK);
    }
    display.setCursor(X, y);
    display.print(item);
    display.setTextColor(SSD1306_WHITE);
  }
  oledFooter(SYM_OK, SYM_CLOSE, SYM_DOWN, SYM_UP);
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (warnTitle) {
    oledHeader("! WARNING", screen == SC_GAME);
    display.setTextSize(2);
    display.setCursor(4, 20);
    display.print(warnTitle);
    display.setTextSize(1);
    display.setCursor(4, 46);
    display.print(warnText);
  } else if (screen == SC_TITLE) {
    drawTitle();
  } else if (screen == SC_SELECT) {
    drawSelect();
  } else if (screen == SC_CONNECT) {
    drawConnect();
  } else if (askReconnect) {
    drawReconnect();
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
  static int lastDots = -1;
  bool dots = screen == SC_CONNECT || (screen == SC_GAME && phase == PH_DEALING);
  if (dots && !statsView && !menuOpen && !warnTitle && dealDots() != lastDots) {
    lastDots = dealDots();
    dirty = true;
  }
  static int lastNet = 0;
  if (netSeq != lastNet) { lastNet = netSeq; dirty = true; }   // Wi-Fi 狀態變了
  static bool lastPress = false;
  if (screen == SC_TITLE && pressShown() != lastPress) { lastPress = !lastPress; dirty = true; }
  static bool lastShuffleLine = false;
  if (showShuffleLine() != lastShuffleLine) {
    lastShuffleLine = !lastShuffleLine;
    dirty = true;
  }
  static unsigned long lastDraw = 0;
  if (dirty && now - lastDraw >= 20) {
    dirty = false;
    lastDraw = now;
    drawScreen();
  }
}
