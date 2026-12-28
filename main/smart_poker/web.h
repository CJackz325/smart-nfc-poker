// web.h：網頁伺服器（只顯示，不能操作牌局）
//
//   GET /           網頁（web_page.h）
//   GET /api/state  目前牌局（JSON），網頁每 0.5 秒來拿一次
//   GET /api/log    這次開機以來的每局紀錄，有變才來拿
//   POST /api/history  要求從 Notion 載入；GET /api/history 拿載入的結果
//
// 分工：loop()（第 1 核心）用 webPublish() 把牌局寫成一段 JSON；
//       網路任務（第 0 核心）只負責把那段 JSON 送出去。網路再慢也不會卡住刷牌。
#pragma once
#include <WebServer.h>
#include "web_page.h"

// 瀏覽器常會先開一條連線放著不用，原本的 WebServer 會等它 5 秒，這段時間別的要求都卡住
// （網頁會慢好幾秒才更新）。改成最多等 0.2 秒
struct PokerServer : WebServer {
  using WebServer::WebServer;
  void tick() {
    handleClient();
    if (_currentStatus == HC_WAIT_READ && millis() - _statusChange > 200) {
      _currentClient = NetworkClient();   // 關掉這條連線（3.x 核心沒有 closeClient()）
      _currentStatus = HC_NONE;
    }
  }
};

PokerServer server(80);
const int JSON_MAX = 1024;
char webJson[JSON_MAX] = "{}";       // 兩個核心共用，要先拿到 dataLock 才能讀寫

// ---------- 把牌局寫成 JSON ----------
void jsonHand(JsonBuf& j, const char* key, const int* cards, int n, bool hideHole) {
  j.add(",\"%s\":[", key);
  for (int i = 0; i < n; i++) j.add("%s%d", i ? "," : "", hideHole && i == 1 ? -1 : cards[i]);  // 暗牌只送 -1
  j.add("]");
}

// 網頁跟 OLED 看到的一樣：一般模式沒有算牌和建議，建議可以用按鈕隱藏
void buildState(char* out, int cap) {
  const char* PH[5] = { "WAIT", "DEAL", "PLAYER", "DEALER", "END" };
  JsonBuf j = { out, cap, 0 };
  const char* SC[4] = { "TITLE", "SELECT", "CONNECT", "GAME" };
  j.add("{\"sc\":\"%s\",\"boot\":%lu,\"no\":%d,\"mode\":%d,\"ph\":\"%s\"", SC[screen], (unsigned long)bootId, roundNumber(), mode, PH[phase]);
  jsonHand(j, "p", pCards, pN, false);
  jsonHand(j, "d", dCards, dN, !holeShown);
  j.add(",\"left\":%d,\"w\":%d,\"l\":%d,\"t\":%d", cardsLeft(), totalWins(), totalLosses(), totalPushes());
  if (mode == 2) {
    j.add(",\"rc\":%d,\"tc\":%.1f,\"hint\":%s", runningCount(), trueCount(), showHint ? "true" : "false");
    if (showHint && phase == PH_PLAYER) j.add(",\"adv\":\"%s\",\"bust\":%d", advice(), bustPercent());
  }
  if (phase == PH_RESULT)
    j.add(",\"r\":\"%s\",\"why\":\"%s\"", isWin() ? "W" : isLose() ? "L" : "P", reason);
  j.add(",\"shuffle\":%s,\"menu\":%s", shuffleDue() ? "true" : "false", menuOpen ? "true" : "false");
  const char* NT[7] = { "unset", "checking", "ok", "nonet", "badkey", "noaccess", "error" };
  const char* HS[5] = { "idle", "loading", "loading", "done", "failed" };
  j.add(",\"notion\":\"%s\",\"hist\":\"%s\",\"ver\":%lu", NT[notionState], HS[histState], (unsigned long)roundsVer);
  if (warnTitle) j.add(",\"warn\":\"%s\"", warnTitle);
  j.add("}");
}

// loop() 一直呼叫：每 0.1 秒更新一次要給網頁的內容
void webPublish() {
  static unsigned long at = 0;
  static char next[JSON_MAX];
  if (netState != NET_JOINED || millis() - at < 100) return;
  at = millis();
  buildState(next, JSON_MAX);
  if (xSemaphoreTake(dataLock, 0) != pdTRUE) return;   // 網路任務正在用，下次再更新
  memcpy(webJson, next, JSON_MAX);
  xSemaphoreGive(dataLock);
}

// ---------- 網路任務 ----------
void handleState() {
  static char copy[JSON_MAX];
  xSemaphoreTake(dataLock, portMAX_DELAY);
  memcpy(copy, webJson, JSON_MAX);
  xSemaphoreGive(dataLock);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", copy);
}

// 內容長度事先不知道，一段一段送；每次只鎖住一筆的時間，不會讓刷牌等太久
void handleLog() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "[");
  uint32_t end = roundSeq, from = end > ROUND_MAX ? end - ROUND_MAX : 0;
  char line[ROW_MAX], out[ROW_MAX + 16];
  for (uint32_t s = from; s < end; s++) {
    Round x;
    { Locked lock; x = rounds[s % ROUND_MAX]; }
    roundLine(x, line);
    int n = snprintf(out, sizeof(out), "%s[\"%s\",%d]", s > from ? "," : "", line, x.up);
    server.sendContent(out, n);
  }
  server.sendContent("]", 1);
  server.sendContent("", 0);
}

void handleHistory() {
  if (server.method() == HTTP_POST) {
    if (histState != HS_LOADING) histState = HS_WANTED;
    server.send(202, "application/json", "{}");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "[");
  char line[ROW_MAX], out[ROW_MAX + 8];
  for (int i = 0; i < HISTORY_MAX; i++) {
    { Locked lock; if (i >= histN) break; memcpy(line, histRows[i], ROW_MAX); }
    int n = snprintf(out, sizeof(out), "%s\"%s\"", i ? "," : "", line);
    server.sendContent(out, n);
  }
  server.sendContent("]", 1);
  server.sendContent("", 0);
}

void netTask(void*) {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/log", HTTP_GET, handleLog);
  server.on("/api/history", handleHistory);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  bool serving = false;
  for (;;) {
    netPoll();
    bool up = netState == NET_JOINED;
    if (up != serving) {               // 連上才開網頁伺服器，斷線或離線就關
      serving = up;
      if (up) server.begin();
      else server.stop();
    }
    if (up) server.tick();
    vTaskDelay(pdMS_TO_TICKS(up ? 5 : 50));
  }
}

void webBegin() {
  xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 1, nullptr, 0);
}
