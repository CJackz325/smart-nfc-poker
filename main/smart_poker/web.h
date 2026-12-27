// web.h：網頁伺服器（只顯示，不能操作牌局）
//
//   GET /           網頁（web_page.h）
//   GET /api/state  目前牌局（JSON），網頁每 0.5 秒來拿一次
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
      closeClient();
      _currentStatus = HC_NONE;
    }
  }
};

PokerServer server(80);
const int JSON_MAX = 1024;
char webJson[JSON_MAX] = "{}";       // 兩個核心共用，要先拿到 webLock 才能讀寫
SemaphoreHandle_t webLock;
uint32_t bootId;                     // 每次開機不同，網頁用來分辨 ESP32 有沒有重開

// ---------- 把牌局寫成 JSON ----------
struct JsonBuf {
  char* s; int cap; int len;
  void add(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(s + len, cap - len, fmt, a);
    va_end(a);
    if (n > 0) len = min(len + n, cap - 1);
  }
};

void jsonHand(JsonBuf& j, const char* key, const int* cards, int n, bool hideHole) {
  j.add(",\"%s\":[", key);
  for (int i = 0; i < n; i++) j.add("%s%d", i ? "," : "", hideHole && i == 1 ? -1 : cards[i]);  // 暗牌只送 -1
  j.add("]");
}

// 網頁跟 OLED 看到的一樣：模式一沒有算牌和建議，建議可以用按鈕隱藏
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
  if (xSemaphoreTake(webLock, 0) != pdTRUE) return;   // 網路任務正在用，下次再更新
  memcpy(webJson, next, JSON_MAX);
  xSemaphoreGive(webLock);
}

// ---------- 網路任務 ----------
void handleState() {
  static char copy[JSON_MAX];
  xSemaphoreTake(webLock, portMAX_DELAY);
  memcpy(copy, webJson, JSON_MAX);
  xSemaphoreGive(webLock);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", copy);
}

void netTask(void*) {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/state", HTTP_GET, handleState);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  bool serving = false;
  for (;;) {
    netPoll();
    bool up = netState == NET_JOINED;
    if (up != serving) {               // 連上才開網頁伺服器，斷線或離線就關
      serving = up;
      if (up) { server.begin(); if (MDNS.begin(NET_NAME)) MDNS.addService("http", "tcp", 80); }
      else { server.stop(); MDNS.end(); }
    }
    if (up) server.tick();
    vTaskDelay(pdMS_TO_TICKS(up ? 5 : 50));
  }
}

void webBegin() {
  bootId = esp_random();
  webLock = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 1, nullptr, 0);
}
