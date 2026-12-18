// 智慧感應撲克牌系統：21 點主邏輯（還沒接 RC522，先用序列埠輸入牌面模擬刷牌）
//
// 序列埠（115200，結尾選「Newline」或「Both NL & CR」）輸入：
//   牌面：點數＋花色，例如 KS、5H、10D、TC、AC（大小寫都可以，一行可以打好幾張，用空白隔開）
//         點數 A 2~9 10(或 T) J Q K；花色 S♠ H♥ D♦ C♣
//   指令：stand 停牌、undo 復原、view 切換畫面、mode 切換模式、shuffle 洗牌重置、help 說明
//
// 按鈕（內建上拉，對角兩腳：GPIO ↔ GND）：
//   停牌 25：短按停牌
//   復原 26：短按撤銷上一個動作（上一張牌或停牌）
//   切換 27：短按切換主畫面／統計畫面；長按 2 秒切換模式一／模式二（只能在局與局之間）
//   洗牌 32：長按 2 秒清除整副牌的紀錄
//
// 其他接線：OLED SDA21/SCL22；LED 紅13 黃14 綠33（結算燈號）；有源蜂鳴器 16
// 函式庫：Adafruit SSD1306、Adafruit GFX
//
// 規則：單副牌、一位玩家對莊家；發牌順序 玩家→莊家明牌→玩家→莊家暗牌；
//       莊家 17 點以上（含軟 17）停牌；Blackjack 在前兩張就判定；不做分牌、加倍、保險。
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// ---------- 型別（放最前面，Arduino 自動產生函式宣告時才找得到） ----------
enum Phase { PH_WAIT, PH_DEALING, PH_PLAYER, PH_DEALER, PH_RESULT };
enum Outcome { OUT_NO_RESULT, OUT_WIN, OUT_BJ_WIN, OUT_LOSE, OUT_PUSH };
enum BtnEvent { BTN_NONE, BTN_SHORT_PRESS, BTN_LONG_PRESS };
struct Button {
  int pin;
  bool stable, lastRaw, longFired;
  unsigned long changedAt, pressedAt;
};

// ---------- 腳位 ----------
const int BTN_PINS[4] = { 25, 26, 27, 32 };  // 停牌、復原、切換、洗牌
enum { B_STAND, B_UNDO, B_SWITCH, B_SHUFFLE };
const int LED_RED = 13, LED_YELLOW = 14, LED_GREEN = 33;
const int BUZZER = 16;

// ---------- 牌 ----------
// 牌的編號 0~51：花色 × 13 + 點數索引（0=A, 1~8=2~9, 9=10, 10=J, 11=Q, 12=K）
const char* RANK_TXT[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };
const char SUIT_LETTER[4] = { 'S', 'H', 'D', 'C' };
const char SUIT_CP437[4] = { 6, 3, 4, 5 };                 // OLED 用的 ♠♥♦♣
const char* SUIT_UTF8[4] = { "♠", "♥", "♦", "♣" };          // 序列埠用

int rankOf(int id) { return id % 13; }
int suitOf(int id) { return id / 13; }
int pointOf(int id) { int r = rankOf(id); return r == 0 ? 1 : (r >= 9 ? 10 : r + 1); }  // A 先算 1
int hiLoOf(int id) {
  int p = pointOf(id);
  if (p >= 2 && p <= 6) return +1;
  if (p >= 7 && p <= 9) return 0;
  return -1;  // 10、J、Q、K、A
}

// 解析 "KS"、"10h"、"TC" → 牌編號；看不懂回傳 -1
int parseCard(const char* s) {
  int len = strlen(s);
  if (len < 2 || len > 3) return -1;
  char suitCh = toupper(s[len - 1]);
  int suit = -1;
  for (int i = 0; i < 4; i++) if (SUIT_LETTER[i] == suitCh) suit = i;
  if (suit < 0) return -1;
  char r[3] = { 0 };
  for (int i = 0; i < len - 1; i++) r[i] = toupper(s[i]);
  int rank = -1;
  if (strcmp(r, "T") == 0 || strcmp(r, "10") == 0) rank = 9;
  else if (len == 2) {
    const char* order = "A23456789TJQK";
    const char* p = strchr(order, r[0]);
    if (p && r[0] != 'T') rank = p - order;
  }
  if (rank < 0) return -1;
  return suit * 13 + rank;
}

// 手牌點數：A 先算 1，有 A 且加 10 不爆就算 11（軟牌）
int handValue(const int* cards, int n, bool* soft) {
  int sum = 0, aces = 0;
  for (int i = 0; i < n; i++) {
    sum += pointOf(cards[i]);
    if (rankOf(cards[i]) == 0) aces++;
  }
  bool s = (aces > 0 && sum + 10 <= 21);
  if (soft) *soft = s;
  return s ? sum + 10 : sum;
}

