# 智慧感應撲克牌系統（Smart NFC Poker Cards）

ESP32 微處理機期末專案。Arduino 規定：**每個程式一個資料夾，資料夾名稱＝`.ino` 檔名**。

## 資料夾結構

```
smart-nfc-poker/
├─ tests/                 零件測試（範例）程式，每個都是獨立的小程式
│  ├─ button_test/        4 顆按鈕（1=GPIO32、2=25、3=26、4=27）
│  ├─ led_traffic/        LED 紅綠燈（紅13 黃14 綠33）
│  ├─ led_pwm_test/       LED 亮度（PWM）
│  ├─ buzzer_pwm_test/    蜂鳴器（GPIO16）
│  ├─ oled_hello/         OLED 最簡單顯示
│  ├─ oled_preview/       OLED 遊戲畫面預覽
│  ├─ i2c_scanner/        找 I2C 位址（OLED 應為 0x3C）
│  ├─ rc522_test/         RC522 讀卡
│  ├─ tcrt5000_test/      紅外線感測（DO34 / AO35）
│  └─ ir_rc522_test/      紅外線＋RC522 合併：讀卡機平常關著，紅外線碰到牌才打開讀卡
└─ main/                  主程式
   ├─ card_register/      52 張牌登錄（UID ↔ 牌面）＋隨機抽檢；做好牌之後先跑這個
   ├─ smart_poker/        ★ 21 點主程式（多檔模組；紅外線＋NFC 刷實體牌，也可用序列埠打字）
   └─ blackjack_core/     舊的單檔版本（已由 smart_poker 取代，留著參考）
```

主程式說明、模組分工、序列埠指令見 [main/README.md](main/README.md)。

## 需要的函式庫

Arduino IDE → 工具 → 管理程式庫，搜尋並安裝：

| 函式庫 | 作者 | 用在哪裡 |
|---|---|---|
| Adafruit SSD1306 | Adafruit | OLED（安裝時選 Install all，會一起裝 Adafruit GFX、BusIO） |
| Adafruit GFX Library | Adafruit | OLED 畫圖、文字 |
| MFRC522 | GithubCommunity | RC522 讀卡 |

`Wire`、`SPI`、`WiFi`、`WebServer` 是 ESP32 內建的，不用另外裝。
板子：**ESP32 Dev Module** 或 **DOIT ESP32 DEVKIT V1**（esp32 核心 3.x／4.x）。

## 學校電腦：第一次使用

1. 下載安裝 GitHub Desktop：https://desktop.github.com/ （不需要系統管理員權限）
2. 打開後 **Sign in to GitHub.com**，登入自己的帳號。
3. **File → Clone repository** → 選 `smart-nfc-poker` → Clone。預設放在 `文件\GitHub\smart-nfc-poker`。
4. Arduino IDE 裝好 ESP32 板子和上面的函式庫。

> 學校電腦如果有還原卡，重開機後可能要重做 1～4。用完記得在 GitHub Desktop **Sign out**，瀏覽器也登出 GitHub。

## 每次使用

1. GitHub Desktop 按 **Fetch origin → Pull origin**，拿到最新程式。
2. Arduino IDE **檔案 → 開啟**，選資料夾裡的 `.ino`，上傳測試。
3. 自己有改程式的話：GitHub Desktop 左下填一句說明 → **Commit to main** → **Push origin**。
4. 回到 Claude 專案跟 Claude 說結果（序列埠輸出、哪裡不對）。
