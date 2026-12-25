// 52 張 NFC 牌：登錄＋抽檢
//
// 第一輪 REGISTER（登錄）：照順序刷 ♠A~K → ♥A~K → ♦A~K → ♣A~K，畫面大字＝下一張要刷的牌、右邊＝剩幾張
// 第二輪 CHECK（抽檢）  ：隨機刷，畫面大字＝程式認為這張是什麼牌，跟手上的牌對照；右邊＝還有幾張沒驗
// 每刷一張就立刻存進 ESP32（NVS），中途關機、拔線，下次會從沒刷完的地方繼續
//
// 一張一張來：放上去 → 嗶 → 拿開 → 下一張。前一張沒拿開之前不會讀下一張（避免兩張疊在一起登錄錯）
//
// 按鈕（麵包板由左到右，跟主程式相同）
//   YES   GPIO32：登錄完 52 張後 → 開始抽檢；問「確定嗎」時＝確定
//   NO    GPIO25：登錄時＝撤銷上一張；問「確定嗎」時＝取消
//   STATS GPIO26：登錄 ↔ 抽檢 切換（切到抽檢會重新計數）
//   MENU  GPIO27：長按 1.2 秒 → 清除全部重新登錄（會再問一次）
//
// 序列埠（115200，結尾選 Newline）
//   list      印出整張對照表
//   export    印出可以直接複製存檔的對照表（C++ 格式）；52 張登錄完、抽檢完都會自動印一次
//   fix KS    更正：剛剛刷的那張其實是 ♠K（跟原本的 ♠K 互換；沒登錄過的貼片則直接取代）
//   check / register  切換模式
//   help      說明
//
// 函式庫：MFRC522（GithubCommunity）、Adafruit SSD1306、Adafruit GFX
#include <SPI.h>
#include <Wire.h>
#include <MFRC522.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "card_store.h"

// ================= 腳位（跟 smart_poker/config.h 相同） =================
const int RC522_SS = 5, RC522_SCK = 18, RC522_MOSI = 23, RC522_MISO = 19, RC522_RST = 4;
const int OLED_SDA = 21, OLED_SCL = 22;
const int LED_RED = 13, LED_YELLOW = 14, LED_GREEN = 33;
const int LED_PWM_R = 255, LED_PWM_Y = 255, LED_PWM_G = 130;
const int BUZZER = 16;
const int NUM_BTN = 4;
const int BTN_PINS[NUM_BTN] = { 32, 25, 26, 27 };
enum { BTN_YES, BTN_NO, BTN_STATS, BTN_MENU };

// ================= 時間（毫秒） =================
const unsigned long DEBOUNCE_MS = 30;
const unsigned long LONG_PRESS_MS = 1200;
const unsigned long SCAN_MS = 40;          // 多久看一次有沒有卡
const int GONE_COUNT = 3;                  // 連續幾次沒回應才算卡片拿開了
const unsigned long REPEAT_MS = 1500;      // 同一張在這段時間內又被讀到，當作手抖，不警告
const unsigned long MSG_MS = 1500;         // 警告畫面顯示多久
const unsigned long OK_FLASH_MS = 200;
const unsigned long FAST_BLINK_MS = 120;

// ================= 牌面（跟 smart_poker/cards.h 相同） =================
const char RANK_CHAR[14] = "A23456789TJQK";
const char SUIT_LETTER[5] = "SHDC";
const char SUIT_CP437[4] = { 6, 3, 4, 5 };                 // OLED 用的 ♠♥♦♣
const char* SUIT_UTF8[4] = { "♠", "♥", "♦", "♣" };         // 序列埠用

// ================= 狀態 =================
enum Mode { M_REGISTER, M_CHECK };

MFRC522 rfid(RC522_SS, RC522_RST);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

Mode mode = M_REGISTER;
bool confirmClear = false;      // 正在問要不要清除全部
bool checked[DECK];             // 抽檢：這張驗過了沒
int shownCard = -1;             // 抽檢：畫面上的牌
bool shownAgain = false;        // 抽檢：這張之前已經驗過
CardUid lastUid;                // 最後刷到的 UID（給 fix 用）
unsigned long lastUidAt = 0;    // 最後一次確定它還在讀卡機上的時間
bool cardOnReader = false;      // 卡片還在讀卡機上
bool readerOk = false;
bool dirty = true;              // 需要重畫

