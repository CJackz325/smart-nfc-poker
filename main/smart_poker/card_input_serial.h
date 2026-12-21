// card_input_serial.h：用序列埠模擬刷牌（取代 RC522＋TCRT5000）
//
// 指定牌：KS 5H 10D TC AC（點數 A 2~9 10(或 T) J Q K；花色 S♠ H♥ D♦ C♣；大小寫都可以）
// 隨機牌：r 抽 1 張；r4 連抽 4 張（剛好是開局的 4 張）。只會抽到還在牌盒裡的牌
// 一行可以混著打，用空白隔開，例如：KS r 5H r
// 打好幾張時，每張間隔 CARD_GAP_MS 才送出，像真的一張一張發牌
#pragma once
#include <esp_random.h>  // esp_random()：ESP32 硬體亂數

const int QUEUE_MAX = 52;
const int Q_RANDOM = -100;               // 佇列裡代表「到時候再隨機抽」
const unsigned long CARD_GAP_MS = 350;

int cardQueue[QUEUE_MAX];
int qHead = 0, qCount = 0;
unsigned long lastCardAt = 0;

bool queuePush(int v) {
  if (qCount >= QUEUE_MAX) return false;
  cardQueue[(qHead + qCount) % QUEUE_MAX] = v;
  qCount++;
  return true;
}

// 從牌盒裡還沒發的牌隨機挑一張；牌盒空了回傳 CARD_NONE
int pickRandomCard() {
  int pool[52], n = 0;
  for (int i = 0; i < 52; i++) if (cardInShoe(i)) pool[n++] = i;
  if (n == 0) return CARD_NONE;
  return pool[esp_random() % n];
}

void cardInputBegin() {
  qHead = qCount = 0;
}

int cardInputPoll() {
  if (qCount == 0) return CARD_NONE;
  if (millis() - lastCardAt < CARD_GAP_MS) return CARD_NONE;
  int v = cardQueue[qHead];
  qHead = (qHead + 1) % QUEUE_MAX;
  qCount--;
  lastCardAt = millis();
  if (v == Q_RANDOM) {
    v = pickRandomCard();
    if (v == CARD_NONE) {
      qCount = 0;  // 牌盒空了，剩下的隨機也不用抽了
      warn("EMPTY", "Shuffle the deck");
    }
  }
  return v;
}

bool cardInputToken(const char* t) {
  // 隨機：r、rand、random、r4
  if (strcmp(t, "rand") == 0 || strcmp(t, "random") == 0) t = "r";
  if (t[0] == 'r') {
    const char* p = t + 1;
    for (const char* q = p; *q; q++) if (!isdigit(*q)) return false;
    int n = (*p) ? atoi(p) : 1;
    if (n < 1) n = 1;
    for (int i = 0; i < n; i++) {
      if (!queuePush(Q_RANDOM)) { Serial.println("!! 一次太多張，多的不發"); break; }
    }
    return true;
  }
  // 指定牌面
  int id = parseCard(t);
  if (id == CARD_UNKNOWN) return false;
  if (!queuePush(id)) Serial.println("!! 一次太多張，多的不發");
  return true;
}
