// net.h：Wi-Fi 連線。先依序連 secrets.h 裡的 Wi-Fi，都連不上就自己開熱點
//
// 這裡的程式都在「網路任務」（第 0 核心，見 web.h）裡跑，不會卡住刷牌和按鈕。
// 其他地方只讀 netState、netSsid、netIp，要重新連線就呼叫 netReconnect()。
#pragma once
#include <WiFi.h>
#include <ESPmDNS.h>

struct WifiLogin { const char* ssid; const char* pass; };

// Wi-Fi 帳號密碼放在 secrets.h（不進 GitHub），做法見 secrets.example.h。
// 沒有這個檔案也能編譯，會直接開熱點
#if __has_include("secrets.h")
#include "secrets.h"
#else
const WifiLogin WIFI_LIST[] = { { "", "" } };
#endif
const int WIFI_COUNT = sizeof(WIFI_LIST) / sizeof(WIFI_LIST[0]);

enum NetState { NET_JOINING, NET_JOINED, NET_HOTSPOT };
volatile NetState netState = NET_JOINING;
volatile int netSeq = 0;             // 狀態每變一次就加 1，畫面看到變了就重畫
char netSsid[33] = "";
char netIp[16] = "";
volatile bool netRejoin = false;

int wifiIdx = -1;                    // 正在試 WIFI_LIST 的第幾個
unsigned long wifiTryAt = 0, wifiSeenAt = 0;

void netReconnect() { netRejoin = true; }

void netSet(NetState s, const char* ssid, const char* ip) {
  strlcpy(netSsid, ssid, sizeof(netSsid));
  strlcpy(netIp, ip, sizeof(netIp));
  netState = s;
  netSeq = netSeq + 1;
}

void netPrint() {
  if (netState == NET_JOINING) Serial.printf("Wi-Fi：正在連 %s ...\n", netSsid);
  else if (netState == NET_JOINED) Serial.printf("Wi-Fi：已連上 %s，網頁 http://%s 或 http://%s.local\n", netSsid, netIp, NET_NAME);
  else Serial.printf("Wi-Fi：自己開熱點 %s（密碼 %s），網頁 http://%s\n", netSsid, HOTSPOT_PASS, netIp);
}

void netHotspot() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(HOTSPOT_SSID, HOTSPOT_PASS);
  netSet(NET_HOTSPOT, HOTSPOT_SSID, WiFi.softAPIP().toString().c_str());
  netPrint();
}

// 從 wifiIdx 的下一個開始試；都試過了就開熱點
void netTryNext() {
  do wifiIdx++; while (wifiIdx < WIFI_COUNT && !WIFI_LIST[wifiIdx].ssid[0]);
  if (wifiIdx >= WIFI_COUNT) { netHotspot(); return; }
  WiFi.disconnect();
  WiFi.begin(WIFI_LIST[wifiIdx].ssid, WIFI_LIST[wifiIdx].pass);
  wifiTryAt = millis();
  netSet(NET_JOINING, WIFI_LIST[wifiIdx].ssid, "");
  netPrint();
}

void netJoin() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);              // 不省電，網頁反應比較快
  wifiIdx = -1;
  netTryNext();
}

void netBegin() {
  WiFi.persistent(false);            // 密碼不另外存進板子
  netJoin();
  if (MDNS.begin(NET_NAME)) MDNS.addService("http", "tcp", 80);
}

void netPoll() {
  unsigned long now = millis();
  if (netRejoin) { netRejoin = false; netJoin(); return; }
  bool up = WiFi.status() == WL_CONNECTED;
  if (netState == NET_JOINING) {
    if (up) {
      wifiSeenAt = now;
      netSet(NET_JOINED, WIFI_LIST[wifiIdx].ssid, WiFi.localIP().toString().c_str());
      netPrint();
    } else if (now - wifiTryAt >= WIFI_TRY_MS) netTryNext();
  } else if (netState == NET_JOINED) {
    if (up) wifiSeenAt = now;
    else if (now - wifiSeenAt >= WIFI_LOST_MS) {
      Serial.println("!! Wi-Fi 斷線，重新連線");
      netJoin();
    }
  }
}
