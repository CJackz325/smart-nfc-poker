// counting.h：提示模式用的 Hi-Lo 算牌、爆牌機率、建議
#pragma once

// 玩家看得到的牌：之前局的所有牌＋這局的牌，但還沒翻開的暗牌不算
// 只看 pCards／dCards：重播紀錄時，後面才發的牌還沒進手牌，不會提早算進 TC
bool visible(int id) {
  if (shoeUsed[id]) return true;
  for (int i = 0; i < pN; i++) if (pCards[i] == id) return true;
  for (int i = 0; i < dN; i++) if (dCards[i] == id) return i != 1 || holeShown;  // dCards[1] 是暗牌
  return false;
}

int runningCount() {
  int rc = 0;
  for (int i = 0; i < 52; i++) if (visible(i)) rc += hiLoOf(i);
  return rc;
}

int unknownCount() {  // 玩家看不到的牌（牌盒裡＋暗牌）
  int n = 0;
  for (int i = 0; i < 52; i++) if (!visible(i)) n++;
  return n;
}

float trueCount() {
  int u = unknownCount();
  return u > 0 ? runningCount() / (u / 52.0) : 0;
}

// 玩家再要一張會爆的機率（%），用看不到的牌來算
int bustPercent() {
  int unknown = 0, bust = 0;
  for (int i = 0; i < 52; i++) {
    if (visible(i)) continue;
    unknown++;
    pCards[pN] = i;  // 暫時加進手牌試算（陣列多留了一格）
    if (handValue(pCards, pN + 1, nullptr) > 21) bust++;
  }
  return unknown > 0 ? (bust * 100 + unknown / 2) / unknown : 0;
}

// 基本策略（只有要牌／停牌，莊家軟 17 停）
const char* basicAdvice() {
  bool soft;
  int pv = handValue(pCards, pN, &soft);
  int up = pointOf(dCards[0]);
  if (up == 1) up = 11;
  if (soft) {
    if (pv >= 19) return "STAND";
    if (pv == 18) return (up >= 9) ? "HIT" : "STAND";
    return "HIT";
  }
  if (pv >= 17) return "STAND";
  if (pv >= 13) return (up <= 6) ? "STAND" : "HIT";
  if (pv == 12) return (up >= 4 && up <= 6) ? "STAND" : "HIT";
  return "HIT";
}

// Hi-Lo 決策偏移：TC 到達門檻（含）就停牌，低於門檻就要牌
// 門檻取自 Illustrious 18 裡只跟要牌／停牌有關的 10 項；沒列到的情況照基本策略
struct Deviation { int player, dealer, standAt; };
const Deviation DEVIATIONS[] = {
  { 16, 10, 0 }, { 16, 9, 5 }, { 15, 10, 4 },
  { 13, 2, -1 }, { 13, 3, -2 },
  { 12, 2, 3 }, { 12, 3, 2 }, { 12, 4, 0 }, { 12, 5, -2 }, { 12, 6, -1 },
};

// 建議 = 基本策略 + Hi-Lo 決策偏移
const char* advice() {
  bool soft;
  int pv = handValue(pCards, pN, &soft);
  int up = pointOf(dCards[0]);
  if (!soft) {
    long tc10 = lroundf(trueCount() * 10);  // 取到小數一位，跟畫面上的 TC 一致
    for (const Deviation& d : DEVIATIONS)
      if (d.player == pv && d.dealer == up) return tc10 >= d.standAt * 10 ? "STAND" : "HIT";
  }
  return basicAdvice();
}

// 這次的建議是不是因為 TC 才跟基本策略不同
bool adviceByCount() { return strcmp(advice(), basicAdvice()) != 0; }