// ---------- 狀態 ----------
const char* PHASE_TXT[5] = { "READY", "DEALING", "PLAYER TURN", "DEALER TURN", "RESULT" };

const int STAND_EVENT = -1;
const int MAX_HAND = 12, MAX_EVENTS = 40;

// 這一局：只記「事件」（每張牌或停牌），畫面與計算都由事件重新推算 → 復原很簡單
int events[MAX_EVENTS];
int eventN = 0;

int pCards[MAX_HAND], pN;
int dCards[MAX_HAND], dN;
bool holeShown;
Phase phase;
Outcome outcome;
const char* reason;    // 結算原因，例如 "Dealer BUST"

// 整副牌（洗牌後）已經結束的局
bool shoeUsed[52];     // 之前的局發過的牌
int wins = 0, losses = 0, pushes = 0;

int mode = 2;          // 1 = 判斷模式，2 = 玩家視角（算牌）
bool statsView = false;

// 警告訊息（顯示 1.5 秒）
const char* warnTitle = nullptr;
const char* warnText = "";
unsigned long warnUntil = 0;

// ---------- 規則 ----------
void settle(Outcome o, const char* why) {
  holeShown = true;
  phase = PH_RESULT;
  outcome = o;
  reason = why;
}

void dealerCheck() {
  int dv = handValue(dCards, dN, nullptr);
  int pv = handValue(pCards, pN, nullptr);
  if (dv > 21) settle(OUT_WIN, "Dealer BUST");
  else if (dv >= 17) {
    if (pv > dv) settle(OUT_WIN, "Higher total");
    else if (pv < dv) settle(OUT_LOSE, "Dealer higher");
    else settle(OUT_PUSH, "Same total");
  }
  // 小於 17：繼續等莊家補牌
}

void doStand() {
  phase = PH_DEALER;
  holeShown = true;     // 翻開暗牌
  dealerCheck();
}

void applyCard(int id) {
  if (phase == PH_WAIT) phase = PH_DEALING;
  if (phase == PH_DEALING) {
    // 玩家 → 莊家明牌 → 玩家 → 莊家暗牌
    if ((pN + dN) % 2 == 0) pCards[pN++] = id; else dCards[dN++] = id;
    if (pN + dN == 4) {
      bool pBJ = handValue(pCards, 2, nullptr) == 21;
      bool dBJ = handValue(dCards, 2, nullptr) == 21;
      if (pBJ && dBJ) settle(OUT_PUSH, "Both Blackjack");
      else if (pBJ) settle(OUT_BJ_WIN, "Blackjack!");
      else if (dBJ) settle(OUT_LOSE, "Dealer Blackjack");
      else phase = PH_PLAYER;
    }
  } else if (phase == PH_PLAYER) {
    if (pN < MAX_HAND) pCards[pN++] = id;
    int pv = handValue(pCards, pN, nullptr);
    if (pv > 21) settle(OUT_LOSE, "Player BUST");
    else if (pv == 21) doStand();          // 剛好 21 自動停牌
  } else if (phase == PH_DEALER) {
    if (dN < MAX_HAND) dCards[dN++] = id;
    dealerCheck();
  }
}

// 從事件重新算出這一局的狀態
void replay() {
  pN = dN = 0;
  holeShown = false;
  phase = PH_WAIT;
  outcome = OUT_NO_RESULT;
  reason = "";
  for (int i = 0; i < eventN; i++) {
    if (events[i] == STAND_EVENT) doStand();
    else applyCard(events[i]);
  }
}

bool inRound(int id) {
  for (int i = 0; i < eventN; i++) if (events[i] == id) return true;
  return false;
}

// 把結束的局存進整副牌紀錄，開新局
void commitRound() {
  for (int i = 0; i < eventN; i++) if (events[i] >= 0) shoeUsed[events[i]] = true;
  if (outcome == OUT_WIN || outcome == OUT_BJ_WIN) wins++;
  else if (outcome == OUT_LOSE) losses++;
  else if (outcome == OUT_PUSH) pushes++;
  eventN = 0;
  replay();
}

// ---------- 算牌（玩家看得到的牌） ----------
// 玩家看得到：之前局的所有牌＋這局的牌，但還沒翻開的暗牌不算
bool visible(int id) {
  if (shoeUsed[id]) return true;
  if (!inRound(id)) return false;
  if (!holeShown && dN >= 2 && dCards[1] == id) return false;
  return true;
}

