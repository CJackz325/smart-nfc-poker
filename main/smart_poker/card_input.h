// card_input.h：刷牌輸入模組（序列埠模擬 ↔ RC522 實體刷牌，在 config.h 二選一）
//
// 每個輸入模組都要提供這三個函式，主程式只認這三個，所以換模組不用改其他地方：
//   void cardInputBegin();               setup() 呼叫一次
//   int  cardInputPoll();                loop() 一直呼叫；有新牌回傳 0~51，
//                                        讀到但不認得的牌回傳 CARD_UNKNOWN，沒有新牌回傳 CARD_NONE
//   bool cardInputToken(const char* t);  序列埠打的字先交給它，是它看得懂的（牌面、隨機）就回傳 true
//                                        （RFID 版可以直接 return false，或保留給測試用）
#pragma once

#if defined(CARD_INPUT_SERIAL)
#include "card_input_serial.h"
#elif defined(CARD_INPUT_RFID)
#include "card_input_rfid.h"
#else
#error "請在 config.h 選一種刷牌輸入方式"
#endif
