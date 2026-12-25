// feedback.h：LED 燈號、蜂鳴器（不用 delay，按鈕照樣即時反應）
#pragma once

// 蜂鳴器：嗶 times 聲，每聲 onMs，間隔 offMs
bool soundOn = true;   // 選單可以關掉聲音
int beepsLeft = 0;
bool buzzerOn = false;
unsigned long buzzerAt = 0, beepOnMs = 60, beepOffMs = 80;

void beep(int times, unsigned long onMs = 60, unsigned long offMs = 80) {
  if (!soundOn) return;
  beepsLeft = times;
  beepOnMs = onMs;
  beepOffMs = offMs;
  buzzerOn = false;
  digitalWrite(BUZZER, LOW);
  buzzerAt = millis() - offMs;  // 立刻開始第一聲
}

void updateBuzzer() {
  unsigned long now = millis();
  if (buzzerOn && now - buzzerAt >= beepOnMs) {
    digitalWrite(BUZZER, LOW);
    buzzerOn = false;
    buzzerAt = now;
  } else if (!buzzerOn && beepsLeft > 0 && now - buzzerAt >= beepOffMs) {
    digitalWrite(BUZZER, HIGH);
    buzzerOn = true;
    buzzerAt = now;
    beepsLeft--;
  }
}

// 常用的聲音
void beepCard() { beep(1, 40); }          // 刷到牌：短嗶
void beepWarn() { beep(1, 300); }         // 警告：長嗶
void beepShuffle() { beep(3, 80, 80); }   // 洗牌重置：嗶 3 聲
void beepFiveNear() { beep(2, 40, 60); }    // 差一張過五關：短嗶 2 聲
void beepShuffleDue() { beep(2, 250, 150); }  // 該洗牌了：長嗶 2 聲
void beepClick() { beep(1, 15); }         // 選單移動：很短的一聲

// ---------- LED 燈號：恆亮＝現在的狀態，閃爍＝剛發生的事 ----------
// 狀態（恆亮）：黃＝等待刷卡；紅＝不能刷卡（選單打開、牌盒空了）
// 事件（閃爍）：綠閃一下＝刷卡成功；紅快閃＝錯誤（跟 OLED 警告一起）
// 結算（閃到下一個輸入）：贏＝綠閃（Blackjack、過五關閃更快）；輸＝紅閃；平手＝黃閃
extern bool menuOpen;            // 在 display.h

enum LedColor { LC_NONE, LC_RED, LC_YELLOW, LC_GREEN };
const unsigned long OK_FLASH_MS = 200;      // 刷卡成功綠燈亮多久
const unsigned long ERR_FLASH_MS = 1000;    // 錯誤紅燈快閃多久
const unsigned long BLINK_MS = 400;         // 結算閃爍：亮 400、暗 400
const unsigned long FAST_BLINK_MS = 120;    // 快閃（錯誤、Blackjack）

unsigned long okUntil = 0, errUntil = 0;
bool resultSeen = true;   // 結算後有沒有再輸入過（有就停止閃）
bool wasResult = false;

void ledOk() { okUntil = millis() + OK_FLASH_MS; }
void ledError() { errUntil = millis() + ERR_FLASH_MS; }
void ledInput() { resultSeen = true; }      // 任何輸入（按鈕、序列埠、刷卡）都呼叫

// 每次狀態改變後呼叫：剛進入結算就開始閃
void ledStateChanged() {
  bool r = (phase == PH_RESULT);
  if (r && !wasResult) resultSeen = false;
  wasResult = r;
}

void setLed(LedColor c) {
  analogWrite(LED_RED, c == LC_RED ? LED_PWM_R : 0);
  analogWrite(LED_YELLOW, c == LC_YELLOW ? LED_PWM_Y : 0);
  analogWrite(LED_GREEN, c == LC_GREEN ? LED_PWM_G : 0);
}

bool blinkOn(unsigned long period) { return (millis() / period) % 2 == 0; }

// loop() 一直呼叫
void updateLeds() {
  unsigned long now = millis();
  static LedColor last = (LedColor)-1;
  LedColor c;
  if ((long)(errUntil - now) > 0) c = blinkOn(FAST_BLINK_MS) ? LC_RED : LC_NONE;
  else if ((long)(okUntil - now) > 0) c = LC_GREEN;
  else if (phase == PH_RESULT && !resultSeen) {
    LedColor rc = isWin() ? LC_GREEN : isLose() ? LC_RED : LC_YELLOW;
    unsigned long period = (outcome == OUT_BJ_WIN || outcome == OUT_FIVE_WIN) ? FAST_BLINK_MS : BLINK_MS;
    c = blinkOn(period) ? rc : LC_NONE;
  }
  else if (menuOpen || cardsLeft() == 0) c = LC_RED;
  else c = LC_YELLOW;
  if (c != last) { setLed(c); last = c; }
}

void feedbackBegin() {
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  // 開機自我檢查：三個燈一起閃三下
  for (int i = 0; i < 3; i++) {
    analogWrite(LED_RED, LED_PWM_R);
    analogWrite(LED_YELLOW, LED_PWM_Y);
    analogWrite(LED_GREEN, LED_PWM_G);
    delay(200);
    setLed(LC_NONE);
    delay(200);
  }
}
