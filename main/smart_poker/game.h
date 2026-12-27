// game.h：一局的流程、莊家規則、結算、復原（只有邏輯，不碰螢幕、燈、序列埠）
//
// 規則：單副牌、一位玩家對莊家；發牌順序 玩家→莊家明牌→玩家→莊家暗牌；
//       莊家 17 點以上（含軟 17）停牌；Blackjack 在前兩張就判定；不做分牌、加倍、保險。
#pragma once

enum Phase { PH_WAIT, PH_DEALING, PH_PLAYER, PH_DEALER, PH_RESULT };
enum Outcome { OUT_NO_RESULT, OUT_WIN, OUT_BJ_WIN, OUT_LOSE, OUT_PUSH };

const char* PHASE_TXT[5] = { "READY", "DEALING", "PLAYER TURN", "DEALER TURN", "RESULT" };

const int STAND_EVENT = -1;
const int MAX_HAND = 12, MAX_EVENTS = 40;

// 這一局只記「事件」（每張牌或停牌），狀態都由事件重新推算 → 復原只要刪掉最後一個事件
int events[MAX_EVENTS];
int eventN = 0;

int pCards[MAX_HAND + 1], pN;   // +1：算爆牌機率時暫放試算的牌
int dCards[MAX_HAND], dN;
bool holeShown;                 // 莊家暗牌翻開了沒
Phase phase;
Outcome outcome;
const char* reason = "";        // 結算原因，例如 "Dealer BUST"
bool confirmed = false;         // 這局的結果確定了（已經留下紀錄），不能再復原
int decTotal = 0, decSame = 0;  // 玩家這局做了幾次決定、幾次跟建議一樣

const char* advice();           // 在 counting.h
void roundSaved();              // 在 records.h：留下這局的紀錄

// 整副牌（洗牌後）已結束的局
bool shoeUsed[52];              // 之前的局發過的牌

// 跨洗牌保留，只有重新開機或選單的 Reset all 才歸零
int wins = 0, losses = 0, pushes = 0;
int roundsDone = 0;             // 已經結束的局數（局數流水號用）

int mode = 2;                   // 1 = 一般模式，2 = 提示模式（顯示算牌和建議）
const char* const MODE_NAME[] = { "", "一般模式", "提示模式" };   // Notion 的「模式」選項也要用這兩個名稱

// ---------- 規則 ----------
void settle(Outcome o, const char* why) {
  holeShown = true;
  phase = PH_RESULT;
  outcome = o;
  reason = why;
}

void dealerCheck() {
  int dv = handValue(dCards, dN, nullptr);
  int pv = handValue(pCards, pN, nullptr);
  if (dv > 21) settle(OUT_WIN, "Dealer BUST");
  else if (dv >= 17) {
    if (pv > dv) settle(OUT_WIN, "Higher total");
    else if (pv < dv) settle(OUT_LOSE, "Dealer higher");
    else settle(OUT_PUSH, "Same total");
  }
  // 小於 17：繼續等莊家補牌
}

void doStand() {
  phase = PH_DEALER;
  holeShown = true;  // 翻開暗牌
  dealerCheck();
}

void applyCard(int id) {
  if (phase == PH_WAIT) phase = PH_DEALING;
  if (phase == PH_DEALING) {
    // 玩家 → 莊家明牌 → 玩家 → 莊家暗牌
    if ((pN + dN) % 2 == 0) pCards[pN++] = id; else dCards[dN++] = id;
    if (pN + dN == 4) {
      bool pBJ = handValue(pCards, 2, nullptr) == 21;
      bool dBJ = handValue(dCards, 2, nullptr) == 21;
      if (pBJ && dBJ) settle(OUT_PUSH, "Both Blackjack");
      else if (pBJ) settle(OUT_BJ_WIN, "Blackjack!");
      else if (dBJ) settle(OUT_LOSE, "Dealer Blackjack");
      else phase = PH_PLAYER;
    }
  } else if (phase == PH_PLAYER) {
    if (pN < MAX_HAND) pCards[pN++] = id;
    int pv = handValue(pCards, pN, nullptr);
    if (pv > 21) settle(OUT_LOSE, "Player BUST");
    else if (pv == 21) doStand();  // 剛好 21 自動停牌
  } else if (phase == PH_DEALER) {
    if (dN < MAX_HAND) dCards[dN++] = id;
    dealerCheck();
  }
}

