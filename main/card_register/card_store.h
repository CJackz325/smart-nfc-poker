// card_store.h：52 張牌的 UID 對照表，存在 ESP32 內建快閃記憶體（NVS），關機、重新上傳程式都還在
//
// card_register、smart_poker、ir_rc522_test 各放一份相同的檔案：
//   cardStoreLoad() 開機讀一次 → cardStoreFind(uid, size) 查出牌的編號 0~51
// 牌的編號跟 smart_poker/cards.h 一樣：花色（S H D C）× 13 + 點數（A 2~9 T J Q K）
#pragma once
#include <Preferences.h>

const int DECK = 52;
const int UID_MAX = 10;                 // RC522 函式庫的 UID 最長 10 bytes（我們的貼片是 4）

struct CardUid {
  uint8_t size;                         // 0 = 這張牌還沒登錄
  uint8_t bytes[UID_MAX];
};

const char* STORE_NS = "nfc_cards";     // NVS 的命名空間
const char* STORE_KEY = "uids";
CardUid cardTable[DECK];

// 讀出對照表；沒存過就是空表
void cardStoreLoad() {
  memset(cardTable, 0, sizeof(cardTable));
  Preferences p;
  if (!p.begin(STORE_NS, true)) return;  // 第一次使用，還沒有資料
  if (p.getBytesLength(STORE_KEY) == sizeof(cardTable)) p.getBytes(STORE_KEY, cardTable, sizeof(cardTable));
  p.end();
}

// 存進快閃記憶體；失敗回傳 false
bool cardStoreSave() {
  Preferences p;
  if (!p.begin(STORE_NS, false)) return false;
  bool ok = p.putBytes(STORE_KEY, cardTable, sizeof(cardTable)) == sizeof(cardTable);
  p.end();
  return ok;
}

// UID → 牌的編號 0~51；沒登錄過回傳 -1
int cardStoreFind(const uint8_t* uid, uint8_t size) {
  if (size == 0) return -1;
  for (int i = 0; i < DECK; i++)
    if (cardTable[i].size == size && memcmp(cardTable[i].bytes, uid, size) == 0) return i;
  return -1;
}
