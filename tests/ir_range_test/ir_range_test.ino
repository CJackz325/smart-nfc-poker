// 紅外線區間測試：換場地（光線不同）時，量「沒牌」和「有牌」的數值，算出 IR_ON 該設多少
//
// 接線跟主程式一樣，不用改：
//   TCRT5000 VCC→3V3、GND→GND、AO→GPIO35（DO 不用）
//   OLED     SDA→21、SCL→22；蜂鳴器 16；按鈕 YES→32、NO→25（麵包板左邊兩顆）
// 函式庫：Adafruit SSD1306、Adafruit GFX（不需要 RC522、不需要 Wi-Fi）
//
// 步驟（看 OLED 就能做，不一定要開序列埠）：
//   1. LIVE  看即時數值 → 紅外線前面不要放牌，按 YES
//   2. EMPTY 自動量 5 秒沒牌的數值，這段時間不要碰
//   3. DEAL  像平常一樣發 10 張牌，一張一張來，每算到一張會嗶一聲
//            （沒嗶＝那張太弱沒量到；滿 3 張後按 YES 可以提早結束）
//   4. RESULT 顯示建議的 IR_ON → 按 YES 試用
//   5. TRY   用建議值實際發牌，看張數對不對
//   任何時候按 NO 都會回到步驟 1 重來
//
// 序列埠監控視窗（115200、Newline）也可以操作：
//   y = YES、n = NO、數字（例如 3600）= 直接用這個門檻進入 TRY
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ================= 腳位 =================
const int IR_AO = 35;
const int OLED_SDA = 21, OLED_SCL = 22;
const int BTN_YES = 32, BTN_NO = 25;
const int BUZZER = 16;

// ================= 跟主程式 card_detect.h 一樣的規則 =================
const int IR_HYST = 500;                  // 掉到（門檻 - 500）以下才算牌離開
const unsigned long IR_CLEAR_MS = 20;     // 而且要持續這麼久
const unsigned long IR_MIN_MS = 30;       // 亮不到這麼久就當雜訊

// ================= 測試用的數值 =================
const unsigned long EMPTY_MS = 5000;      // 沒牌量多久
const int DEAL_CARDS = 10;                // 發幾張
const int HOLD_MS = 25;                   // 牌的強度取「連續 25ms 都有達到」的值：
                                          // 主程式更新 OLED 時約 25ms 看不到紅外線，只閃一下的最高值不可靠
const int PASS_ABOVE = 100;               // 比「沒牌最高」多這麼多，才當作有牌經過
const unsigned long PASS_GAP_MS = 50;     // 低於上面的值這麼久，才算這張牌走了
const int MARGIN = 50;                    // 上下限各留一點空間
const int COMFORT = 200;                  // 可用範圍比這個窄就提醒 TIGHT

enum Step { LIVE, EMPTY, DEAL, RESULT, TRY };
Step step = LIVE;
unsigned long stepAt = 0;

Adafruit_SSD1306 display(128, 64, &Wire, -1);

int irValue = 0;                          // 強度＝4095 - AO，越近越大
int holdBuf[HOLD_MS];                     // 最近 25ms 的數值（每 1ms 一筆）
int holdPos = 0;

int emptyMin, emptyMax;                   // 沒牌的最低、最高
long emptySum, emptyCount;

int cards = 0;                            // DEAL 算到幾張
int cardWeak, cardStrong;                 // 每張牌強度之中最弱、最強的
bool passing = false;
int passPeak = 0;
unsigned long passHighAt = 0;

int low = 0, high = 0, suggest = 0;       // 可用範圍和建議值（0 = 沒有可用的門檻）

int irOn = 0;                             // TRY 用的門檻
int tryCards = 0, tryNoise = 0;
bool blocked = false;
unsigned long blockedAt = 0, blockedHighAt = 0;

// ================= OLED =================
void drawBar() {                          // 最下面：即時強度；直線＝門檻
  display.drawRect(0, 56, 128, 8, SSD1306_WHITE);
  display.fillRect(0, 58, irValue * 128L / 4096, 4, SSD1306_WHITE);
  if (step == TRY) display.drawFastVLine(irOn * 128L / 4096, 55, 9, SSD1306_WHITE);
}

