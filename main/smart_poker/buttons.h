// buttons.h：按鈕防彈跳＋短按／長按（放開才算短按；按住到 LONG_PRESS_MS 觸發長按）
#pragma once

enum BtnEvent { BTN_NONE, BTN_SHORT_PRESS, BTN_LONG_PRESS };

struct Button {
  int pin;
  bool stable;               // 去彈跳後的狀態（true = 按下）
  bool lastRaw;              // 上一次讀到的原始狀態
  bool longFired;            // 這次按住是否已觸發過長按
  unsigned long changedAt;   // 原始狀態最後一次改變的時間
  unsigned long pressedAt;   // 確定按下的時間
};

Button btn[NUM_BTN];

void buttonsBegin() {
  for (int i = 0; i < NUM_BTN; i++) {
    pinMode(BTN_PINS[i], INPUT_PULLUP);
    btn[i] = { BTN_PINS[i], false, false, false, 0, 0 };
  }
}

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
  if (b.stable && !b.longFired && now - b.pressedAt >= LONG_PRESS_MS) {
    b.longFired = true;
    return BTN_LONG_PRESS;
  }
  return BTN_NONE;
}
