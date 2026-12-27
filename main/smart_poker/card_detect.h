// card_detect.h：卡牌偵測模組。紅外線（TCRT5000）＋讀卡機（RC522）認出發出來的是哪一張牌
//
//   發牌盒 →→→ [紅外線] → [讀卡機] →→→ 桌面
//
// 讀卡機天線平常關著，紅外線碰到牌才打開：
//   DET_IDLE    天線關，等紅外線碰到牌
//   DET_ARMED   天線開，等讀卡機讀到；紅外線放開後 0.5 秒還沒讀到 → 警告 NO READ，關天線
//   DET_LEAVING 已經讀到一張，等牌離開讀卡機 → 關天線
// 紅外線碰一次最多算一張；兩張牌之間要有空隙，疊在一起只會算第一張
//
// UID 對照表：優先用 card_register 存在 ESP32（NVS）裡的；沒有滿 52 張就用 card_table.h 的備份，
//             所以換一塊新板子也能直接用
//
// 序列埠：ir 印出紅外線數值；ir3800 把門檻改成 3800（重開機回到 config.h 的 IR_ON）
#pragma once
#include <SPI.h>
#include <MFRC522.h>
#include "card_store.h"
#include "card_table.h"

const int IR_HYST = 500;                    // 掉到（門檻 - 500）以下才算牌離開，避免在門檻附近跳動
const unsigned long IR_CLEAR_MS = 20;       // 而且要持續這麼久
const unsigned long IR_MIN_MS = 30;         // 紅外線亮不到這麼久就當雜訊，不警告
const unsigned long READ_WINDOW_MS = 500;   // 紅外線放開後，最多再等讀卡機多久
const unsigned long RFID_GONE_MS = 120;     // 讀卡機多久沒回應才算牌拿開
const unsigned long RFID_REPEAT_MS = 1500;  // 剛離開的牌這段時間內又讀到，當作手抖，不算
const unsigned long RFID_RETRY_MS = 5000;   // 找不到 RC522 時多久重試一次

enum DetectState { DET_IDLE, DET_ARMED, DET_LEAVING };

MFRC522 rfid(RC522_SS, RC522_RST);
bool rfidOk = false;
DetectState detState = DET_IDLE;
bool armedWhileBusy = false;                // 紅外線亮的時候，上一張還在讀卡機上
unsigned long seenAt = 0;                   // 讀卡機最後一次有回應

int irOn = IR_ON;                           // 門檻（可用序列埠暫時改）
int irValue = 0;                            // 強度＝4095 - AO，越近越大
bool irBlocked = false;                     // 紅外線前面有沒有牌
unsigned long irOnAt = 0, irOffAt = 0, irHighAt = 0;
int readTries = 0;                          // 這張牌試了幾次才讀到（看讀卡順不順）

// ---------- 紅外線 ----------
// 回傳 true = 牌「剛剛」擋住紅外線
bool irUpdate() {
  unsigned long now = millis();
  irValue = 4095 - analogRead(IR_AO);
  if (irValue >= irOn) {
    irHighAt = now;
    if (irBlocked) return false;
    irBlocked = true;
    irOnAt = now;
    readTries = 0;
    return true;
  }
  if (!irBlocked) return false;
  if (irValue > irOn - IR_HYST) irHighAt = now;
  else if (now - irHighAt >= IR_CLEAR_MS) {
    irBlocked = false;
    irOffAt = now;
  }
  return false;
}

// ---------- 讀卡機 ----------
bool rfidConnect() {
  rfid.PCD_Init();
  delay(50);
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);  // 正常 0x91/0x92（相容晶片 0x88、0xB2）
  rfidOk = !(v == 0x00 || v == 0xFF);
  if (!rfidOk) return false;
  Serial.printf("RC522 OK（0x%02X）\n", v);
  // 沒有牌時，函式庫預設要等 25ms 才放棄；改成 5ms（一格 25us × 200），牌很快經過時才來得及多試幾次
  rfid.PCD_WriteRegister(MFRC522::TReloadRegH, 0);
  rfid.PCD_WriteRegister(MFRC522::TReloadRegL, 200);
  rfid.PCD_AntennaOff();
  detState = DET_IDLE;
  return true;
}

