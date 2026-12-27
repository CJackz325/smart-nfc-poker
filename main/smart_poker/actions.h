// actions.h：所有「動作」（按鈕、序列埠、刷牌共用），每個動作做完會更新燈號、畫面、序列埠
#pragma once

bool screenCard();   // 在 screens.h

// ---------- 序列埠印出目前狀態 ----------
// 一手牌一行：點數在前面，牌在後面，兩家才會對齊
void cliHand(JsonBuf& o, const char* label, const int* cards, int n, bool hideHole) {
  char total[8] = "--";
  if (n >= 2 && hideHole) snprintf(total, sizeof(total), "%d+?", pointOf(cards[0]) == 1 ? 11 : pointOf(cards[0]));
  else if (n > 0) snprintf(total, sizeof(total), "%d", handValue(cards, n, nullptr));
  o.add("  %s  %-5s ", label, total);
  for (int i = 0; i < n; i++) {
    if (hideHole && i == 1) o.add(" ??");
    else o.add(" %c%s", RANK_CHAR[rankOf(cards[i])], SUIT_UTF8[suitOf(cards[i])]);
  }
  o.add("\n");
}

const char* outcomeText() {
  switch (outcome) {
    case OUT_WIN: return "PLAYER WINS";
    case OUT_BJ_WIN: return "BLACKJACK!";
    case OUT_LOSE: return "DEALER WINS";
    case OUT_PUSH: return "PUSH";
    default: return "";
  }
}

// did：剛剛做了什麼，印在最下面；status 指令沒有
// 整個畫面先組好再一次送出，才不會被 Notion 的訊息插進中間
void printState(const char* did = "") {
  static char buf[900];
  static bool first = true;      // 開機第一次不推，才看得到開機訊息
  JsonBuf o = { buf, (int)sizeof(buf), 0 };
  if (!first) cliGap();
  first = false;

  o.add("%s  SMART POKER   第 %d 局   %s   %s\n%s", CLI_LINE, roundNumber(), MODE_NAME[mode], PHASE_TXT[phase], CLI_LINE);
  cliHand(o, "莊家", dCards, dN, !holeShown);
  cliHand(o, "玩家", pCards, pN, false);
  o.add("%s  剩 %d 張", CLI_LINE, cardsLeft());
  if (mode == 2) o.add("   RC %+d   TC %+.1f", runningCount(), trueCount());
  if (mode == 2 && phase == PH_PLAYER) o.add("\n  爆牌機率 %d%%   建議 %s", bustPercent(), advice());
  o.add("\n  戰績 %d 勝 %d 負 %d 平\n", totalWins(), totalLosses(), totalPushes());
  if (phase == PH_RESULT) o.add("%s  >>> %s（%s）\n", CLI_LINE, outcomeText(), reason);
  o.add("%s", CLI_LINE);
  if (*did) o.add("<< %s\n", did);
  Serial.write(buf, o.len);
}

// 剛結算完該洗牌時提醒一次（聲音＋序列埠；OLED 畫在 display.h）
void remind() {
  static bool wasShuffle = false;
  bool shuffle = shuffleDue();
  if (shuffle && !wasShuffle) {
    beepShuffleDue();
    Serial.printf("  ** 只剩 %d 張，請洗牌（MENU → Shuffle deck）\n", cardsLeft());
  }
  wasShuffle = shuffle;
}

void changed(const char* did = "") {
  dirty = true;
  ledStateChanged();
  printState(did);
  remind();
}

// ---------- 動作 ----------
void onCard(int id) {
  if (id == CARD_NONE) return;
  ledInput();
  if (id == CARD_UNKNOWN) { warn("UNKNOWN", "Not a card"); return; }
  if (!screenCard()) return;
  if (menuOpen) { warn("MENU OPEN", "Close menu first"); return; }
  if (!cardInShoe(id)) { warn("DUPLICATE", "Card already dealt"); return; }
  if (!gameAddCard(id)) { warn("FULL", "Too many cards"); return; }
  beepCard();
  ledOk();
  char did[80];
  snprintf(did, sizeof(did), "刷到 %c%s%s", RANK_CHAR[rankOf(id)], SUIT_UTF8[suitOf(id)], readInfo);
  readInfo[0] = 0;
  changed(did);
}

void onStand() {
  if (!gameStand()) { warn("NO STAND", "Not player's turn"); return; }
  changed("停牌");
}

// 結算後按 YES：確定結果，留下紀錄並上傳
void onConfirm() {
  if (!confirmRound()) return;
  beepCard();
  ledOk();
  Serial.println("<< 確定結果");
  dirty = true;
}

void onUndo() {
  if (confirmed) { warn("NO UNDO", "Round is saved"); return; }
  if (!gameUndo()) { warn("NO UNDO", "Nothing to undo"); return; }
  changed("復原上一步");
}

void onView() {
  statsView = !statsView;
  dirty = true;
}

void onMode() {
  if (!betweenRounds()) { warn("IN ROUND", "Finish round first"); return; }
  confirmRound();       // 剛結算的局先用原本的模式記下來
  mode = (mode == 1) ? 2 : 1;
  changed(mode == 1 ? "切換到一般模式" : "切換到提示模式");
}

void onShuffle() {
  resetShoe();
  beepShuffle();
  changed("洗牌：整副牌紀錄清除（Hi-Lo 重算），戰績和局數保留");
}

void onResetAll() {
  resetAll();
  beepShuffle();
  changed("全部重來：洗牌＋戰績、局數歸零");
}

void onHint() {
  showHint = !showHint;
  Serial.printf("<< 建議 %s\n", showHint ? "顯示" : "隱藏");
  dirty = true;
}

void onSound() {
  soundOn = !soundOn;
  if (!soundOn) { beepsLeft = 0; digitalWrite(BUZZER, LOW); }
  Serial.printf("<< 聲音 %s\n", soundOn ? "開" : "關");
  dirty = true;
}
