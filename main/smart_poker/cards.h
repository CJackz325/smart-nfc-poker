// cards.h：牌面編號、解析、點數計算
#pragma once

// 牌的編號 0~51：花色 × 13 + 點數索引（0=A, 1~8=2~9, 9=10, 10=J, 11=Q, 12=K）
// 特殊值：沒有新牌、看不懂的牌
const int CARD_NONE = -1;
const int CARD_UNKNOWN = -2;

const char* RANK_TXT[13] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" };
const char SUIT_LETTER[4] = { 'S', 'H', 'D', 'C' };
const char SUIT_CP437[4] = { 6, 3, 4, 5 };              // OLED 用的 ♠♥♦♣
const char* SUIT_UTF8[4] = { "♠", "♥", "♦", "♣" };      // 序列埠用

int rankOf(int id) { return id % 13; }
int suitOf(int id) { return id / 13; }
int pointOf(int id) { int r = rankOf(id); return r == 0 ? 1 : (r >= 9 ? 10 : r + 1); }  // A 先算 1

int hiLoOf(int id) {
  int p = pointOf(id);
  if (p >= 2 && p <= 6) return +1;
  if (p >= 7 && p <= 9) return 0;
  return -1;  // 10、J、Q、K、A
}

// 解析 "KS"、"10h"、"TC" → 牌編號；看不懂回傳 CARD_UNKNOWN
int parseCard(const char* s) {
  int len = strlen(s);
  if (len < 2 || len > 3) return CARD_UNKNOWN;
  char suitCh = toupper(s[len - 1]);
  int suit = -1;
  for (int i = 0; i < 4; i++) if (SUIT_LETTER[i] == suitCh) suit = i;
  if (suit < 0) return CARD_UNKNOWN;
  char r[3] = { 0 };
  for (int i = 0; i < len - 1; i++) r[i] = toupper(s[i]);
  int rank = -1;
  if (strcmp(r, "T") == 0 || strcmp(r, "10") == 0) rank = 9;
  else if (len == 2) {
    const char* order = "A23456789JQK";
    const int idx[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12 };
    const char* p = strchr(order, r[0]);
    if (p) rank = idx[p - order];
  }
  if (rank < 0) return CARD_UNKNOWN;
  return suit * 13 + rank;
}

// 手牌點數：A 先算 1，有 A 且加 10 不爆就算 11（軟牌）
int handValue(const int* cards, int n, bool* soft) {
  int sum = 0, aces = 0;
  for (int i = 0; i < n; i++) {
    sum += pointOf(cards[i]);
    if (rankOf(cards[i]) == 0) aces++;
  }
  bool s = (aces > 0 && sum + 10 <= 21);
  if (soft) *soft = s;
  return s ? sum + 10 : sum;
}