char msgTitle[11] = "";         // 警告畫面
char msgText[22] = "";
unsigned long msgAt = 0;
bool msgOn = false;

// ================= 小工具 =================
String cardName(int id) { return String(SUIT_UTF8[id / 13]) + RANK_CHAR[id % 13]; }

String uidText(const CardUid& u) {
  String s;
  for (int i = 0; i < u.size; i++) {
    if (u.bytes[i] < 0x10) s += "0";
    s += String(u.bytes[i], HEX);
  }
  s.toUpperCase();
  return s;
}

// "KS" → 編號；看不懂回傳 -1
int parseCard(const String& s) {
  if (s.length() != 2) return -1;
  const char* r = strchr(RANK_CHAR, toupper(s[0]));
  const char* u = strchr(SUIT_LETTER, toupper(s[1]));
  if (!r || !u) return -1;
  return (u - SUIT_LETTER) * 13 + (r - RANK_CHAR);
}

// 下一張要登錄的牌＝第一個空格；全部登錄完回傳 DECK
int nextCard() {
  for (int i = 0; i < DECK; i++) if (cardTable[i].size == 0) return i;
  return DECK;
}

int registeredCount() {
  int n = 0;
  for (int i = 0; i < DECK; i++) if (cardTable[i].size) n++;
  return n;
}

int checkedCount() {
  int n = 0;
  for (int i = 0; i < DECK; i++) if (checked[i]) n++;
  return n;
}

// ================= 蜂鳴器、LED =================
int beepsLeft = 0;
bool buzzerOn = false;
unsigned long buzzerAt = 0, beepOnMs = 40;
const unsigned long BEEP_OFF_MS = 80;
unsigned long okAt = 0;
bool okOn = false;

void beep(int times, unsigned long onMs) {
  beepsLeft = times;
  beepOnMs = onMs;
  buzzerOn = false;
  digitalWrite(BUZZER, LOW);
  buzzerAt = millis() - BEEP_OFF_MS;
}

void updateBuzzer() {
  unsigned long now = millis();
  if (buzzerOn && now - buzzerAt >= beepOnMs) {
    digitalWrite(BUZZER, LOW);
    buzzerOn = false;
    buzzerAt = now;
  } else if (!buzzerOn && beepsLeft > 0 && now - buzzerAt >= BEEP_OFF_MS) {
    digitalWrite(BUZZER, HIGH);
    buzzerOn = true;
    buzzerAt = now;
    beepsLeft--;
  }
}

// 黃恆亮＝等待刷卡，綠亮一下＝成功，紅快閃＝錯誤（跟主程式同一套規則）
void updateLeds() {
  unsigned long now = millis();
  if (okOn && now - okAt >= OK_FLASH_MS) okOn = false;
  bool r = false, y = false, g = false;
  if (msgOn) r = (now / FAST_BLINK_MS) % 2 == 0;
  else if (okOn) g = true;
  else if (!readerOk || confirmClear) r = true;
  else y = true;
  analogWrite(LED_RED, r ? LED_PWM_R : 0);
  analogWrite(LED_YELLOW, y ? LED_PWM_Y : 0);
  analogWrite(LED_GREEN, g ? LED_PWM_G : 0);
}

void good(int beeps) {
  okOn = true;
  okAt = millis();
  msgOn = false;
  beep(beeps, 40);
  dirty = true;
}

// 警告畫面：title 最多 10 字、text 最多 21 字；card >= 0 時 text 後面接牌面
void warn(const char* title, const char* text, int card) {
  snprintf(msgTitle, sizeof(msgTitle), "%s", title);
  if (card >= 0) snprintf(msgText, sizeof(msgText), "%s %c%c", text, RANK_CHAR[card % 13], SUIT_CP437[card / 13]);
  else snprintf(msgText, sizeof(msgText), "%s", text);
  msgAt = millis();
  msgOn = true;
  beep(1, 300);
  dirty = true;
}

void save() {
  if (cardStoreSave()) return;
  warn("SAVE FAIL", "Not stored in flash!", -1);
  Serial.println("!! 寫入快閃記憶體失敗，關機後資料會不見");
}

// ================= OLED =================
void printCenter(int y, const char* text, int size) {
  display.setTextSize(size);
  display.setCursor((128 - (int)strlen(text) * 6 * size) / 2, y);
  display.print(text);
}

