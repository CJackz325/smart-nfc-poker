// counting.h：模式二用的 Hi-Lo 算牌、爆牌機率、建議
#pragma once

// 玩家看得到的牌：之前局的所有牌＋這局的牌，但還沒翻開的暗牌不算
bool visible(int id) {
  if (shoeUsed[id]) return true;
  if (!inRound(id)) return false;
  if (!holeShown && dN >= 2 && dCards[1] == id) return false;
  return true;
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
// 差一張過五關時：不爆就直接贏，所以爆牌機率不到 60% 都建議要牌
const char* advice() {
  if (fiveCardNear() && bustPercent() < 60) return "HIT";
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
