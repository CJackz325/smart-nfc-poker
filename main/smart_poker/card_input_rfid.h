// card_input_rfid.h：RC522 刷實體 NFC 牌，用 UID 對照表認出是哪一張
//
// 對照表：優先用 card_register 存在 ESP32（NVS）裡的；沒有滿 52 張就用 card_table.h 的備份，
//         所以換一塊新板子也能直接用
// 一張一張刷：放上去 → 嗶 → 拿開 → 下一張。前一張沒拿開之前不會讀下一張
#pragma once
#include <SPI.h>
#include <MFRC522.h>
#include "card_store.h"
#include "card_table.h"

const unsigned long RFID_SCAN_MS = 40;     // 多久看一次有沒有卡
const int RFID_GONE_COUNT = 3;             // 連續幾次沒回應才算卡片拿開了
const unsigned long RFID_REPEAT_MS = 1500; // 拿開後這段時間內又讀到同一張，當作手抖，不算
const unsigned long RFID_RETRY_MS = 5000;  // 找不到 RC522 時多久重試一次

MFRC522 rfid(RC522_SS, RC522_RST);
bool rfidOk = false;

bool rfidConnect() {
  rfid.PCD_Init();
  delay(50);
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);  // 正常 0x91/0x92（相容晶片 0x88、0xB2）
  rfidOk = !(v == 0x00 || v == 0xFF);
  if (rfidOk) Serial.printf("RC522 OK（0x%02X）\n", v);
  return rfidOk;
}

void rfidInputBegin() {
  cardStoreLoad();
  int n = 0;
  for (int i = 0; i < DECK; i++) if (cardTable[i].size) n++;
  if (n == DECK) {
    Serial.println("UID 對照表：用板子裡登錄的 52 張");
  } else {
    memcpy(cardTable, CARD_TABLE, sizeof(cardTable));
    Serial.printf("UID 對照表：板子裡只有 %d 張，改用 card_table.h 的備份\n", n);
  }
  SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI, RC522_SS);
  if (!rfidConnect()) Serial.println("!! 找不到 RC522，請檢查接線（會自動重試，先用序列埠也可以）");
}

int rfidInputPoll() {
  static unsigned long scanAt = 0, retryAt = 0, lastSeenAt = 0;
  static CardUid lastUid = {};
  static bool onReader = false;
  static int misses = 0;
  unsigned long now = millis();

  if (!rfidOk) {
    if (now - retryAt >= RFID_RETRY_MS) { retryAt = now; rfidConnect(); }
    return CARD_NONE;
  }
  if (now - scanAt < RFID_SCAN_MS) return CARD_NONE;
  scanAt = now;

  if (onReader) {
    // 等卡片拿開：叫醒休眠中的卡，連續幾次都沒回應才算拿開
    byte atqa[2];
    byte size = sizeof(atqa);
    MFRC522::StatusCode s = rfid.PICC_WakeupA(atqa, &size);
    if (s == MFRC522::STATUS_OK || s == MFRC522::STATUS_COLLISION) { misses = 0; lastSeenAt = now; }
    else if (++misses >= RFID_GONE_COUNT) onReader = false;
    return CARD_NONE;
  }

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return CARD_NONE;
  CardUid u = {};
  u.size = min((int)rfid.uid.size, UID_MAX);
  memcpy(u.bytes, rfid.uid.uidByte, u.size);
  rfid.PICC_HaltA();
  onReader = true;
  misses = 0;
  bool repeat = memcmp(&u, &lastUid, sizeof(u)) == 0 && now - lastSeenAt < RFID_REPEAT_MS;
  lastUid = u;
  lastSeenAt = now;
  if (repeat) return CARD_NONE;

  int id = cardStoreFind(u.bytes, u.size);
  if (id >= 0) return id;
  Serial.print("!! 沒登錄過的卡：");
  for (int i = 0; i < u.size; i++) Serial.printf("%02X", u.bytes[i]);
  Serial.println();
  return CARD_UNKNOWN;
}
