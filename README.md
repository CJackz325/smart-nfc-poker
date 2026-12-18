# 智慧感應撲克牌系統（Smart NFC Poker Cards）

ESP32 微處理機期末專案。每個資料夾是一個 Arduino 程式（資料夾名稱＝`.ino` 檔名）。

| 資料夾 | 用途 |
|---|---|
| `blackjack_core` | 21 點主程式（序列埠模擬刷牌） |
| `button_test` | 4 顆按鈕測試（1=GPIO32、2=25、3=26、4=27） |
| `led_traffic` / `led_pwm_test` | LED 紅綠燈測試 |
| `buzzer_pwm_test` | 蜂鳴器測試 |
| `oled_hello` / `oled_preview` | OLED 顯示測試 |
| `i2c_scanner` | 找 I2C 位址 |
| `rc522_test` | RC522 讀卡測試 |
| `tcrt5000_test` | 紅外線感測測試 |

需要的函式庫（Arduino IDE → 程式庫管理員）：**Adafruit SSD1306**、**Adafruit GFX**、**MFRC522**。
板子：ESP32 Dev Module 或 DOIT ESP32 DEVKIT V1。

## 學校電腦：第一次使用

1. 下載安裝 GitHub Desktop：https://desktop.github.com/ （不需要系統管理員權限）
2. 打開後 **Sign in to GitHub.com**，登入自己的帳號。
3. **File → Clone repository** → 選 `smart-nfc-poker` → Clone。
   預設會放在 `文件\GitHub\smart-nfc-poker`。
4. Arduino IDE 裝好 ESP32 板子和上面三個函式庫。

> 學校電腦如果有還原卡，重開機後可能要重做 1～4。用完記得在 GitHub Desktop **Sign out**，瀏覽器也登出 GitHub。

## 每次使用

1. GitHub Desktop 按 **Fetch origin → Pull origin**，拿到最新程式。
2. Arduino IDE **檔案 → 開啟**，選該資料夾裡的 `.ino`，上傳測試。
3. 自己有改程式的話：GitHub Desktop 左下填一句說明 → **Commit to main** → **Push origin**。
4. 回到 Claude 專案跟 Claude 說結果（序列埠輸出、哪裡不對）。
