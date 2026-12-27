// console.h：序列埠指令（115200，結尾選「Newline」或「Both NL & CR」）
// 牌面／隨機交給刷牌輸入模組（card_input.h）看，其餘是指令
#pragma once

void printHelp() {
  Serial.print(CLI_LINE);
  Serial.println("  指令（一行可以打好幾個，用空白隔開）");
  Serial.print(CLI_LINE);
#if defined(CARD_INPUT_SERIAL)
  Serial.println("  牌面  KS 5H TD（T=10，花色 S♠ H♥ D♦ C♣）");
  Serial.println("  隨機  r 抽一張   r4 連抽四張（開局）");
#endif
  Serial.println("  按鈕  yes   no   stats   menu（第 1～4 顆）");
  Serial.println("  牌局  stand 停牌   undo 復原   mode 切換模式");
  Serial.println("        shuffle 洗牌   reset 全部重來");
  Serial.println("  設定  hint 建議開關   sound 聲音開關");
#if defined(CARD_INPUT_RFID)
  Serial.println("        ir 看紅外線   ir3800 把門檻改成 3800");
#endif
  Serial.println("  查詢  status 牌局   wifi 網址   speed 速度   help");
  Serial.print(CLI_LINE);
}

void handleToken(char* t) {
  ledInput();
  for (char* p = t; *p; p++) *p = tolower(*p);
  if (strcmp(t, "stand") == 0 || strcmp(t, "s") == 0) onStand();
  else if (strcmp(t, "undo") == 0 || strcmp(t, "u") == 0) onUndo();
  else if (strcmp(t, "view") == 0 || strcmp(t, "stats") == 0) pressButton(BTN_STATS, false);
  else if (strcmp(t, "mode") == 0) onMode();
  else if (strcmp(t, "shuffle") == 0) onShuffle();
  else if (strcmp(t, "reset") == 0) onResetAll();
  else if (strcmp(t, "hint") == 0) onHint();
  else if (strcmp(t, "sound") == 0) onSound();
  else if (strcmp(t, "menu") == 0 || strcmp(t, "m") == 0) pressButton(BTN_MENU, false);
  else if (strcmp(t, "yes") == 0 || strcmp(t, "y") == 0) pressButton(BTN_YES, false);
  else if (strcmp(t, "no") == 0 || strcmp(t, "n") == 0) pressButton(BTN_NO, false);
  else if (strcmp(t, "status") == 0) printState();
  else if (strcmp(t, "wifi") == 0) netPrint();
  else if (strcmp(t, "speed") == 0) speedPrint();
  else if (strcmp(t, "help") == 0 || strcmp(t, "?") == 0) { cliGap(); printHelp(); }
  else if (!cardInputToken(t)) {
    Serial.printf("!! 看不懂「%s」，打 help 看指令\n", t);
    onCard(CARD_UNKNOWN);
  }
}

void handleSerial() {
  static char line[96];
  static int len = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line[len] = 0;
      len = 0;
      char* tok = strtok(line, " ,");
      while (tok) { handleToken(tok); tok = strtok(nullptr, " ,"); }
    } else if (len < (int)sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}
