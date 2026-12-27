// 智慧感應撲克牌系統（Smart NFC Poker Cards）：21 點主程式
//
// 這個檔案只負責把各模組串起來，細節在同資料夾的 .h（Arduino IDE 會顯示成分頁）：
//   config.h            腳位、常數；刷牌輸入方式（實體 NFC 牌、序列埠）在這裡開關
//   cards.h             牌面編號、解析、點數
//   game.h              一局流程、莊家規則、結算、復原
//   counting.h          Hi-Lo、爆牌機率、建議（提示模式）
//   feedback.h          LED 燈號、蜂鳴器
//   display.h           OLED 畫面
//   card_input.h        刷牌輸入：card_detect.h（紅外線＋NFC，主要）＋card_input_serial.h（打字，備用）
//   card_store.h、card_table.h  52 張牌的 UID 對照表（跟 card_register 裡的一樣）
//   screens.h           標題、選擇、連線頁，斷線詢問，按鈕總入口
//   net.h               Wi-Fi 連線（帳號密碼在 secrets.h，範本是 secrets.example.h）
//   records.h           每局紀錄（記憶體裡最多 200 局）
//   notion.h            把每局存到 Notion、載入歷史紀錄
//   certs.h             連 Notion 用的根憑證
//   json.h              組文字的小工具
//   web.h、web_page.h   網頁伺服器、即時牌局網頁
//   cli.h               序列埠畫面的排版
//   buttons.h           按鈕防彈跳、短按／長按
//   actions.h           動作：刷牌、停牌、復原、切換、洗牌
//   menu.h              選單、YES／NO
//   console.h           序列埠指令
//   speed.h             量主迴圈速度（除錯用）
//
// 序列埠監控視窗：115200，結尾選「Newline」。打 help 看指令。
// 函式庫：Adafruit SSD1306、Adafruit GFX、MFRC522（GithubCommunity）
#include "config.h"
#include "cards.h"
#include "game.h"
#include "counting.h"
#include "feedback.h"
#include "net.h"
#include "json.h"
#include "records.h"
#include "cli.h"
#include "display.h"
#include "card_input.h"
#include "buttons.h"
#include "actions.h"
#include "menu.h"
#include "screens.h"
#include "notion.h"
#include "speed.h"
#include "console.h"
#include "web.h"

// 按鈕功能（麵包板由左到右第 1～4 顆）
//   第 1 顆 GPIO32 YES  ：短按 停牌；結算後＝確定結果；選單裡＝確認（開機的標題、選擇頁見 screens.h）
//   第 2 顆 GPIO25 NO   ：短按 復原上一步；選單裡＝返回
//   第 3 顆 GPIO26 STATS：短按 切換主畫面／統計畫面；選單裡＝往下；長按 顯示／隱藏建議（提示模式）
//   第 4 顆 GPIO27 MENU ：短按 打開選單；選單裡＝往上
void handleButtons() {
  for (int i = 0; i < NUM_BTN; i++) {
    BtnEvent e = updateButton(btn[i]);
    if (e == BTN_NONE) continue;
    ledInput();
    pressButton(i, e == BTN_LONG_PRESS);
  }
}

void setup() {
  Serial.setTxBufferSize(CLI_TX_BUFFER);   // 要在 begin 之前
  Serial.begin(115200);
  recordsBegin();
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
  notionBegin();
}

void loop() {
  speedTick();
  handleButtons();
  handleSerial();
  onCard(cardInputPoll());
  menuUpdate();
  screenUpdate();
  notionUpdate();
  updateBuzzer();
  updateLeds();
  displayUpdate();
  webPublish();
}
