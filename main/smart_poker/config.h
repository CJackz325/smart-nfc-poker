// config.h：所有腳位、常數都在這裡，改接線只改這個檔案
#pragma once

// ================= 刷牌輸入方式（可以同時開，不用的註解掉） =================
// 實體刷牌（主要）：紅外線碰到牌 → 打開 RC522 讀 NFC，用 UID 對照表認出是哪一張
#define CARD_INPUT_RFID
// 序列埠（備用）：打牌面（KS、TH）或 r 隨機抽一張
#define CARD_INPUT_SERIAL

// ================= 按鈕 =================
// 6×6 輕觸開關，對角兩腳：GPIO ↔ GND（內建上拉，不用電阻）
// 麵包板由左到右第 1～4 顆。功能對應在 smart_poker.ino 的 handleButtons()
const int NUM_BTN = 4;
const int BTN_PINS[NUM_BTN] = { 32, 25, 26, 27 };
const unsigned long DEBOUNCE_MS = 30;     // 防彈跳
const unsigned long LONG_PRESS_MS = 1200; // 長按門檻

// ================= OLED（SSD1306 0.96 吋 128×64，I2C） =================
const int OLED_SDA = 21, OLED_SCL = 22;
const uint8_t OLED_ADDR = 0x3C;

// ================= LED 燈號（結算：綠勝、紅負、黃平） =================
const int LED_RED = 13, LED_YELLOW = 14, LED_GREEN = 33;
// 亮的時候的亮度（PWM 0~255），綠燈比較亮所以調低
const int LED_PWM_R = 255, LED_PWM_Y = 255, LED_PWM_G = 130;

// ================= 有源蜂鳴器 =================
const int BUZZER = 16;

// ================= RC522（刷 NFC 牌） =================
const int RC522_SS = 5, RC522_SCK = 18, RC522_MOSI = 23, RC522_MISO = 19, RC522_RST = 4;

// ================= 紅外線（TCRT5000，在讀卡機前面） =================
const int IR_AO = 35;                     // 只用類比輸出 AO，DO 不用接
const int IR_ON = 3800;                   // 強度（4095 - AO）到這個值就算有牌；沒有牌時約 2200

// ================= 洗牌提醒 =================
const int SHUFFLE_AT = 15;                // 一局結束時剩幾張以下就提醒洗牌
const unsigned long REMIND_SWAP_MS = 1500; // 結算畫面最下面「原因 ↔ 洗牌提醒」多久換一次

// ================= 網路（Wi-Fi 帳號密碼在 secrets.h） =================
const unsigned long WIFI_TRY_MS = 12000;  // 每個 Wi-Fi 最多試多久
const unsigned long WIFI_LOST_MS = 5000;  // 斷線多久才算真的斷線
#define WIFI_TX_POWER WIFI_POWER_11dBm    // 發射功率；離熱點太遠連不上就改 WIFI_POWER_19_5dBm

// ================= 序列埠 =================
const int CLI_GAP = 20;                   // 每次更新先印幾個空行，把舊畫面推上去；視窗比較高就調大
const int CLI_TX_BUFFER = 1024;           // 傳送緩衝區：整個畫面先放進去，在背景慢慢送，不會卡住刷牌

// ================= 其他 =================
const unsigned long WARN_SHOW_MS = 1500;  // 警告畫面顯示多久