void header(const char* title, int done) {
  char n[8];
  snprintf(n, sizeof(n), "%d/%d", done, DECK);
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(2, 1);
  display.print(title);
  display.setCursor(127 - 6 * strlen(n), 1);
  display.print(n);
  display.setTextColor(SSD1306_WHITE);
}

// 左邊大字牌面，右邊剩幾張
void bigCard(int id, int left) {
  display.setTextSize(4);
  display.setCursor(6, 15);
  display.write(RANK_CHAR[id % 13]);
  display.write(SUIT_CP437[id / 13]);
  display.setTextSize(1);
  display.setCursor(80, 15);
  display.print("LEFT");
  display.setTextSize(3);
  display.setCursor(80, 25);
  display.print(left);
}

void footer(const char* text) {
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print(text);
}

void draw() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  if (!readerOk) {
    printCenter(8, "NO RC522", 2);
    printCenter(36, "Check wiring", 1);
  } else if (confirmClear) {
    printCenter(4, "CLEAR ALL?", 2);
    printCenter(28, "Erase all 52 cards", 1);
    printCenter(48, "YES / NO", 1);
  } else if (msgOn) {
    printCenter(12, msgTitle, 2);
    printCenter(40, msgText, 1);
  } else if (mode == M_REGISTER) {
    int next = nextCard();
    header("REGISTER", registeredCount());
    if (next == DECK) {
      printCenter(20, "ALL DONE", 2);
      footer("YES: start check");
    } else {
      bigCard(next, DECK - registeredCount());
      footer(cardOnReader ? "OK! Lift the card" : "Tap this card");
    }
  } else {
    int left = registeredCount() - checkedCount();
    header("CHECK", checkedCount());
    if (shownCard < 0) {
      printCenter(20, "Tap a card", 2);
      footer("Any order");
    } else {
      bigCard(shownCard, left);
      if (left == 0) footer("ALL CHECKED!");
      else footer(shownAgain ? "Checked before" : "Same as your card?");
    }
  }
  display.display();
}

// ================= 匯出 =================
// 印成 C++ 陣列，整段複製就能存成 card_table.h；順序＝牌的編號 0~51
void printExport() {
  int n = registeredCount();
  if (n < DECK) Serial.printf("!! 還沒登錄完（%d/%d），沒登錄的牌會是 {0, {0}}\n", n, DECK);
  Serial.println("\n//======== 從這行開始複製 ========");
  Serial.println("// 52 張牌的 UID 對照表（card_register 匯出）");
  Serial.println("#pragma once");
  Serial.println("#include \"card_store.h\"");
  Serial.println("const CardUid CARD_TABLE[DECK] = {");
  for (int i = 0; i < DECK; i++) {
    const CardUid& u = cardTable[i];
    Serial.printf("  {%d, {", u.size);
    if (u.size == 0) Serial.print("0");
    for (int k = 0; k < u.size; k++) Serial.printf(k ? ", 0x%02X" : "0x%02X", u.bytes[k]);
    Serial.printf("}},  // %2d %c%c\n", i, RANK_CHAR[i % 13], SUIT_LETTER[i / 13]);
  }
  Serial.println("};");
  Serial.println("//======== 複製到這行為止 ========\n");
}

// ================= 動作 =================
void setMode(Mode m) {
  mode = m;
  memset(checked, 0, sizeof(checked));
  shownCard = -1;
  msgOn = false;
  dirty = true;
  Serial.println(m == M_REGISTER ? "\n== 登錄：照 ♠♥♦♣、A 到 K 的順序刷 ==" : "\n== 抽檢：隨機刷，對照畫面和手上的牌 ==");
}

void registerCard(int found) {
  int next = nextCard();
  if (next == DECK) {
    if (found >= 0) warn("ALL DONE", "This is", found);
    else warn("ALL DONE", "Extra card?", -1);
    return;
  }
  if (found >= 0) {
    warn("USED", "Already", found);
    Serial.printf("!! 這張已經登錄成 %s，沒有重複登錄。現在要刷的是 %s\n", cardName(found).c_str(), cardName(next).c_str());
    return;
  }
  cardTable[next] = lastUid;
  int left = DECK - registeredCount();
  Serial.printf("%s = %s（剩 %d 張）\n", cardName(next).c_str(), uidText(lastUid).c_str(), left);
  good(left == 0 ? 3 : 1);
  save();
  if (left == 0) {
    printExport();
    Serial.println("52 張全部登錄完成！上面整段可以複製存檔。按 YES 或輸入 check 開始抽檢");
  }
}

