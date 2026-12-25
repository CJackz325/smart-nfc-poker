// actions.h：所有「動作」（按鈕、序列埠、刷牌共用），每個動作做完會更新燈號、畫面、序列埠
#pragma once

// ---------- 序列埠印出目前狀態 ----------
void serialHand(const char* label, const int* cards, int n, bool hideHole) {
  Serial.print(label);
  for (int i = 0; i < n; i++) {
    if (hideHole && i == 1) Serial.print("?? ");
    else Serial.printf("%c%s ", RANK_CHAR[rankOf(cards[i])], SUIT_UTF8[suitOf(cards[i])]);
  }
  if (n == 0) return;
  if (hideHole && n >= 2) Serial.printf("= %d+?", pointOf(cards[0]) == 1 ? 11 : pointOf(cards[0]));
  else Serial.printf("= %d", handValue(cards, n, nullptr));
}

const char* outcomeText() {
  switch (outcome) {
    case OUT_WIN: return "PLAYER WINS";
    case OUT_BJ_WIN: return "BLACKJACK!";
    case OUT_FIVE_WIN: return "FIVE-CARD WIN（過五關）";
    case OUT_LOSE: return "DEALER WINS";
    case OUT_PUSH: return "PUSH";
    default: return "";
  }
}

void printState() {
  Serial.printf("[#%d Mode %d] %s\n", roundNumber(), mode, PHASE_TXT[phase]);
  serialHand("  P: ", pCards, pN, false);
  Serial.println();
  serialHand("  D: ", dCards, dN, !holeShown);
  Serial.println();
  if (mode == 2) {
    Serial.printf("  RC %+d  TC %+.1f  剩 %d 張\n", runningCount(), trueCount(), cardsLeft());
    if (phase == PH_PLAYER) Serial.printf("  爆牌機率 %d%%  建議 %s\n", bustPercent(), advice());
  } else {
    Serial.printf("  剩 %d 張\n", cardsLeft());
  }
  if (phase == PH_RESULT)
    Serial.printf("  >>> %s（%s）  戰績 W%d L%d P%d\n", outcomeText(), reason, totalWins(), totalLosses(), totalPushes());
}

// 剛進入「差一張過五關」或「結算後該洗牌」時提醒一次（聲音＋序列埠；OLED 畫在 display.h）
void remind() {
  static bool wasFive = false, wasShuffle = false;
  bool five = fiveCardNear(), shuffle = shuffleDue();
  if (five && !wasFive) {
    beepFiveNear();
    Serial.println("  ** 再一張沒爆就過五關！");
  }
  if (shuffle && !wasShuffle) {
    beepShuffleDue();
    Serial.printf("  ** 只剩 %d 張，請洗牌（MENU → Shuffle deck）\n", cardsLeft());
  }
  wasFive = five;
  wasShuffle = shuffle;
}

void changed() {
  dirty = true;
  ledStateChanged();
  printState();
  remind();
}

// ---------- 動作 ----------
void onCard(int id) {
  if (id == CARD_NONE) return;
  ledInput();
  if (menuOpen) { warn("MENU OPEN", "Close menu first"); return; }
  if (id == CARD_UNKNOWN) { warn("UNKNOWN", "Not a card"); return; }
  if (!cardInShoe(id)) { warn("DUPLICATE", "Card already dealt"); return; }
  if (!gameAddCard(id)) { warn("FULL", "Too many cards"); return; }
  beepCard();
  ledOk();
  Serial.printf("<< 刷到 %c%s\n", RANK_CHAR[rankOf(id)], SUIT_UTF8[suitOf(id)]);
  changed();
}

void onStand() {
  if (!gameStand()) { warn("NO STAND", "Not player's turn"); return; }
  Serial.println("<< 停牌");
  changed();
}

void onUndo() {
  if (!gameUndo()) { warn("NO UNDO", "Nothing to undo"); return; }
  Serial.println("<< 復原上一步");
  changed();
}

void onView() {
  statsView = !statsView;
  dirty = true;
}

void onMode() {
  if (!betweenRounds()) { warn("IN ROUND", "Finish round first"); return; }
  mode = (mode == 1) ? 2 : 1;
  Serial.printf("<< 切換到模式 %d\n", mode);
  changed();
}

void onShuffle() {
  resetShoe();
  beepShuffle();
  Serial.println("<< 洗牌：整副牌紀錄清除（Hi-Lo 重算），戰績和局數保留");
  changed();
}

void onResetAll() {
  resetAll();
  beepShuffle();
  Serial.println("<< 全部重來：洗牌＋戰績、局數歸零");
  changed();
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
