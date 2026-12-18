// 4 顆按鈕測試：防彈跳＋短按／長按 2 秒，結果顯示在序列埠和 OLED
// 接線（6×6 四腳輕觸開關，跨在麵包板中間溝槽上）：
//   每顆按鈕「對角」兩隻腳：一隻接 GPIO，另一隻接 GND（不用電阻，用 ESP32 內建上拉）
//   麵包板由左到右：第 1 顆 → GPIO32、第 2 顆 → GPIO25、第 3 顆 → GPIO26、第 4 顆 → GPIO27
//   （功能還沒定，先叫 BTN1～BTN4）
//   OLED SDA→21、SCL→22、VCC→3V3、GND→GND
//   有源蜂鳴器：+ → GPIO16、- → GND（保留貼紙降音量）；短按嗶 1 聲、長按 2 秒嗶 3 聲
// 函式庫：Adafruit SSD1306、Adafruit GFX
// 序列埠監控視窗設 115200
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// 型別要放在所有函式前面（Arduino 會自動在第一個函式前插入函式宣告）
struct Button {
  int pin;
  bool stable;          // 去彈跳後的狀態（true = 按下）
  bool lastRaw;         // 上一次讀到的原始狀態
  unsigned long changedAt;   // 原始狀態最後一次改變的時間
  unsigned long pressedAt;   // 確定按下的時間
  bool longFired;       // 這次按住是否已經觸發過長按
};
enum BtnEvent { BTN_NONE, BTN_SHORT_PRESS, BTN_LONG_PRESS };

const int NUM_BTN = 4;
const int PINS[NUM_BTN] = { 32, 25, 26, 27 };   // 由左到右：第 1～4 顆
const char* NAMES[NUM_BTN] = { "BTN1", "BTN2", "BTN3", "BTN4" };

const unsigned long DEBOUNCE_MS = 30;    // 彈跳時間
const unsigned long LONG_MS = 2000;      // 長按門檻
const int BUZZER = 16;
const unsigned long BEEP_ON_MS = 80, BEEP_OFF_MS = 80;  // 每聲長度、間隔

// 蜂鳴器（不用 delay，按鈕照樣能即時反應）
int beepsLeft = 0;           // 還要嗶幾聲
bool buzzerOn = false;
unsigned long buzzerAt = 0;  // 上一次切換開關的時間

void beep(int times) {
  beepsLeft = times;
  buzzerOn = false;
  buzzerAt = millis() - BEEP_OFF_MS;  // 立刻開始第一聲
}

void updateBuzzer() {
  unsigned long now = millis();
  if (buzzerOn && now - buzzerAt >= BEEP_ON_MS) {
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

Button btn[NUM_BTN];


int pressCount[NUM_BTN] = { 0 };
String lastEvent = "Press any button";

// 每圈 loop 呼叫一次，回傳這顆按鈕發生的事件
BtnEvent updateButton(Button& b) {
  bool raw = (digitalRead(b.pin) == LOW);  // 內建上拉：按下 = LOW
  unsigned long now = millis();

  if (raw != b.lastRaw) {       // 原始訊號變了，重新計時
    b.lastRaw = raw;
    b.changedAt = now;
  }
  if (now - b.changedAt < DEBOUNCE_MS) return BTN_NONE;  // 還在彈跳，先不理

  if (raw != b.stable) {        // 穩定超過 30ms，才算真的改變
    b.stable = raw;
    if (raw) {                  // 剛按下
      b.pressedAt = now;
      b.longFired = false;
    } else {                    // 剛放開
      if (!b.longFired) return BTN_SHORT_PRESS;  // 沒到 2 秒就放開 = 短按
    }
  }
  // 按住超過 2 秒：立刻觸發長按（不用等放開）
  if (b.stable && !b.longFired && now - b.pressedAt >= LONG_MS) {
    b.longFired = true;
    return BTN_LONG_PRESS;
  }
  return BTN_NONE;
}

void drawScreen() {
  display.clearDisplay();
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(2, 1);
  display.print("BUTTON TEST");
  display.setTextColor(SSD1306_WHITE);

  for (int i = 0; i < NUM_BTN; i++) {
    int y = 13 + i * 10;
    display.setCursor(0, y);
    display.print(PINS[i]);
    display.print(' ');
    display.print(NAMES[i]);
    // 按住時顯示實心方塊，並畫出長按進度條
    if (btn[i].stable) {
      display.fillRect(66, y, 7, 7, SSD1306_WHITE);
      unsigned long held = millis() - btn[i].pressedAt;
      int w = min((unsigned long)40, held * 40 / LONG_MS);
      display.drawRect(78, y, 42, 7, SSD1306_WHITE);
      display.fillRect(79, y + 1, w, 5, SSD1306_WHITE);
    } else {
      display.drawRect(66, y, 7, 7, SSD1306_WHITE);
      display.setCursor(80, y);
      display.print('x');
      display.print(pressCount[i]);
    }
  }
  display.setCursor(0, 55);
  display.print(lastEvent);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  for (int i = 0; i < NUM_BTN; i++) {
    pinMode(PINS[i], INPUT_PULLUP);
    btn[i] = { PINS[i], false, false, 0, 0, false };
  }
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED 找不到");
  }
  display.setTextSize(1);
  Serial.println("按鈕測試開始：短按、長按 2 秒都試試看");
  // 開機時就是 LOW 的腳位，通常是接錯（接到 GND 的兩隻腳是同一側）
  for (int i = 0; i < NUM_BTN; i++) {
    if (digitalRead(PINS[i]) == LOW) {
      Serial.printf("注意：GPIO%d 開機就是按下狀態，檢查按鈕腳位是不是接成同一側\n", PINS[i]);
    }
  }
}

void loop() {
  updateBuzzer();
  for (int i = 0; i < NUM_BTN; i++) {
    BtnEvent e = updateButton(btn[i]);
    if (e == BTN_NONE) continue;
    pressCount[i]++;
    beep(e == BTN_SHORT_PRESS ? 1 : 3);
    const char* kind = (e == BTN_SHORT_PRESS) ? "short" : "LONG";
    lastEvent = String(NAMES[i]) + " " + kind;
    Serial.printf("[%lu ms] 第 %d 顆（GPIO%d）：%s\n", millis(), i + 1, PINS[i],
                  e == BTN_SHORT_PRESS ? "短按" : "長按 2 秒");
  }
  static unsigned long lastDraw = 0;
  if (millis() - lastDraw > 50) {   // 每 50ms 更新一次畫面
    lastDraw = millis();
    drawScreen();
  }
}