void checkCard(int found) {
  if (found < 0) {
    shownCard = -1;
    warn("UNKNOWN", "Not registered", -1);
    Serial.printf("!! 沒登錄過的卡：%s\n", uidText(lastUid).c_str());
    return;
  }
  shownCard = found;
  shownAgain = checked[found];
  checked[found] = true;
  int left = registeredCount() - checkedCount();
  Serial.printf("這張是 %s（還有 %d 張沒驗）%s\n", cardName(found).c_str(), left, shownAgain ? "（驗過了）" : "");
  bool allChecked = left == 0 && !shownAgain;
  good(allChecked ? 3 : 1);
  if (allChecked && registeredCount() == DECK) {
    printExport();
    Serial.println("52 張全部驗完！請以這一份為準（抽檢時用 fix 改過的也包含在內）");
  }
}

void onCard() {
  CardUid u;
  memset(&u, 0, sizeof(u));
  u.size = min((int)rfid.uid.size, UID_MAX);
  memcpy(u.bytes, rfid.uid.uidByte, u.size);
  bool repeat = memcmp(&u, &lastUid, sizeof(u)) == 0 && millis() - lastUidAt < REPEAT_MS;
  lastUid = u;
  lastUidAt = millis();
  if (repeat || confirmClear) return;
  int found = cardStoreFind(u.bytes, u.size);
  if (mode == M_REGISTER) registerCard(found);
  else checkCard(found);
}

void undoLast() {
  int last = nextCard() - 1;
  if (last < 0) return;
  memset(&cardTable[last], 0, sizeof(CardUid));
  memset(&lastUid, 0, sizeof(lastUid));   // 讓同一張可以馬上重刷
  Serial.printf("撤銷 %s，請重新刷這張\n", cardName(last).c_str());
  msgOn = false;
  beep(1, 15);
  dirty = true;
  save();
}

void clearAll() {
  memset(cardTable, 0, sizeof(cardTable));
  memset(&lastUid, 0, sizeof(lastUid));
  confirmClear = false;
  Serial.println("已清除全部登錄資料");
  setMode(M_REGISTER);
  beep(3, 80);
  save();
}

// 更正：最後刷的那張其實是 id
void fixLast(int id) {
  if (lastUid.size == 0) { Serial.println("!! 先刷要更正的那張牌"); return; }
  int old = cardStoreFind(lastUid.bytes, lastUid.size);
  if (old == id) { Serial.println("本來就是這張，不用改"); return; }
  if (old >= 0) cardTable[old] = cardTable[id];   // 兩張互換
  cardTable[id] = lastUid;
  checked[id] = true;
  if (old >= 0) checked[old] = false;             // 被換過去的那張要再驗一次
  shownCard = id;
  shownAgain = false;
  Serial.printf("已更正：剛剛那張是 %s", cardName(id).c_str());
  if (old >= 0) Serial.printf("，原本的 %s 換成 %s，請再刷那張確認", cardName(id).c_str(), cardName(old).c_str());
  Serial.println();
  good(1);
  save();
}

// ================= RC522 =================
void readerBegin() {
  rfid.PCD_Init();
  delay(50);
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);   // 正常 0x91/0x92（相容晶片 0x88、0xB2）
  readerOk = !(v == 0x00 || v == 0xFF);
  dirty = true;
  if (readerOk) Serial.printf("RC522 OK（0x%02X）\n", v);
  else Serial.println("!! 找不到 RC522，請檢查接線（每 2 秒重試）");
}

void updateReader() {
  static unsigned long scanAt = 0, retryAt = 0;
  static int misses = 0;
  unsigned long now = millis();
  if (!readerOk) {
    if (now - retryAt >= 2000) { retryAt = now; readerBegin(); }
    return;
  }
  if (now - scanAt < SCAN_MS) return;
  scanAt = now;

  if (cardOnReader) {
    // 等卡片拿開：叫醒休眠中的卡，連續幾次都沒回應才算拿開
    byte atqa[2];
    byte size = sizeof(atqa);
    MFRC522::StatusCode s = rfid.PICC_WakeupA(atqa, &size);
    if (s == MFRC522::STATUS_OK || s == MFRC522::STATUS_COLLISION) { misses = 0; lastUidAt = now; }
    else if (++misses >= GONE_COUNT) { cardOnReader = false; dirty = true; }
    return;
  }
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  cardOnReader = true;
  misses = 0;
  onCard();
  rfid.PICC_HaltA();
}

