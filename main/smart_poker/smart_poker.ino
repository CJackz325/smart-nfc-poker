// 智慧感應撲克牌系統（Smart NFC Poker Cards）：21 點主程式
//
// 這個檔案只負責把各模組串起來，細節在同資料夾的 .h（Arduino IDE 會顯示成分頁）：
//   config.h            腳位、常數；刷牌輸入方式（實體 NFC 牌、序列埠）在這裡開關
//   cards.h             牌面編號、解析、點數
//   game.h              一局流程、莊家規則、結算、復原
//   counting.h          Hi-Lo、爆牌機率、建議（模式二）
//   feedback.h          LED 燈號、蜂鳴器
//   display.h           OLED 畫面
//   card_input.h        刷牌輸入：card_detect.h（紅外線＋NFC，主要）＋card_input_serial.h（打字，備用）
//   card_store.h、card_table.h  52 張牌的 UID 對照表（跟 card_register 裡的一樣）
//   net.h               Wi-Fi 連線、備用熱點（帳號密碼在 secrets.h，範本是 secrets.example.h）
//   web.h、web_page.h   網頁伺服器、即時牌局網頁
//   buttons.h           按鈕防彈跳、短按／長按
//   actions.h           動作：刷牌、停牌、復原、切換、洗牌
//   menu.h              選單、YES／NO
//   console.h           序列埠指令
//
// 序列埠監控視窗：115200，結尾選「Newline」。打 help 看指令。
// 函式庫：Adafruit SSD1306、Adafruit GFX、MFRC522（GithubCommunity）
#include "config.h"
#include "cards.h"
#include "game.h"
#include "counting.h"
#include "feedback.h"
#include "net.h"
#include "display.h"
#include "card_input.h"
#include "buttons.h"
#include "actions.h"
#include "menu.h"
#include "console.h"
#include "web.h"

// 按鈕功能（麵包板由左到右第 1～4 顆）
//   第 1 顆 GPIO32 YES  ：短按 停牌；選單裡＝確認
//   第 2 顆 GPIO25 NO   ：短按 復原上一步；選單裡＝返回
//   第 3 顆 GPIO26 STATS：短按 切換主畫面／統計畫面；長按 顯示／隱藏建議（模式二）
//   第 4 顆 GPIO27 MENU ：短按 打開選單／選單裡換下一個
enum { BTN_YES, BTN_NO, BTN_STATS, BTN_MENU };

void handleButtons() {
  for (int i = 0; i < NUM_BTN; i++) {
    BtnEvent e = updateButton(btn[i]);
    if (e == BTN_NONE) continue;
    ledInput();
    if (i == BTN_YES && e == BTN_SHORT_PRESS) onYes();
    if (i == BTN_NO && e == BTN_SHORT_PRESS) onNo();
    if (i == BTN_STATS && e == BTN_SHORT_PRESS) onView();
    if (i == BTN_STATS && e == BTN_LONG_PRESS) onHint();
    if (i == BTN_MENU && e == BTN_SHORT_PRESS) onMenu();
  }
}

void setup() {
  Serial.begin(115200);
  buttonsBegin();
  feedbackBegin();
  displayBegin();
  delay(300);
  Serial.println("\n=== 智慧感應撲克牌系統：21 點主程式 ===");
  cardInputBegin();
  printHelp();
  resetAll();
  changed();
  webBegin();
}

void loop() {
  handleButtons();
  handleSerial();
  onCard(cardInputPoll());
  menuUpdate();
  updateBuzzer();
  updateLeds();
  displayUpdate();
  webPublish();
}
