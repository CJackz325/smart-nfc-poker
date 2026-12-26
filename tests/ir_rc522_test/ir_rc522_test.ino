// 紅外線＋讀卡機合併測試：讀卡機平常關著，紅外線碰到牌才打開
//
//   發牌盒 →→→ [紅外線 TCRT5000] → [讀卡機 RC522] →→→ 桌面
//
//   正向（左 → 右）：紅外線看到牌 → 打開讀卡機天線 → 讀到 → OK，張數 +1 → 牌離開後關掉天線
//   只碰到讀卡機（例如從右邊伸進來）：天線是關的，不會有任何反應
//   限制：牌從右邊一路拉過紅外線，還是會被讀到（主程式會用「這張牌發過了」擋掉）
//   漏讀：紅外線看到東西，讀卡機卻沒讀到 → MISS（牌太快、太高，或只是手指經過）
//   紅外線一直被擋著：2 秒沒讀到牌就關掉天線，要放開再碰一次才會重開
//
// 接線（跟主程式一樣）：
//   TCRT5000 VCC→3V3、GND→GND、AO→GPIO35（DO 不用）
//   RC522    SDA(SS)→5、SCK→18、MOSI→23、MISO→19、RST→4、3.3V→3V3（不可接 5V）、GND→GND
//   OLED     SDA→21、SCL→22；LED 紅13 黃14 綠33；蜂鳴器 16
// 函式庫：MFRC522（GithubCommunity）、Adafruit SSD1306、Adafruit GFX
//
// 序列埠監控視窗（115200）可以輸入：
//   數字（例如 3800）→ 改紅外線門檻，重開機會回到預設值
//   r → 次數歸零
//
// 一次發一張：兩張牌要有空隙，疊在一起經過只會算第一張
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "card_table.h"   // 52 張牌的 UID 對照表（跟主程式同一份）

// ================= 腳位 =================
const int IR_AO = 35;
const int RC522_SS = 5, RC522_SCK = 18, RC522_MOSI = 23, RC522_MISO = 19, RC522_RST = 4;
const int OLED_SDA = 21, OLED_SCL = 22;
const int LED_RED = 13, LED_YELLOW = 14, LED_GREEN = 33;
const int BUZZER = 16;

// ================= 可以調的數值 =================
// 紅外線強度＝4095 - AO，越近越大。沒有牌時約 2200（前面的塑膠片會反射一點）
int irOn = 4000;                          // 到這個值就算有牌
const int IR_HYST = 500;                  // 掉到（門檻 - 500）以下才算牌離開，避免在門檻附近跳動
const unsigned long IR_CLEAR_MS = 20;     // 而且要持續這麼久
const unsigned long READ_WINDOW_MS = 500; // 牌離開紅外線後，最多再等讀卡機多久
const unsigned long ARM_MAX_MS = 2000;    // 紅外線一直被擋著（例如手指），最多開天線這麼久
const unsigned long IR_MIN_MS = 30;       // 紅外線亮不到這麼久就當雜訊，不算漏讀
const unsigned long GONE_MS = 120;        // 讀卡機多久沒回應才算牌拿開

// ================= 狀態 =================
enum State {
  ST_IDLE,      // 等牌，讀卡機天線關
  ST_ARMED,     // 紅外線看到牌，天線開，等讀卡機讀到
  ST_LEAVING    // 已經算進去，等牌離開讀卡機（天線還開著，才知道牌走了沒）
};
enum Result { RES_NONE, RES_OK, RES_MISS };

MFRC522 rfid(RC522_SS, RC522_RST);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

State state = ST_IDLE;
Result lastResult = RES_NONE;
int lastCard = -1;                        // 0~51；-1 = 還沒讀到或不認得
int okCount = 0, missCount = 0;

int irValue = 0;                          // 現在的強度
int irPeak = 0;                           // 最近 1.5 秒的最高值（看牌經過時衝到多少）
unsigned long irPeakAt = 0;
bool irBlocked = false;                   // 紅外線前面有沒有牌
unsigned long irOnAt = 0, irOffAt = 0;    // 開始擋住、離開的時間
unsigned long irLastHighAt = 0;

unsigned long seenAt = 0;                 // 讀卡機最後一次有回應
bool armedWhileBusy = false;              // 紅外線亮的時候，上一張還在讀卡機上

const char RANK_CHAR[14] = "A23456789TJQK";
const char* SUIT_UTF8[4] = { "♠", "♥", "♦", "♣" };
const char SUIT_OLED[4] = { 6, 3, 4, 5 };  // OLED 字型裡的 ♠♥♦♣

// ================= OLED：放在另一顆核心畫 =================
// 畫一次約 25ms，如果跟感測放在一起，牌很快經過時會來不及讀
struct View {
  State state;
  Result result;
  int card, ok, miss, ir, peak, threshold;
};
View view = {};
portMUX_TYPE viewMux = portMUX_INITIALIZER_UNLOCKED;

void publishView() {
  portENTER_CRITICAL(&viewMux);
  view = { state, lastResult, lastCard, okCount, missCount, irValue, irPeak, irOn };
  portEXIT_CRITICAL(&viewMux);
}

