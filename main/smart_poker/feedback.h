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
void beepClick() { beep(1, 15); }         // 選單移動：很短的一聲

void updateLeds() {
  analogWrite(LED_GREEN, isWin() ? LED_PWM_G : 0);
  analogWrite(LED_RED, isLose() ? LED_PWM_R : 0);
  analogWrite(LED_YELLOW, isPush() ? LED_PWM_Y : 0);
}

void feedbackBegin() {
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  updateLeds();
}
