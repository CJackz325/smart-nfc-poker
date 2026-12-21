# 主程式

**`smart_poker/`** 是現在的主程式。`blackjack_core/` 是舊的單檔版，留著參考。

## smart_poker 的檔案

`.h` 放在跟 `.ino` 同一個資料夾，Arduino IDE 打開 `smart_poker.ino` 會自動顯示成分頁、一起編譯。

```
main/smart_poker/
├─ smart_poker.ino        setup() / loop()＋按鈕功能對應，只負責把模組串起來
├─ config.h               所有腳位、常數；刷牌輸入方式在這裡二選一
├─ cards.h                牌面編號、解析、點數
├─ game.h                 一局流程、莊家規則、結算、復原
├─ counting.h             Hi-Lo、爆牌機率、建議（模式二）
├─ feedback.h             LED 燈號、蜂鳴器
├─ display.h              OLED 畫面（右側兩張疊牌圖示，每刷一張轉 90°）
├─ card_input.h           刷牌輸入模組的介面（只認三個函式）
├─ card_input_serial.h    ← 現在用：序列埠模擬刷牌
├─ (card_input_rfid.h)    ← 之後寫：RC522＋TCRT5000 實體刷牌
├─ buttons.h              按鈕防彈跳、短按／長按（1200ms）
├─ actions.h              動作：刷牌、停牌、復原、切換、洗牌
└─ console.h              序列埠指令
```

## 換成實體刷牌

1. 寫 `card_input_rfid.h`，提供跟序列埠版一樣的三個函式（說明在 `card_input.h`）。
2. `config.h` 把 `#define CARD_INPUT_SERIAL` 註解掉，打開 `#define CARD_INPUT_RFID`。

其他檔案都不用改。

## 序列埠指令（115200，結尾選 Newline）

一行可以打好幾個，用空白隔開，例如 `r4`、`KS 6H 5D TC`、`stand`。

| 輸入 | 作用 |
|---|---|
| `KS` `5h` `TD` `AC` | 刷指定的牌，固定 2 個字元（點數 A 2~9 T J Q K，T=10；花色 S♠ H♥ D♦ C♣） |
| `r` | 從牌盒剩下的牌隨機抽一張 |
| `r4` | 連抽 4 張（開局）；數字可以改 |
| `stand`（或 `s`） | 停牌 |
| `undo`（或 `u`） | 復原上一步 |
| `view` | 切換主畫面／統計畫面 |
| `mode` | 切換模式一／二（局與局之間） |
| `shuffle` | 洗牌重置 |
| `status` | 印出目前狀態 |
| `help` | 說明 |

好幾張牌一起打時，每張間隔 0.35 秒才送出，像真的一張一張發。

## 按鈕（麵包板由左到右）

| 按鈕 | 短按 | 長按（1.2 秒） |
|---|---|---|
| 第 1 顆 GPIO32 | － | 洗牌重置 |
| 第 2 顆 GPIO25 | 停牌 | － |
| 第 3 顆 GPIO26 | 復原 | － |
| 第 4 顆 GPIO27 | 切換畫面 | 切換模式 |

按鈕功能還沒正式定，要改就改 `smart_poker.ino` 的 `handleButtons()`。

## 其他接線

OLED SDA21／SCL22；LED 紅13 黃14 綠33（結算：綠勝、紅負、黃平）；有源蜂鳴器 16（刷牌短嗶、警告長嗶、洗牌嗶 3 聲）。

注意：型別（enum、struct）要放在 `.h` 或 `.ino` 最前面，Arduino 自動產生函式宣告時才找得到。