// ================= 按鈕 =================
void onButton(int i, bool longPress) {
  if (confirmClear) {
    if (longPress) return;
    if (i == BTN_YES) clearAll();
    if (i == BTN_NO) { confirmClear = false; dirty = true; }
    return;
  }
  if (i == BTN_MENU && longPress) { confirmClear = true; msgOn = false; dirty = true; beep(1, 300); }
  if (longPress) return;
  if (i == BTN_YES && mode == M_REGISTER && nextCard() == DECK) setMode(M_CHECK);
  if (i == BTN_NO && mode == M_REGISTER) undoLast();
  if (i == BTN_STATS) setMode(mode == M_REGISTER ? M_CHECK : M_REGISTER);
}

void updateButtons() {
  static bool stable[NUM_BTN], lastRaw[NUM_BTN], longFired[NUM_BTN];
  static unsigned long changedAt[NUM_BTN], pressedAt[NUM_BTN];
  unsigned long now = millis();
  for (int i = 0; i < NUM_BTN; i++) {
    bool raw = digitalRead(BTN_PINS[i]) == LOW;
    if (raw != lastRaw[i]) { lastRaw[i] = raw; changedAt[i] = now; }
    if (now - changedAt[i] < DEBOUNCE_MS) continue;
    if (raw != stable[i]) {
      stable[i] = raw;
      if (raw) { pressedAt[i] = now; longFired[i] = false; }
      else if (!longFired[i]) onButton(i, false);
    }
    if (stable[i] && !longFired[i] && now - pressedAt[i] >= LONG_PRESS_MS) {
      longFired[i] = true;
      onButton(i, true);
    }
  }
}

// ================= 序列埠 =================
void printHelp() {
  Serial.println("指令：list 對照表｜export 印出可複製存檔的對照表｜fix KS 更正剛剛刷的牌｜register 登錄｜check 抽檢｜help 說明");
}

void printList() {
  Serial.printf("已登錄 %d/%d\n", registeredCount(), DECK);
  for (int i = 0; i < DECK; i++)
    Serial.printf("%c%c  %s\n", RANK_CHAR[i % 13], SUIT_LETTER[i / 13], cardTable[i].size ? uidText(cardTable[i]).c_str() : "--");
}

void runCommand(String s) {
  s.trim();
  s.toLowerCase();
  if (s.length() == 0) return;
  if (s == "list") printList();
  else if (s == "export") printExport();
  else if (s == "check") setMode(M_CHECK);
  else if (s == "register") setMode(M_REGISTER);
  else if (s.startsWith("fix ")) {
    String c = s.substring(4);
    c.trim();
    int id = parseCard(c);
    if (id < 0) Serial.println("!! 牌面寫法：點數＋花色，例如 KS、TH（10 寫成 T；S♠ H♥ D♦ C♣）");
    else fixLast(id);
  }
  else printHelp();
}

void updateSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { runCommand(line); line = ""; }
    else if (line.length() < 40) line += c;
  }
}

// ================= 主程式 =================
void setup() {
  Serial.begin(115200);
  for (int i = 0; i < NUM_BTN; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("!! 找不到 OLED，可以先看序列埠");
  display.cp437(true);
  Wire.setClock(400000);

  Serial.println("\n=== 52 張 NFC 牌：登錄＋抽檢 ===");
  printHelp();
  SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI, RC522_SS);
  readerBegin();

  cardStoreLoad();
  Serial.printf("已登錄 %d/%d\n", registeredCount(), DECK);
  setMode(nextCard() == DECK ? M_CHECK : M_REGISTER);   // 已經登錄完就直接抽檢
}

void loop() {
  updateReader();
  updateButtons();
  updateSerial();
  updateBuzzer();
  if (msgOn && millis() - msgAt >= MSG_MS) { msgOn = false; dirty = true; }
  updateLeds();
  if (dirty) { dirty = false; draw(); }
}