int cardsLeft() {   // 實際還在牌盒裡的張數
  int n = 0;
  for (int i = 0; i < 52; i++) if (!shoeUsed[i] && !inRound(i)) n++;
  return n;
}

int runningCount() {
  int rc = 0;
  for (int i = 0; i < 52; i++) if (visible(i)) rc += hiLoOf(i);
  return rc;
}

int unknownCount() {  // 玩家看不到的牌（牌盒裡＋暗牌）
  int n = 0;
  for (int i = 0; i < 52; i++) if (!visible(i)) n++;
  return n;
}

float trueCount() {
  int u = unknownCount();
  return u > 0 ? runningCount() / (u / 52.0) : 0;
}

// 玩家再要一張會爆的機率（%），用看不到的牌來算
int bustPercent() {
  int unknown = 0, bust = 0;
  for (int i = 0; i < 52; i++) {
    if (visible(i)) continue;
    unknown++;
    pCards[pN] = i;                       // 暫時加進手牌試算
    if (handValue(pCards, pN + 1, nullptr) > 21) bust++;
  }
  return unknown > 0 ? (bust * 100 + unknown / 2) / unknown : 0;
}

// 基本策略（只有要牌／停牌，莊家軟 17 停）
const char* advice() {
  bool soft;
  int pv = handValue(pCards, pN, &soft);
  int up = pointOf(dCards[0]);
  if (up == 1) up = 11;
  if (soft) {
    if (pv >= 19) return "STAND";
    if (pv == 18) return (up >= 9) ? "HIT" : "STAND";
    return "HIT";
  }
  if (pv >= 17) return "STAND";
  if (pv >= 13) return (up <= 6) ? "STAND" : "HIT";
  if (pv == 12) return (up >= 4 && up <= 6) ? "STAND" : "HIT";
  return "HIT";
}

// ---------- 燈號與聲音 ----------
unsigned long buzzerOffAt = 0;

void beep(int ms) {
  digitalWrite(BUZZER, HIGH);
  buzzerOffAt = millis() + ms;
}

void updateLeds() {
  bool win = (phase == PH_RESULT && (outcome == OUT_WIN || outcome == OUT_BJ_WIN));
  digitalWrite(LED_GREEN, win ? HIGH : LOW);
  digitalWrite(LED_RED, (phase == PH_RESULT && outcome == OUT_LOSE) ? HIGH : LOW);
  digitalWrite(LED_YELLOW, (phase == PH_RESULT && outcome == OUT_PUSH) ? HIGH : LOW);
}

// ---------- 輸出 ----------
void warn(const char* title, const char* text) {
  warnTitle = title;
  warnText = text;
  warnUntil = millis() + 1500;
  beep(300);
  Serial.printf("!! %s：%s\n", title, text);
}

void serialHand(const char* label, const int* cards, int n, bool hideHole) {
  Serial.print(label);
  for (int i = 0; i < n; i++) {
    if (hideHole && i == 1) Serial.print("[?] ");
    else Serial.printf("%s%s ", RANK_TXT[rankOf(cards[i])], SUIT_UTF8[suitOf(cards[i])]);
  }
  if (n > 0 && !(hideHole && n >= 2 && !holeShown)) Serial.printf("= %d", handValue(cards, n, nullptr));
  else if (n > 0) Serial.printf("= %d+?", pointOf(cards[0]) == 1 ? 11 : pointOf(cards[0]));
}

const char* outcomeText() {
  switch (outcome) {
    case OUT_WIN: return "PLAYER WINS";
    case OUT_BJ_WIN: return "BLACKJACK!";
    case OUT_LOSE: return "DEALER WINS";
    case OUT_PUSH: return "PUSH";
    default: return "";
  }
}

void printSerialState() {
  Serial.printf("[Mode %d] %s\n", mode, PHASE_TXT[phase]);
  serialHand("  P: ", pCards, pN, false);
  Serial.println();
  serialHand("  D: ", dCards, dN, !holeShown);
  Serial.println();
  if (mode == 2) {
    Serial.printf("  RC %+d  TC %+.1f  剩 %d 張\n", runningCount(), trueCount(), cardsLeft());
    if (phase == PH_PLAYER) Serial.printf("  爆牌機率 %d%%  建議 %s\n", bustPercent(), advice());
  } else {
    Serial.printf("  剩 %d 張\n", cardsLeft());
  }
  if (phase == PH_RESULT) Serial.printf("  >>> %s（%s）  戰績 W%d L%d P%d\n", outcomeText(), reason,
                                     wins + (outcome == OUT_WIN || outcome == OUT_BJ_WIN), losses + (outcome == OUT_LOSE), pushes + (outcome == OUT_PUSH));
}

