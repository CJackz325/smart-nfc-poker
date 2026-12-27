# 在學校電腦上開發

## 學校電腦：第一次使用

1. 下載安裝 GitHub Desktop：https://desktop.github.com/ （不需要系統管理員權限）
2. 打開後 **Sign in to GitHub.com**，登入自己的帳號。
3. **File → Clone repository** → 選 `smart-nfc-poker` → Clone。預設放在 `文件\GitHub\smart-nfc-poker`。
4. Arduino IDE 裝好 ESP32 板子和 [README](../README.md#安裝與上傳) 列的函式庫。

> 學校電腦如果有還原卡，重開機後可能要重做 1～4。用完記得在 GitHub Desktop **Sign out**，瀏覽器也登出 GitHub。

## 每次使用

1. GitHub Desktop 按 **Fetch origin → Pull origin**，拿到最新程式。
2. Arduino IDE **檔案 → 開啟**，選資料夾裡的 `.ino`，上傳測試。
3. 自己有改程式的話：GitHub Desktop 左下填一句說明 → **Commit to main** → **Push origin**。

`secrets.h`（Wi-Fi 密碼、Notion 金鑰）不會跟著 GitHub 下載，要自己放一份；用完記得刪掉。
