// config.h：所有腳位、常數都在這裡，改接線只改這個檔案
#pragma once

// ================= 刷牌輸入方式（二選一） =================
// 序列埠模擬：在序列埠打牌面（KS、10H）或 r 隨機抽一張
#define CARD_INPUT_SERIAL
// 序列埠模擬時，RC522 刷到任何一張卡＝打一次 r（隨機抽一張）；沒接 RC522 就把這行註解掉
#define RC522_TAP_RANDOM
// 實體刷牌：RC522＋TCRT5000（之後寫好 card_input_rfid.h，把上面那行註解掉、打開這行）
// #define CARD_INPUT_RFID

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

// ================= RC522（序列埠模式的「刷卡＝隨機」也用這組） =================
const int RC522_SS = 5, RC522_SCK = 18, RC522_MOSI = 23, RC522_MISO = 19, RC522_RST = 4;
const int IR_DO = 34, IR_AO = 35;

// ================= 其他 =================
const unsigned long WARN_SHOW_MS = 1500;  // 警告畫面顯示多久