void draw() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  switch (step) {
    case LIVE:
      display.print("1 LIVE   (no card)");
      display.setTextSize(3);
      display.setCursor(0, 16);
      display.print(irValue);
      display.setTextSize(1);
      display.setCursor(0, 44);
      display.print("YES: start");
      drawBar();
      break;

    case EMPTY:
      display.print("2 EMPTY");
      display.setTextSize(2);
      display.setCursor(0, 16);
      display.print("DON'T\nTOUCH");
      display.setTextSize(3);
      display.setCursor(100, 20);
      display.print((int)((EMPTY_MS - min(EMPTY_MS, millis() - stepAt) + 999) / 1000));
      break;

    case DEAL:
      display.print("3 DEAL ONE BY ONE");
      display.setTextSize(3);
      display.setCursor(0, 14);
      display.printf("%d/%d", cards, DEAL_CARDS);
      display.setTextSize(1);
      display.setCursor(0, 42);
      display.printf("empty max %d", emptyMax);
      display.setCursor(0, 54);
      if (cards) display.printf("last %d  weak %d", passPeak, cardWeak);
      else display.print("no beep = too weak");
      break;

    case RESULT:
      display.printf("empty %d-%d", emptyMin, emptyMax);
      display.setCursor(0, 10);
      display.printf("card  %d-%d", cardWeak, cardStrong);
      display.setCursor(0, 24);
      if (suggest) {
        display.print(high - low >= COMFORT ? "IR_ON  GOOD" : "IR_ON  TIGHT");
        display.setTextSize(2);
        display.setCursor(0, 35);
        display.print(suggest);
        display.setTextSize(1);
        display.setCursor(0, 56);
        display.print("YES: try  NO: redo");
      } else {
        display.setTextSize(2);
        display.print("NO RANGE");
        display.setTextSize(1);
        display.setCursor(0, 44);
        display.print("Shade the IR sensor");
        display.setCursor(0, 56);
        display.print("NO: redo");
      }
      break;

    case TRY:
      display.printf("5 TRY  IR_ON %d", irOn);
      display.setTextSize(3);
      display.setCursor(0, 14);
      display.print(tryCards);
      display.setTextSize(1);
      display.setCursor(64, 14);
      display.print(blocked ? "CARD" : "clear");
      display.setCursor(64, 26);
      display.printf("noise %d", tryNoise);
      display.setCursor(0, 44);
      display.printf("now %d", irValue);
      drawBar();
      break;
  }
  display.display();
}

// ================= 蜂鳴器 =================
void beep(int ms) {
  digitalWrite(BUZZER, HIGH);
  delay(ms);
  digitalWrite(BUZZER, LOW);
}

// ================= 紅外線 =================
void readIr() {
  irValue = 4095 - analogRead(IR_AO);
  holdBuf[holdPos] = irValue;
  holdPos = (holdPos + 1) % HOLD_MS;
}

// 最近 25ms 一直都有達到的強度
int held() {
  int v = 4095;
  for (int i = 0; i < HOLD_MS; i++) v = min(v, holdBuf[i]);
  return v;
}

// ================= 流程 =================
void go(Step s) {
  step = s;
  stepAt = millis();
  switch (s) {
    case LIVE:
      Serial.println("\n[1 LIVE] 紅外線前面不要放牌，按 YES（或輸入 y）開始");
      break;
    case EMPTY:
      Serial.println("\n[2 EMPTY] 量沒牌的數值 5 秒，不要碰");
      emptyMin = 4095;
      emptyMax = 0;
      emptySum = emptyCount = 0;
      break;
    case DEAL:
      Serial.printf("\n[3 DEAL] 像平常一樣發 %d 張牌，一張一張來\n", DEAL_CARDS);
      cards = 0;
      cardWeak = 4095;
      cardStrong = 0;
      passing = false;
      for (int i = 0; i < HOLD_MS; i++) holdBuf[i] = 0;
      break;
    case RESULT:
      break;
    case TRY:
      Serial.printf("\n[5 TRY] 門檻 %d，請發牌看張數對不對（NO 重來）\n", irOn);
      tryCards = tryNoise = 0;
      blocked = false;
      break;
  }
  draw();
}

void showResult() {
  // 下限：主程式要掉到（門檻 - 500）以下才算牌離開，所以門檻要比「沒牌最高」多 500 以上
  low = emptyMax + IR_HYST + MARGIN;
  // 上限：最弱的那張牌也要超過門檻
  high = min(cardWeak - MARGIN, 4090);
  suggest = low <= high ? (low + high) / 2 / 10 * 10 : 0;
  if (suggest && suggest < low) suggest = low;

  Serial.println("\n[4 RESULT] ====================");
  Serial.printf("沒牌：%d～%d\n", emptyMin, emptyMax);
  if (cards) Serial.printf("有牌：%d～%d（%d 張）\n", cardWeak, cardStrong, cards);
  if (suggest) {
    Serial.printf("可用門檻：%d～%d\n", low, high);
    Serial.printf("建議：config.h 改成 const int IR_ON = %d;\n", suggest);
    Serial.printf("或主程式開著時在序列埠輸入 ir%d（重開機就失效）\n", suggest);
    if (high - low < COMFORT) Serial.println("!! 範圍很窄，建議幫紅外線遮光後再量一次");
    Serial.println("按 YES 用這個門檻試發牌");
  } else {
    if (cards) Serial.printf("!! 沒有可用的門檻：至少要 %d，但最弱的牌只允許到 %d\n", low, high);
    else Serial.println("!! 沒有牌的數值就太高了，光線太強");
    Serial.println("   請幫紅外線遮光（避開窗邊、燈光直射），或讓牌靠近一點，再按 NO 重量");
  }
  go(RESULT);
}

