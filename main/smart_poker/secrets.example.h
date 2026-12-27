// secrets.example.h：範本。複製一份改名叫 secrets.h（同一個資料夾），再填自己的 Wi-Fi
//
// secrets.h 已經寫在 .gitignore，不會進 GitHub，所以每台電腦都要自己放一份。
// ESP32 只能連 2.4GHz。會從第一行開始試，都連不上會問要不要再試。
#pragma once

const WifiLogin WIFI_LIST[] = {
  { "家裡的 Wi-Fi 名稱", "密碼" },
  { "學校電腦的 Wi-Fi 名稱", "密碼" },
  { "手機熱點名稱", "密碼" },
};

// Notion（不填就只是不上傳）。步驟見 main/README.md
#define NOTION_KEY "ntn_貼上自己的金鑰"
#define NOTION_DB "貼上資料庫的 data source ID"