// 牌是不是還在讀卡機上（叫醒休眠的牌，看有沒有回應）
bool rfidBusy() {
  byte atqa[2];
  byte size = sizeof(atqa);
  MFRC522::StatusCode s = rfid.PICC_WakeupA(atqa, &size);
  if (s == MFRC522::STATUS_OK || s == MFRC522::STATUS_COLLISION) seenAt = millis();
  return millis() - seenAt < RFID_GONE_MS;
}

// 讀一張新的牌：0~51、CARD_UNKNOWN（沒登錄過）、CARD_NONE（還沒讀到，或剛離開的同一張）
int rfidRead() {
  static CardUid lastUid = {};
  // 已經讀過、休眠中的牌不會回應，所以只會讀到新的
  readTries++;
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return CARD_NONE;
  CardUid u = {};
  u.size = min((int)rfid.uid.size, UID_MAX);
  memcpy(u.bytes, rfid.uid.uidByte, u.size);
  rfid.PICC_HaltA();
  detState = DET_LEAVING;

  unsigned long now = millis();
  bool repeat = memcmp(&u, &lastUid, sizeof(u)) == 0 && now - seenAt < RFID_REPEAT_MS;
  lastUid = u;
  seenAt = now;
  if (repeat) return CARD_NONE;
  snprintf(readInfo, sizeof(readInfo), "（讀卡 %lu ms，試了 %d 次）", now - irOnAt, readTries);

  int id = cardStoreFind(u.bytes, u.size);
  if (id >= 0) return id;
  Serial.print("!! 沒登錄過的卡：");
  for (int i = 0; i < u.size; i++) Serial.printf("%02X", u.bytes[i]);
  Serial.println();
  return CARD_UNKNOWN;
}

// ---------- 給 card_input.h 用的三個函式 ----------
void cardDetectBegin() {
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

  analogReadResolution(12);   // 0～4095
  irUpdate();
  Serial.printf("紅外線現在 %d，門檻 %d\n", irValue, irOn);
  if (irBlocked) Serial.println("!! 沒有牌就超過門檻了，請檢查紅外線前面有沒有東西，或用 ir4050 這樣調高門檻");
}

int cardDetectPoll() {
  static unsigned long retryAt = 0;
  bool irHit = irUpdate();
  unsigned long now = millis();
  if (!rfidOk) {
    if (now - retryAt >= RFID_RETRY_MS) { retryAt = now; rfidConnect(); }
    return CARD_NONE;
  }

  switch (detState) {
    case DET_IDLE:
      if (irHit) {
        rfid.PCD_AntennaOn();
        delay(5);             // 牌靠天線供電，要等它醒來才會回應
        armedWhileBusy = false;
        detState = DET_ARMED;
      }
      break;

    case DET_ARMED: {
      int id = rfidRead();
      if (detState != DET_ARMED) return id;
      if (irBlocked || now - irOffAt <= READ_WINDOW_MS) break;
      // 等不到牌
      if (armedWhileBusy) {   // 其實是上一張被拉回來，不警告，繼續等它離開
        detState = DET_LEAVING;
        seenAt = now;
        break;
      }
      rfid.PCD_AntennaOff();
      detState = DET_IDLE;
      if (irOffAt - irOnAt >= IR_MIN_MS) warn("NO READ", "Slide card again");
      break;
    }

    case DET_LEAVING:
      if (irHit) {            // 上一張還沒走遠，下一張就來了；天線本來就開著
        armedWhileBusy = true;
        detState = DET_ARMED;
      } else if (!rfidBusy()) {
        rfid.PCD_AntennaOff();
        detState = DET_IDLE;
      }
      break;
  }
  return CARD_NONE;
}

bool cardDetectToken(const char* t) {
  if (strncmp(t, "ir", 2) != 0) return false;
  for (const char* p = t + 2; *p; p++) if (!isdigit(*p)) return false;
  if (t[2]) {
    int v = atoi(t + 2);
    if (v <= IR_HYST || v >= 4095) { Serial.println("!! 門檻請用 501～4094，例如 ir3800"); return true; }
    irOn = v;
  }
  Serial.printf("紅外線現在 %d，門檻 %d\n", irValue, irOn);
  return true;
}