void updateEmpty() {
  emptyMin = min(emptyMin, irValue);
  emptyMax = max(emptyMax, irValue);
  emptySum += irValue;
  emptyCount++;
  static int shown = 0;
  int left = (EMPTY_MS - min(EMPTY_MS, millis() - stepAt)) / 1000;
  if (left != shown) { shown = left; draw(); }
  if (millis() - stepAt < EMPTY_MS) return;
  Serial.printf("沒牌：最低 %d、平均 %ld、最高 %d\n", emptyMin, emptySum / emptyCount, emptyMax);
  beep(80);
  if (emptyMax + IR_HYST + 2 * MARGIN > 4090) {   // 光太強，沒牌就快到頂了，不用發牌也知道不行
    cards = 0;
    cardWeak = cardStrong = 0;
    showResult();
  } else go(DEAL);
}

void updateDeal() {
  int v = held();
  unsigned long now = millis();
  if (v >= emptyMax + PASS_ABOVE) {
    if (!passing) { passing = true; passPeak = 0; }
    passPeak = max(passPeak, v);
    passHighAt = now;
    return;
  }
  if (!passing || now - passHighAt < PASS_GAP_MS) return;
  passing = false;
  cards++;
  cardWeak = min(cardWeak, passPeak);
  cardStrong = max(cardStrong, passPeak);
  Serial.printf("第 %d 張：%d\n", cards, passPeak);
  beep(30);
  if (cards >= DEAL_CARDS) showResult();
  else draw();
}

// 跟主程式 irUpdate() 同樣的判斷
void updateTry() {
  unsigned long now = millis();
  if (irValue >= irOn) {
    blockedHighAt = now;
    if (!blocked) { blocked = true; blockedAt = now; }
  } else if (blocked) {
    if (irValue > irOn - IR_HYST) blockedHighAt = now;
    else if (now - blockedHighAt >= IR_CLEAR_MS) {
      blocked = false;
      if (now - blockedAt >= IR_MIN_MS) {
        tryCards++;
        Serial.printf("第 %d 張，擋住 %lu ms\n", tryCards, now - blockedAt);
        beep(30);
      } else tryNoise++;
    }
  }
  static unsigned long drawnAt = 0;
  if (now - drawnAt >= 150) { draw(); drawnAt = millis(); }
}

void pressYes() {
  if (step == LIVE) go(EMPTY);
  else if (step == DEAL && cards >= 3) showResult();   // 不想發滿 10 張可以提早結束
  else if (step == RESULT && suggest) { irOn = suggest; go(TRY); }
}

// ================= 按鈕、序列埠 =================
// 回傳 true = 剛按下
bool pressed(int pin) {
  static unsigned long changedAt[40] = {};
  static bool down[40] = {};
  bool d = digitalRead(pin) == LOW;
  if (d == down[pin] || millis() - changedAt[pin] < 30) return false;
  down[pin] = d;
  changedAt[pin] = millis();
  return d;
}

void handleSerial() {
  static char buf[8];
  static int n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      if (n < (int)sizeof(buf) - 1) buf[n++] = c;
      continue;
    }
    if (n == 0) continue;
    buf[n] = 0;
    n = 0;
    int v = atoi(buf);
    if (buf[0] == 'y') pressYes();
    else if (buf[0] == 'n') go(LIVE);
    else if (v > IR_HYST && v < 4095) { irOn = v; go(TRY); }
    else Serial.println("請輸入 y、n，或 501～4094 的門檻");
  }
}

// ================= 主程式 =================
void setup() {
  Serial.begin(115200);
  pinMode(BTN_YES, INPUT_PULLUP);
  pinMode(BTN_NO, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  analogReadResolution(12);               // 0～4095

  Wire.begin(OLED_SDA, OLED_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);
  go(LIVE);
}

void loop() {
  readIr();
  handleSerial();
  if (pressed(BTN_NO)) go(LIVE);
  if (pressed(BTN_YES)) pressYes();

  static unsigned long liveAt = 0;
  switch (step) {
    case LIVE:
      if (millis() - liveAt >= 150) { draw(); liveAt = millis(); }
      break;
    case EMPTY: updateEmpty(); break;
    case DEAL: updateDeal(); break;
    case RESULT: break;
    case TRY: updateTry(); break;
  }
  delay(1);
}
