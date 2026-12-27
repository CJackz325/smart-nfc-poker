// card_input.h：刷牌輸入模組。實體 NFC 牌（主要）和序列埠打字（備用）可以同時用，在 config.h 開關
//
// 主程式只認這三個函式：
//   void cardInputBegin();               setup() 呼叫一次
//   int  cardInputPoll();                loop() 一直呼叫；有新牌回傳 0~51，
//                                        讀到但不認得的牌回傳 CARD_UNKNOWN，沒有新牌回傳 CARD_NONE
//   bool cardInputToken(const char* t);  序列埠打的字先交給它，是它看得懂的（牌面、隨機、ir）就回傳 true
#pragma once

#if !defined(CARD_INPUT_RFID) && !defined(CARD_INPUT_SERIAL)
#error "請在 config.h 至少開一種刷牌輸入方式"
#endif
#if defined(CARD_INPUT_RFID)
#include "card_detect.h"
#endif
#if defined(CARD_INPUT_SERIAL)
#include "card_input_serial.h"
#endif

void cardInputBegin() {
#if defined(CARD_INPUT_RFID)
  cardDetectBegin();
#endif
}

// 實體牌優先；沒刷到牌才看序列埠有沒有排隊中的牌
int cardInputPoll() {
  int id = CARD_NONE;
#if defined(CARD_INPUT_RFID)
  id = cardDetectPoll();
#endif
#if defined(CARD_INPUT_SERIAL)
  if (id == CARD_NONE) id = serialInputPoll();
#endif
  return id;
}

bool cardInputToken(const char* t) {
#if defined(CARD_INPUT_RFID)
  if (cardDetectToken(t)) return true;
#endif
#if defined(CARD_INPUT_SERIAL)
  return serialInputToken(t);
#else
  return false;
#endif
}