// OLED：一手牌（太長時只留最後幾張，前面放 ..）
void oledHand(int y, const char* label, const int* cards, int n, bool hideHole, bool showTotal) {
  display.setCursor(0, y);
  display.print(label);
  // 從最後一張往前算能放幾張：全部放得下最多 13 個字寬，放不下時前面加 ".." 只剩 11 個字寬
  int start = 0, width = 0, total = 0;
  for (int i = 0; i < n; i++) total += strlen(RANK_TXT[rankOf(cards[i])]) + 2;
  int budget = (total > 13) ? 11 : 13;
  for (int i = n - 1; i >= 0; i--) {
    int w = strlen(RANK_TXT[rankOf(cards[i])]) + 2;
    if (width + w > budget) { start = i + 1; break; }
    width += w;
  }
  if (start > 0) display.print("..");
  for (int i = start; i < n; i++) {
    if (hideHole && i == 1) { display.print("[?]"); continue; }
    display.print(RANK_TXT[rankOf(cards[i])]);
    display.write(SUIT_CP437[suitOf(cards[i])]);
    display.print(' ');
  }
  if (showTotal && n > 0) {
    display.setCursor(104, y);
    display.print('=');
    display.print(handValue(cards, n, nullptr));
  }
}

void oledHeader(const char* text) {
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(2, 1);
  display.print(text);
  display.setTextColor(SSD1306_WHITE);
}

void oledCount(int y) {
  display.setCursor(0, y);
  display.printf("RC %+d  TC %+.1f", runningCount(), trueCount());
}

void drawMain() {
  char head[24];
  snprintf(head, sizeof(head), "MODE%d  %s", mode, PHASE_TXT[phase]);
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
      if (phase == PH_PLAYER) {
        display.setCursor(0, 44);
        display.printf("Bust %d%%  Adv:%s", bustPercent(), advice());
      }
    } else if (phase == PH_PLAYER) {
      display.setCursor(0, 38);
      display.print("Hit, or press STAND");
    } else if (phase == PH_DEALER) {
      display.setCursor(0, 38);
      display.print("Dealer draws to 17");
    }
  }
  if (phase != PH_RESULT) {
    display.setCursor(0, 55);
    display.printf("Cards left: %d", cardsLeft());
  }
}

void drawStats() {
  oledHeader("STATS (seen cards)");
  int seen[10] = { 0 };                      // A,2..9,T
  for (int i = 0; i < 52; i++) if (visible(i)) seen[pointOf(i) - 1]++;
  const char* lbl = "A23456789T";
  for (int k = 0; k < 10; k++) {
    display.setCursor((k % 5) * 25, 14 + (k / 5) * 10);
    display.printf("%c:%d", lbl[k], seen[k]);
  }
  display.drawLine(0, 36, 127, 36, SSD1306_WHITE);
  int w = wins + (phase == PH_RESULT && (outcome == OUT_WIN || outcome == OUT_BJ_WIN));
  int l = losses + (phase == PH_RESULT && outcome == OUT_LOSE);
  int p = pushes + (phase == PH_RESULT && outcome == OUT_PUSH);
  display.setCursor(0, 42);
  display.printf("W %d  L %d  Push %d", w, l, p);
  display.setCursor(0, 55);
  display.printf("Cards left: %d", cardsLeft());
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (warnTitle && millis() < warnUntil) {
    oledHeader("! WARNING");
    display.setTextSize(2);
    display.setCursor(4, 20);
    display.print(warnTitle);
    display.setTextSize(1);
    display.setCursor(4, 46);
    display.print(warnText);
  } else if (statsView) {
    drawStats();
  } else {
    drawMain();
  }
  display.display();
}

bool dirty = true;     // 需要重畫

void changed() {
  dirty = true;
  updateLeds();
  printSerialState();
}

// ---------- 動作（按鈕和序列埠共用） ----------
void onCard(int id) {
  if (id < 0) { warn("UNKNOWN", "Not a card"); dirty = true; return; }
  if (shoeUsed[id] || inRound(id)) { warn("DUPLICATE", "Card already dealt"); dirty = true; return; }
  if (phase == PH_RESULT) commitRound();       // 結算後刷牌 = 下一局第一張
  if (eventN >= MAX_EVENTS) return;
  events[eventN++] = id;
  replay();
  beep(40);
  Serial.printf("<< 刷到 %s%s\n", RANK_TXT[rankOf(id)], SUIT_UTF8[suitOf(id)]);
  changed();
}

