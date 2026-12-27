// menu.h：選單＋YES／NO 按鈕的意思
//
// MENU：打開選單；選單裡＝往上；STATS：選單裡＝往下
// YES：選單裡＝執行／確認；玩家回合＝停牌；結算後＝確定結果（之後不能復原）
// NO ：選單裡＝返回／離開；平常＝復原上一步
// 四顆按鈕怎麼分配在 screens.h 的 pressButton()
// 選單選項：Mode（切換一般／提示模式）、Shuffle deck（洗牌，要再按 YES 確認）、
//           Sound（聲音開關）、Wi-Fi（看網址，再按 YES 連線）、
//           Reset all（戰績、局數歸零、回標題頁，要再按 YES 確認）
#pragma once

const unsigned long MENU_TIMEOUT_MS = 15000;  // 選單放著不動 15 秒自動關掉
const unsigned long WIFI_PAGE_MS = 60000;     // Wi-Fi 頁要抄網址，放久一點
unsigned long menuTouchedAt = 0;

void menuClose() {
  menuOpen = false;
  menuConfirm = false;
  dirty = true;
}

void onMenu() {
  menuTouchedAt = millis();
  menuOpen = true;
  menuIdx = 0;
  menuConfirm = false;
  beepClick();
  dirty = true;
}

void menuMove(int step) {   // +1 往下、-1 往上，到底會繞回去
  if (menuConfirm) return;
  menuTouchedAt = millis();
  menuIdx = (menuIdx + step + MI_COUNT) % MI_COUNT;
  beepClick();
  dirty = true;
}

void onYes() {
  if (!menuOpen) { if (phase == PH_RESULT) onConfirm(); else onStand(); return; }
  menuTouchedAt = millis();
  switch (menuIdx) {
    case MI_MODE:
      onMode();         // 打到一半會跳警告，選單保持開著
      break;
    case MI_SOUND:
      onSound();
      break;
    case MI_WIFI:           // 在 Wi-Fi 頁再按 YES 會去連線頁（screens.h）
      menuConfirm = true;
      beepClick();
      break;
    case MI_SHUFFLE:
    case MI_RESET:
      if (!menuConfirm) { menuConfirm = true; beepClick(); break; }
      if (menuIdx == MI_SHUFFLE) onShuffle(); else onResetAll();
      menuClose();
      break;
  }
  dirty = true;
}

void onNo() {
  if (!menuOpen) { onUndo(); return; }
  menuTouchedAt = millis();
  if (menuConfirm) menuConfirm = false;   // 先退回選單
  else menuClose();
  beepClick();
  dirty = true;
}

void menuUpdate() {
  unsigned long limit = menuConfirm && menuIdx == MI_WIFI ? WIFI_PAGE_MS : MENU_TIMEOUT_MS;
  if (menuOpen && millis() - menuTouchedAt >= limit) menuClose();
}
