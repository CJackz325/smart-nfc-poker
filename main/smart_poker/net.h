// net.h：Wi-Fi 連線。選「線上」才會開 Wi-Fi，依序試 secrets.h 裡的每一個；選「離線」就整個關掉
//
// 連線的程式都在「網路任務」（第 0 核心，見 web.h）裡跑，不會卡住刷牌和按鈕。
// 其他地方只讀 netState、netSsid、netIp，用 netConnect()、netOff() 下命令。
#pragma once
#include <WiFi.h>
#include <ESPmDNS.h>

struct WifiLogin { const char* ssid; const char* pass; };

// Wi-Fi 帳號密碼放在 secrets.h（不進 GitHub），做法見 secrets.example.h。
// 沒有這個檔案也能編譯，但只能玩離線
#if __has_include("secrets.h")
#include "secrets.h"
#else
const WifiLogin WIFI_LIST[] = { { "", "" } };
#endif
const int WIFI_COUNT = sizeof(WIFI_LIST) / sizeof(WIFI_LIST[0]);

// 關閉、連線中、已連上、全部都連不上、連上後斷線（會自己試著連回去）
enum NetState { NET_OFF, NET_JOINING, NET_JOINED, NET_FAILED, NET_LOST };
volatile NetState netState = NET_OFF;
volatile int netSeq = 0;             // 狀態每變一次就加 1，畫面看到變了就重畫
char netSsid[33] = "";
char netIp[16] = "";

enum NetCmd { CMD_NONE, CMD_CONNECT, CMD_OFF };
volatile NetCmd netCmd = CMD_NONE;   // loop() 下的命令，網路任務下一輪處理

int wifiIdx = -1;                    // 正在試 WIFI_LIST 的第幾個
unsigned long wifiTryAt = 0, wifiSeenAt = 0;

void netSet(NetState s, const char* ssid, const char* ip) {
  strlcpy(netSsid, ssid, sizeof(netSsid));
  strlcpy(netIp, ip, sizeof(netIp));
  netState = s;
  netSeq = netSeq + 1;
}

// 先把狀態改掉再下命令，畫面才不會閃過舊的狀態
void netConnect() { netSet(NET_JOINING, "", ""); netCmd = CMD_CONNECT; }
void netOff() {
  if (netState == NET_OFF) return;
  netSet(NET_OFF, "", "");
  netCmd = CMD_OFF;
}

void netPrint() {
  switch (netState) {
    case NET_OFF: Serial.println("Wi-Fi：離線模式（沒有開）"); break;
    case NET_JOINING: Serial.printf("Wi-Fi：正在連 %s ...\n", netSsid); break;
    case NET_JOINED: Serial.printf("Wi-Fi：已連上 %s，網頁 http://%s 或 http://%s.local\n", netSsid, netIp, NET_NAME); break;
    case NET_FAILED: Serial.println("!! Wi-Fi：secrets.h 裡的都連不上"); break;
    case NET_LOST: Serial.printf("!! Wi-Fi：跟 %s 斷線了\n", netSsid); break;
  }
}

// ---------- 以下只在網路任務裡呼叫 ----------
void netTryNext() {
  do wifiIdx++; while (wifiIdx < WIFI_COUNT && !WIFI_LIST[wifiIdx].ssid[0]);
  WiFi.disconnect();
  if (wifiIdx >= WIFI_COUNT) {
    netSet(NET_FAILED, "", "");
  } else {
    WiFi.begin(WIFI_LIST[wifiIdx].ssid, WIFI_LIST[wifiIdx].pass);
    wifiTryAt = millis();
    netSet(NET_JOINING, WIFI_LIST[wifiIdx].ssid, "");
  }
  netPrint();
}

void netJoin() {
  WiFi.persistent(false);            // 密碼不另外存進板子
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_TX_POWER);    // 發射弱一點，減少對讀卡機、紅外線供電的影響
  wifiIdx = -1;
  netTryNext();
}

void netJoined() {
  wifiSeenAt = millis();
  netSet(NET_JOINED, WIFI_LIST[wifiIdx].ssid, WiFi.localIP().toString().c_str());
  netPrint();
}

void netPoll() {
  NetCmd cmd = netCmd;
  if (cmd != CMD_NONE) {
    netCmd = CMD_NONE;
    if (cmd == CMD_CONNECT) { netJoin(); return; }
    WiFi.disconnect();
    WiFi.mode(WIFI_OFF);
    netPrint();
    return;
  }
  if (netState == NET_OFF || netState == NET_FAILED) return;
  unsigned long now = millis();
  bool up = WiFi.status() == WL_CONNECTED;
  if (netState == NET_JOINING) {
    if (wifiIdx >= WIFI_COUNT || wifiIdx < 0) return;
    if (netCmd != CMD_NONE || now - wifiTryAt < 300) return;   // 剛換 Wi-Fi 時，狀態可能還是舊的
    if (up) netJoined();
    else if (now - wifiTryAt >= WIFI_TRY_MS) netTryNext();
  } else if (up) {
    if (netState == NET_LOST) netJoined();     // 自己連回來了
    wifiSeenAt = now;
  } else if (netState == NET_JOINED && now - wifiSeenAt >= WIFI_LOST_MS) {
    netSet(NET_LOST, netSsid, "");
    netPrint();
  }
}
