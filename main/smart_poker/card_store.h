// card_store.h：用 UID 查出是哪一張牌。對照表寫在 card_table.h，直接編進程式，不讀 ESP32 的 NVS
//
// 牌的編號跟 cards.h 一樣：花色（S H D C）× 13 + 點數（A 2~9 T J Q K）
#pragma once

const int DECK = 52;
const int UID_MAX = 10;                 // RC522 函式庫的 UID 最長 10 bytes（我們的貼片是 4）

struct CardUid {
  uint8_t size;                         // 0 = 這張牌沒有資料
  uint8_t bytes[UID_MAX];
};

extern const CardUid CARD_TABLE[DECK];  // 在 card_table.h

// UID → 牌的編號 0~51；沒登錄過回傳 -1
int cardStoreFind(const uint8_t* uid, uint8_t size) {
  if (size == 0) return -1;
  for (int i = 0; i < DECK; i++)
    if (CARD_TABLE[i].size == size && memcmp(CARD_TABLE[i].bytes, uid, size) == 0) return i;
  return -1;
}
