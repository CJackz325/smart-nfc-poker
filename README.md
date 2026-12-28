# 智慧感應撲克牌系統（Smart NFC Poker Cards）

用 ESP32 做的 21 點（Blackjack）牌桌，微處理機期末專案。每張撲克牌都貼了 NFC 貼片，**照平常的方式發牌，系統就會認出是哪一張牌**，自動算點數、判斷勝負，並在 OLED 和網頁上即時顯示。

| 自製 NFC 牌 | 完成品 | 完成的感測底座 |
|:---:|:---:|:---:|
| <img src="docs/images/nfc-card.jpg" width="250" alt="把 NFC 貼片貼到撲克牌上"> | <img src="docs/images/device.jpg" width="330" alt="完成品：裝著牌的發牌盒、感測底座，和麵包板上的 ESP32、OLED、按鈕、LED、蜂鳴器"> | <img src="docs/images/base-finished.jpg" width="250" alt="裝好紅外線和 RC522 的底座"> |

## 可以做什麼

- **認牌**：52 張實體牌，每張對應一個 NFC 編號（UID）。
- **自動進行一局**：依發牌順序分給玩家和莊家，算點數、判斷勝負，刷錯可以復原。
- **兩種模式**：一般模式只記錄牌局；提示模式多顯示算牌數字、爆牌機率和建議。
- **即時網頁**：同一個 Wi-Fi 的電腦或手機打開瀏覽器，就能看到目前牌局、勝率圖和歷史紀錄。
- **雲端紀錄**：每局結果可以存到 Notion（選用）。
- **聲光提示**：LED 顯示現在能不能刷牌和勝負，蜂鳴器提醒刷到牌或出錯。

## 運作方式

```mermaid
flowchart LR
  A[牌滑出發牌盒] --> B[紅外線碰到牌]
  B --> C[打開 RC522<br>讀 NFC 編號]
  C --> D[ESP32 查出牌面<br>判斷牌局]
  D --> E[OLED、LED、蜂鳴器]
  D --> F[同一個 Wi-Fi 的網頁]
  D --> G[Notion 紀錄]
```

NFC 天線平常關著，紅外線碰到牌才打開，讀完、牌離開後再關掉，避免誤讀到旁邊的牌。刷牌和網路分別在 ESP32 的兩個核心執行。

## 一局怎麼玩

1. 開機後按任一顆按鈕，選一般模式或提示模式，以及線上或離線。
2. 依序發 4 張：玩家 → 莊家明牌 → 玩家 → 莊家暗牌。
3. 玩家要牌就再發一張，停牌按 **YES**。
4. 莊家補牌到 17 點以上，系統顯示勝負和原因。
5. 按 **YES** 或直接發下一局，這局就會記錄下來。

規則：一副牌、莊家 17 點以上（含軟 17）停牌，不做分牌、加倍、保險。

![OLED 畫面：標題、選擇模式、玩家回合、結算、統計、選單](docs/images/oled-screens.png)

*OLED 畫面（由程式模擬輸出）*

| | 一般模式 | 提示模式 |
|---|---|---|
| 點數、勝負、統計 | ✓ | ✓ |
| Hi-Lo 算牌數字（RC／TC） | － | ✓ |
| 再要一張的爆牌機率 | － | ✓ |
| 要牌／停牌建議 | － | ✓ |

> 建議以 21 點**基本策略**為底，再依 Hi-Lo 真數（TC）調整 10 種要牌／停牌的決定。OLED 的建議後面有 `*`，代表這次是因為 TC 才改變。

## 網頁

![網頁上的即時牌局](docs/images/web-live.png)

*網頁的即時牌局（模擬資料）*

- 選「線上」並連到 Wi-Fi 後，OLED 選單的 Wi-Fi 頁會顯示網址，用同一個 Wi-Fi 的裝置打開就能看。
- 網頁只顯示，不能操作牌局，每 0.5 秒更新一次。
- 勝率分成一般模式、跟隨提示、偏離提示三類。局數少時運氣影響很大，不能用來證明哪一種打法比較好。
- ESP32 最多保留最近 200 局，關機就清掉。想長期保存要設定 Notion，之後可以從網頁載入。

## 硬體與接線

| 零件 | 用途 | ESP32 腳位 |
|---|---|---|
| ESP32 DevKit V1 | 主控板 | － |
| RC522 | 讀 NFC 牌 | SDA 5、SCK 18、MOSI 23、MISO 19、RST 4 |
| TCRT5000 | 偵測牌經過 | AO 35（程式只用 AO） |
| OLED 0.96 吋 SSD1306 | 顯示畫面 | SDA 21、SCL 22 |
| 按鈕 ×4 | YES、NO、STATS、MENU | 32、25、26、27（另一腳接 GND） |
| LED 紅綠燈模組 | 狀態燈 | 紅 13、黃 14、綠 33 |
| 有源蜂鳴器 | 聲音提示 | 16 |

另外還有 52 張貼了 NFC 貼片（MIFARE 1K 相容）的撲克牌，和一個透明發牌盒。

![ESP32 接線圖](docs/images/wiring.png)

⚠️ RC522 只能接 **3.3V**，接 5V 會燒壞。

## 安裝與上傳

1. 在 Arduino IDE 安裝 **esp32** 開發板套件（Espressif，3.x 或 4.x）。
2. 從「工具 → 管理程式庫」安裝：

   | 函式庫 | 用途 |
   |---|---|
   | Adafruit SSD1306（選 Install all） | OLED |
   | Adafruit GFX Library | OLED 畫圖、文字 |
   | MFRC522（作者 GithubCommunity） | RC522 讀卡 |

3. 開發板選 **ESP32 Dev Module** 或 **DOIT ESP32 DEVKIT V1**。
4. 第一次使用，先上傳 `main/card_register/card_register.ino`，把自己的 52 張牌依序刷過一次。完成後在序列埠輸入 `export`，把印出的對照表貼進 `main/smart_poker/card_table.h`。
5. 要用網頁或 Notion 的話，把 `main/smart_poker/secrets.example.h` 複製成同資料夾的 `secrets.h`，填自己的 Wi-Fi（只支援 2.4GHz）和 Notion 金鑰。沒有這個檔案也能玩離線。
6. 上傳 `main/smart_poker/smart_poker.ino`。
7. 需要看訊息時，序列埠監控視窗設 115200、Newline，打 `help` 看指令。

`secrets.h` 已列入 `.gitignore`，不會上傳到 GitHub。Notion 的設定步驟、按鈕、燈號和序列埠指令見 [主程式說明](main/README.md)。

## 資料夾結構

```
smart-nfc-poker/
├─ main/
│  ├─ smart_poker/      ★ 21 點主程式
│  ├─ card_register/    52 張牌登錄與抽檢
│  └─ blackjack_core/   早期的單檔版本
├─ tests/               各零件的測試程式（按鈕、LED、蜂鳴器、OLED、RC522、紅外線）
└─ docs/                README 圖片
```

各模組分工、操作細節和 Notion 設定見[主程式說明](main/README.md)。

## 貢獻者

| 貢獻者 | 負責內容 |
|---|---|
| [CJackz325](https://github.com/CJackz325) | 需求規劃、硬體組裝、實機測試 |
| [Claude](https://claude.com/claude-code)（AI） | 協助撰寫程式、網頁、接線圖和說明文件 |

本專案全程使用 AI 協助完成。