void drawView(const View& v) {
  bool nfc = v.state != ST_IDLE;
  display.clearDisplay();

  // 最上面整條：讀卡機天線的開關。開＝整條全亮黑字，關＝只有外框
  if (nfc) display.fillRect(0, 0, 128, 17, SSD1306_WHITE);
  else display.drawRect(0, 0, 128, 17, SSD1306_WHITE);
  display.setTextColor(nfc ? SSD1306_BLACK : SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(nfc ? 28 : 22, 2);
  display.print(nfc ? "NFC ON" : "NFC OFF");
  display.setTextColor(SSD1306_WHITE);

  // 中間大字：上一次的結果；紅外線剛看到牌時顯示 IR...
  display.setTextSize(3);
  display.setCursor(0, 21);
  if (v.state == ST_ARMED) display.print("IR...");
  else if (v.result == RES_OK) {
    display.print("OK ");
    if (v.card >= 0) {
      if (v.card % 13 == 9) display.print("10");
      else display.print(RANK_CHAR[v.card % 13]);
      display.write(SUIT_OLED[v.card / 13]);
    } else display.print("??");
  }
  else if (v.result == RES_MISS) display.print("MISS");
  else display.print("READY");

  // 下面：次數、紅外線最近最高值、長條圖（直線＝門檻）
  display.setTextSize(1);
  display.setCursor(0, 46);
  display.printf("OK:%d MISS:%d", v.ok, v.miss);
  display.setCursor(86, 46);
  display.printf("IR %4d", v.peak);
  display.drawRect(0, 56, 128, 8, SSD1306_WHITE);
  display.fillRect(0, 58, v.ir * 128L / 4096, 4, SSD1306_WHITE);
  display.drawFastVLine(v.threshold * 128L / 4096, 55, 9, SSD1306_WHITE);
  display.display();
}

void oledTask(void*) {
  for (;;) {
    View v;
    portENTER_CRITICAL(&viewMux);
    v = view;
    portEXIT_CRITICAL(&viewMux);
    drawView(v);
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ================= 蜂鳴器、LED（不用 delay，才不會漏看牌） =================
int beepsLeft = 0;
bool buzzerOn = false;
unsigned long buzzerAt = 0, beepMs = 40;

void beep(int times, unsigned long ms) {
  beepsLeft = times;
  beepMs = ms;
  buzzerOn = false;
  digitalWrite(BUZZER, LOW);
  buzzerAt = millis() - 80;   // 馬上開始第一聲
}

void updateBuzzer() {
  unsigned long now = millis();
  if (buzzerOn && now - buzzerAt >= beepMs) {
    digitalWrite(BUZZER, LOW);
    buzzerOn = false;
    buzzerAt = now;
  } else if (!buzzerOn && beepsLeft > 0 && now - buzzerAt >= 80) {
    digitalWrite(BUZZER, HIGH);
    buzzerOn = true;
    buzzerAt = now;
    beepsLeft--;
  }
}

// 黃＝紅外線看到牌，等讀卡；綠＝算進去；紅＝漏讀
void updateLeds() {
  digitalWrite(LED_YELLOW, state == ST_ARMED);
  digitalWrite(LED_GREEN, state == ST_LEAVING);
  digitalWrite(LED_RED, state == ST_IDLE && lastResult == RES_MISS);
}

// ================= 紅外線 =================
// 回傳 true = 牌「剛剛」擋住紅外線
bool updateIr() {
  unsigned long now = millis();
  irValue = 4095 - analogRead(IR_AO);
  if (irValue >= irPeak || now - irPeakAt > 1500) { irPeak = irValue; irPeakAt = now; }

  if (irValue >= irOn) {
    irLastHighAt = now;
    if (!irBlocked) {
      irBlocked = true;
      irOnAt = now;
      return true;
    }
  } else if (irBlocked) {
    if (irValue > irOn - IR_HYST) irLastHighAt = now;
    else if (now - irLastHighAt >= IR_CLEAR_MS) {
      irBlocked = false;
      irOffAt = now;
    }
  }
  return false;
}

// ================= 讀卡機 =================
// 開關 RC522 的天線：關掉時晶片還醒著，只是不發射，所以再打開很快
void nfcOn() {
  rfid.PCD_AntennaOn();
  delay(5);                   // 牌靠天線供電，要等它醒來才會回應
}
void nfcOff() { rfid.PCD_AntennaOff(); }

// 有沒有「新的」牌（已經讀過、休眠中的牌不會回應）
bool newCardOnReader() {
  if (!rfid.PICC_IsNewCardPresent()) return false;
  seenAt = millis();
  return true;
}

// 讀出是哪一張，存進 lastCard；讀失敗回傳 false，下一圈再試
bool readCard() {
  if (!rfid.PICC_ReadCardSerial()) return false;
  seenAt = millis();
  lastCard = cardStoreFind(rfid.uid.uidByte, rfid.uid.size);
  rfid.PICC_HaltA();          // 讓這張牌休眠，不會重複讀
  return true;
}

// 牌是不是還在讀卡機上（叫醒休眠的牌，看有沒有回應）
bool readerBusy() {
  byte atqa[2];
  byte size = sizeof(atqa);
  MFRC522::StatusCode s = rfid.PICC_WakeupA(atqa, &size);
  if (s == MFRC522::STATUS_OK || s == MFRC522::STATUS_COLLISION) seenAt = millis();
  return millis() - seenAt < GONE_MS;
}

// ================= 流程 =================
void printCard() {
  if (lastCard >= 0) {
    if (lastCard % 13 == 9) Serial.printf("%s10", SUIT_UTF8[lastCard / 13]);
    else Serial.printf("%s%c", SUIT_UTF8[lastCard / 13], RANK_CHAR[lastCard % 13]);
    return;
  }
  Serial.print("不認得的卡 ");
  for (int i = 0; i < rfid.uid.size; i++) Serial.printf("%02X", rfid.uid.uidByte[i]);
}

void arm(bool busy) {
  state = ST_ARMED;
  armedWhileBusy = busy;
  if (!busy) nfcOn();         // 上一張還在的話，天線本來就開著
}

void goIdle() {
  nfcOff();
  state = ST_IDLE;
}

void acceptCard() {
  okCount++;
  lastResult = RES_OK;
  state = ST_LEAVING;
  beep(1, 40);
  Serial.printf("[OK %d] ", okCount);
  printCard();
  Serial.printf("  紅外線碰到後 %lu ms 讀到，紅外線最高 %d\n", millis() - irOnAt, irPeak);
}

// 等不到牌：關掉天線。blockedMs = 紅外線被擋了多久
void endWithoutRead(unsigned long blockedMs) {
  if (armedWhileBusy) {
    state = ST_LEAVING;       // 上一張可能還在讀卡機上，先等它離開
    seenAt = millis();
    Serial.println("（紅外線又亮了一次，但沒有新牌，可能是上一張被拉回來）");
    return;
  }
  goIdle();
  if (blockedMs < IR_MIN_MS) return;   // 太短，當雜訊
  missCount++;
  lastResult = RES_MISS;
  beep(2, 80);
  Serial.printf("[漏讀 %d] 紅外線看到東西 %lu ms，但讀卡機沒讀到\n", missCount, blockedMs);
}

void updateState(bool irRising) {
  unsigned long now = millis();
  switch (state) {
    case ST_IDLE:
      if (irRising) arm(false);
      break;

    case ST_ARMED:
      if (newCardOnReader() && readCard()) acceptCard();
      else if (!irBlocked && now - irOffAt > READ_WINDOW_MS) endWithoutRead(irOffAt - irOnAt);
      else if (irBlocked && now - irOnAt > ARM_MAX_MS) endWithoutRead(now - irOnAt);
      break;

    case ST_LEAVING:
      if (irRising) arm(true);                       // 上一張還沒走遠，下一張就來了
      else if (!readerBusy()) goIdle();              // 紅外線還被擋著也關，放開再碰才會重開
      break;
  }
}

// ================= 序列埠指令 =================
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
    if (buf[0] == 'r') {
      okCount = missCount = 0;
      lastResult = RES_NONE;
      Serial.println("次數歸零");
      continue;
    }
    int v = atoi(buf);
    if (v > IR_HYST && v < 4095) {
      irOn = v;
      Serial.printf("紅外線門檻改成 %d\n", irOn);
    } else Serial.println("請輸入 501～4094 的數字，或 r 歸零");
  }
}

// ================= 主程式 =================
void setup() {
  Serial.begin(115200);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  analogReadResolution(12);   // 0～4095
  delay(500);

  Wire.begin(OLED_SDA, OLED_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  memcpy(cardTable, CARD_TABLE, sizeof(cardTable));

  SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI, RC522_SS);
  rfid.PCD_Init();
  delay(50);
  byte ver = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.printf("\nRC522 版本 0x%02X\n", ver);
  if (ver == 0x00 || ver == 0xFF) {
    Serial.println("找不到 RC522，請檢查接線後按 EN 重開");
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.print("RC522\nNOT FOUND");
    display.display();
    while (true) delay(1000);
  }
  // 沒有牌時，函式庫預設要等 25ms 才放棄；改成 5ms，牌很快經過時才來得及多試幾次
  // （計時器一格 25us，200 格 = 5ms）
  rfid.PCD_WriteRegister(MFRC522::TReloadRegH, 0);
  rfid.PCD_WriteRegister(MFRC522::TReloadRegL, 200);
  nfcOff();

  updateIr();
  Serial.printf("紅外線現在 %d，門檻 %d\n", irValue, irOn);
  if (irBlocked) Serial.println("!! 沒有牌就超過門檻了，請輸入更大的數字，或檢查紅外線前面有沒有東西");
  Serial.println("開始測試：從左邊發牌應該是 OK；只碰讀卡機應該沒反應");

  publishView();
  xTaskCreatePinnedToCore(oledTask, "oled", 4096, NULL, 1, NULL, 0);
}

void loop() {
  handleSerial();
  bool irRising = updateIr();
  updateState(irRising);
  updateBuzzer();
  updateLeds();
  publishView();
  delay(1);
}
