// cards.h：牌面編號、解析、點數計算
#pragma once

// 牌的編號 0~51：花色 × 13 + 點數索引（0=A, 1~8=2~9, 9=T(10), 10=J, 11=Q, 12=K）
// 特殊值：沒有新牌、看不懂的牌
const int CARD_NONE = -1;
const int CARD_UNKNOWN = -2;

// 點數都用 1 個字元，10 寫成 T
const char RANK_CHAR[14] = "A23456789TJQK";
const char SUIT_LETTER[5] = "SHDC";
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

// 解析 "KS"、"th"、"9D" → 牌編號（固定 2 個字元：點數＋花色）；看不懂回傳 CARD_UNKNOWN
int parseCard(const char* s) {
  if (strlen(s) != 2) return CARD_UNKNOWN;
  const char* r = strchr(RANK_CHAR, toupper(s[0]));
  const char* u = strchr(SUIT_LETTER, toupper(s[1]));
  if (!r || !u || !*r || !*u) return CARD_UNKNOWN;
  return (u - SUIT_LETTER) * 13 + (r - RANK_CHAR);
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
