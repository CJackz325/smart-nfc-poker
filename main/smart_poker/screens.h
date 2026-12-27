// screens.h：開機到開始玩的畫面（標題 → 選擇 → 連線）、斷線後詢問，還有四顆按鈕的總入口
//
//   標題頁    按任一顆 → 選擇頁
//   選擇頁    第 1 顆＝一般模式，第 2 顆＝提示模式，第 3 顆＝切換線上／離線
//   連線頁    連到才開始玩；連不上：YES＝再試，NO＝返回
//   標題頁或選擇頁直接刷牌 → 一般模式、離線，這張就是第一張
#pragma once

enum { BTN_YES, BTN_NO, BTN_STATS, BTN_MENU };

const unsigned long ASK_AFTER_MS = 3000;   // 結算畫面先看 3 秒，再問要不要重連

bool connectFromGame = false;     // 從遊戲裡進連線頁：返回時回到牌局（離線）
unsigned long resultAt = 0;       // 這一局什麼時候結算的（0 = 還沒）
bool asked = false;               // 這一局問過要不要重連了

bool cardsAllowed() { return screen != SC_CONNECT; }

void goScreen(Screen s) { screen = s; dirty = true; }

void goConnect(bool fromGame) {
  connectFromGame = fromGame;
  menuClose();
  askReconnect = false;
  if (fromGame || netState != NET_JOINED) netConnect();
  goScreen(SC_CONNECT);
}

void startGame(int m) {
  mode = m;
  Serial.printf("<< 開始：%s，%s\n", MODE_NAME[mode], pickOnline ? "線上" : "離線");
  if (pickOnline) { goConnect(false); return; }
  netOff();
  goScreen(SC_GAME);
}

// 刷到牌時先看現在在哪一頁；回傳 false = 這張牌不算
bool screenCard() {
  if (screen == SC_CONNECT) { warn("WAIT", "Connecting Wi-Fi"); return false; }
  if (screen == SC_TITLE || screen == SC_SELECT) {
    pickOnline = false;
    startGame(1);
  }
  askReconnect = false;           // 直接刷下一局 = 略過斷線詢問
  return true;
}

void screenButton(int i) {
  switch (screen) {
    case SC_TITLE:
      pickOnline = true;
      goScreen(SC_SELECT);
      break;
    case SC_SELECT:
      if (i == BTN_YES) startGame(1);
      else if (i == BTN_NO) startGame(2);
      else if (i == BTN_STATS) pickOnline = !pickOnline;
      else return;
      break;
    case SC_CONNECT:
      if (i == BTN_YES && netState == NET_FAILED) netConnect();
      else if (i == BTN_NO) { netOff(); goScreen(connectFromGame ? SC_GAME : SC_SELECT); }
      else return;
      break;
    default: return;
  }
  beepClick();
  dirty = true;
}

// 按鈕（實體按鈕、序列埠共用）
void pressButton(int i, bool isLong) {
  if (warnTitle && screen != SC_GAME) return;
  if (screen != SC_GAME) { screenButton(i); return; }
  if (askReconnect) {
    if (i == BTN_YES) goConnect(true);
    else if (i == BTN_NO) { askReconnect = false; netOff(); beepClick(); dirty = true; }  // 改成離線繼續玩
    return;
  }
  if (isLong) {
    if (i == BTN_STATS && !menuOpen) onHint();
    return;
  }
  if (i == BTN_YES) {
    if (menuOpen && menuIdx == MI_WIFI && menuConfirm) goConnect(true);
    else if (menuOpen && menuIdx == MI_RESET && menuConfirm) { onYes(); statsView = false; goScreen(SC_TITLE); }
    else onYes();
  }
  if (i == BTN_NO) onNo();
  if (i == BTN_STATS) { if (menuOpen) menuMove(1); else onView(); }
  if (i == BTN_MENU) { if (menuOpen) menuMove(-1); else onMenu(); }
}

// loop() 一直呼叫：連上就開始玩；一局結束後發現斷線就問要不要重連
void screenUpdate() {
  if (screen == SC_CONNECT && netState == NET_JOINED) {
    beepCard();
    goScreen(SC_GAME);
  }
  if (phase != PH_RESULT) { resultAt = 0; asked = false; }
  else if (!resultAt) resultAt = millis();
  if (askReconnect && netState != NET_LOST) { askReconnect = false; dirty = true; }   // 自己連回來了
  if (screen == SC_GAME && netState == NET_LOST && resultAt && !asked && !menuOpen
      && millis() - resultAt >= ASK_AFTER_MS) {
    asked = askReconnect = true;
    beepWarn();
    dirty = true;
  }
}