void onStand() {
  if (phase != PH_PLAYER) { warn("NO STAND", "Not player's turn"); dirty = true; return; }
  events[eventN++] = STAND_EVENT;
  replay();
  Serial.println("<< 停牌");
  changed();
}

void onUndo() {
  if (eventN == 0) { warn("NO UNDO", "Nothing to undo"); dirty = true; return; }
  eventN--;
  replay();
  Serial.println("<< 復原上一步");
  changed();
}

void onView() {
  statsView = !statsView;
  dirty = true;
}

void onMode() {
  if (phase != PH_WAIT && phase != PH_RESULT) { warn("IN ROUND", "Finish round first"); dirty = true; return; }
  mode = (mode == 1) ? 2 : 1;
  Serial.printf("<< 切換到模式 %d\n", mode);
  changed();
}

void onShuffle() {
  for (int i = 0; i < 52; i++) shoeUsed[i] = false;
  wins = losses = pushes = 0;
  eventN = 0;
  replay();
  beep(150);
  Serial.println("<< 洗牌重置：計數與紀錄全部清除");
  changed();
}

// ---------- 按鈕（防彈跳＋長按 2 秒，同 button_test） ----------
const unsigned long DEBOUNCE_MS = 30, LONG_MS = 2000;
Button btn[4];

BtnEvent updateButton(Button& b) {
  bool raw = (digitalRead(b.pin) == LOW);
  unsigned long now = millis();
  if (raw != b.lastRaw) { b.lastRaw = raw; b.changedAt = now; }
  if (now - b.changedAt < DEBOUNCE_MS) return BTN_NONE;
  if (raw != b.stable) {
    b.stable = raw;
    if (raw) { b.pressedAt = now; b.longFired = false; }
    else if (!b.longFired) return BTN_SHORT_PRESS;
  }
  if (b.stable && !b.longFired && now - b.pressedAt >= LONG_MS) {
    b.longFired = true;
    return BTN_LONG_PRESS;
  }
  return BTN_NONE;
}

void handleButtons() {
  for (int i = 0; i < 4; i++) {
    BtnEvent e = updateButton(btn[i]);
    if (e == BTN_NONE) continue;
    if (i == B_STAND && e == BTN_SHORT_PRESS) onStand();
    if (i == B_UNDO && e == BTN_SHORT_PRESS) onUndo();
    if (i == B_SWITCH && e == BTN_SHORT_PRESS) onView();
    if (i == B_SWITCH && e == BTN_LONG_PRESS) onMode();
    if (i == B_SHUFFLE && e == BTN_LONG_PRESS) onShuffle();
  }
}

// ---------- 序列埠 ----------
void printHelp() {
  Serial.println("輸入牌面模擬刷牌：KS 5H 10D TC AC（可一次多張，用空白隔開）");
  Serial.println("指令：stand 停牌｜undo 復原｜view 切換畫面｜mode 切換模式｜shuffle 洗牌重置｜help");
}

void handleToken(char* t) {
  for (char* p = t; *p; p++) *p = tolower(*p);
  if (strcmp(t, "stand") == 0) onStand();
  else if (strcmp(t, "undo") == 0) onUndo();
  else if (strcmp(t, "view") == 0) onView();
  else if (strcmp(t, "mode") == 0) onMode();
  else if (strcmp(t, "shuffle") == 0) onShuffle();
  else if (strcmp(t, "help") == 0) printHelp();
  else onCard(parseCard(t));
}

void handleSerial() {
  static char line[64];
  static int len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[len] = 0;
      len = 0;
      char* tok = strtok(line, " ,");
      while (tok) { handleToken(tok); tok = strtok(nullptr, " ,"); }
    } else if (len < 63) {
      line[len++] = c;
    }
  }
}

// ---------- 主程式 ----------
void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) {
    pinMode(BTN_PINS[i], INPUT_PULLUP);
    btn[i] = { BTN_PINS[i], false, false, false, 0, 0 };
  }
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("OLED 找不到");
  display.cp437(true);
  delay(300);
  Serial.println("\n=== 智慧感應撲克牌系統：21 點主邏輯（序列埠模擬） ===");
  printHelp();
  replay();
  changed();
}

void loop() {
  handleButtons();
  handleSerial();
  if (buzzerOffAt && millis() >= buzzerOffAt) { digitalWrite(BUZZER, LOW); buzzerOffAt = 0; }
  if (warnTitle && millis() >= warnUntil) { warnTitle = nullptr; dirty = true; }
  static unsigned long lastDraw = 0;
  if (dirty && millis() - lastDraw > 30) {
    dirty = false;
    lastDraw = millis();
    drawScreen();
  }
}