// 從事件重新算出這一局的狀態
void replay() {
  pN = dN = 0;
  holeShown = false;
  phase = PH_WAIT;
  outcome = OUT_NO_RESULT;
  reason = "";
  decTotal = decSame = 0;
  for (int i = 0; i < eventN; i++) {
    if (phase == PH_PLAYER) {   // 要牌或停牌之前，先看建議是什麼
      decTotal++;
      if ((strcmp(advice(), "HIT") == 0) == (events[i] != STAND_EVENT)) decSame++;
    }
    if (events[i] == STAND_EVENT) doStand();
    else applyCard(events[i]);
  }
}

bool inRound(int id) {
  for (int i = 0; i < eventN; i++) if (events[i] == id) return true;
  return false;
}

// 這張牌還在牌盒裡（還沒被發出去）
bool cardInShoe(int id) { return !shoeUsed[id] && !inRound(id); }

int cardsLeft() {
  int n = 0;
  for (int i = 0; i < 52; i++) if (cardInShoe(i)) n++;
  return n;
}

bool isWin() { return phase == PH_RESULT && (outcome == OUT_WIN || outcome == OUT_BJ_WIN); }
bool isLose() { return phase == PH_RESULT && outcome == OUT_LOSE; }
bool isPush() { return phase == PH_RESULT && outcome == OUT_PUSH; }

// 戰績（含這局剛結算的結果）
int totalWins() { return wins + isWin(); }
int totalLosses() { return losses + isLose(); }
int totalPushes() { return pushes + isPush(); }

// 確定這局的結果（按 YES、刷下一局、洗牌、換模式都算），只會留一次紀錄
bool confirmRound() {
  if (phase != PH_RESULT || confirmed) return false;
  confirmed = true;
  roundSaved();
  return true;
}

// 把結束的局存進整副牌紀錄，開新局
void commitRound() {
  confirmRound();
  for (int i = 0; i < eventN; i++) if (events[i] >= 0) shoeUsed[events[i]] = true;
  wins = totalWins();
  losses = totalLosses();
  pushes = totalPushes();
  roundsDone++;
  confirmed = false;
  eventN = 0;
  replay();
}

// 現在是第幾局（還沒開始的話就是下一局的號碼）
int roundNumber() { return roundsDone + 1; }

// 洗牌：清掉整副牌的紀錄（Hi-Lo 重新算），戰績和局數保留
// 已經結算的局照樣算進戰績；打到一半的局直接作廢
void resetShoe() {
  if (phase == PH_RESULT) commitRound();
  for (int i = 0; i < 52; i++) shoeUsed[i] = false;
  eventN = 0;
  replay();
}

// 全部重來：洗牌＋戰績、局數歸零（跟重新開機一樣）
void resetAll() {
  resetShoe();
  wins = losses = pushes = 0;
  roundsDone = 0;
}

// ---------- 給 actions 用的動作，回傳 false 表示不能做 ----------
bool gameAddCard(int id) {
  if (phase == PH_RESULT) commitRound();  // 結算後刷牌 = 下一局第一張
  if (eventN >= MAX_EVENTS) return false;
  events[eventN++] = id;
  replay();
  return true;
}

bool gameStand() {
  if (phase != PH_PLAYER || eventN >= MAX_EVENTS) return false;
  events[eventN++] = STAND_EVENT;
  replay();
  return true;
}

bool gameUndo() {
  if (eventN == 0 || confirmed) return false;  // 新局開始後、結果確定後都不能復原
  eventN--;
  replay();
  return true;
}

bool betweenRounds() { return phase == PH_WAIT || phase == PH_RESULT; }

// ---------- 提醒 ----------
bool shuffleDue() { return betweenRounds() && cardsLeft() <= SHUFFLE_AT; }    // 該洗牌了（打到一半不提醒）
