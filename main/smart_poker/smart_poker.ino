// 智慧感應撲克牌系統（Smart NFC Poker Cards）：21 點主程式
//
// 這個檔案只負責把各模組串起來，細節在同資料夾的 .h（Arduino IDE 會顯示成分頁）：
//   config.h            腳位、常數；刷牌輸入方式（序列埠模擬 ↔ RC522）在這裡二選一
//   cards.h             牌面編號、解析、點數
//   game.h              一局流程、莊家規則、結算、復原
//   counting.h          Hi-Lo、爆牌機率、建議（模式二）
//   feedback.h          LED 燈號、蜂鳴器
//   display.h           OLED 畫面
//   card_input.h        刷牌輸入模組的介面 → card_input_serial.h（現在）／card_input_rfid.h（之後）
//   buttons.h           按鈕防彈跳、短按／長按
//   actions.h           動作：刷牌、停牌、復原、切換、洗牌
//   console.h           序列埠指令
//
// 序列埠監控視窗：115200，結尾選「Newline」。打 help 看指令。
// 函式庫：Adafruit SSD1306、Adafruit GFX
#include "config.h"
#include "cards.h"
#include "game.h"
#include "counting.h"
#include "feedback.h"
#include "display.h"
#include "card_input.h"
#include "buttons.h"
#include "actions.h"
#include "console.h"

// 按鈕功能（麵包板由左到右第 1～4 顆）
//   第 1 顆 GPIO32：長按 洗牌重置
//   第 2 顆 GPIO25：短按 停牌
//   第 3 顆 GPIO26：短按 復原上一步
//   第 4 顆 GPIO27：短按 切換主畫面／統計畫面；長按 切換模式一／二（只能在局與局之間）
void handleButtons() {
  for (int i = 0; i < NUM_BTN; i++) {
    BtnEvent e = updateButton(btn[i]);
    if (e == BTN_NONE) continue;
    int n = i + 1;  // 第幾顆
    if (n == 1 && e == BTN_LONG_PRESS) onShuffle();
    if (n == 2 && e == BTN_SHORT_PRESS) onStand();
    if (n == 3 && e == BTN_SHORT_PRESS) onUndo();
    if (n == 4 && e == BTN_SHORT_PRESS) onView();
    if (n == 4 && e == BTN_LONG_PRESS) onMode();
  }
}

void setup() {
  Serial.begin(115200);
  buttonsBegin();
  feedbackBegin();
  displayBegin();
  cardInputBegin();
  delay(300);
  Serial.println("\n=== 智慧感應撲克牌系統：21 點主程式 ===");
#if defined(CARD_INPUT_SERIAL)
  Serial.println("（刷牌輸入：序列埠模擬）");
#endif
  printHelp();
  resetShoe();
  changed();
}

void loop() {
  handleButtons();
  handleSerial();
  onCard(cardInputPoll());
  updateBuzzer();
  displayUpdate();
}
