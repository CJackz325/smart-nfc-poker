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
├─ display.h              OLED 畫面
├─ card_input.h           刷牌輸入模組的介面（只認三個函式）
├─ card_input_serial.h    ← 現在用：序列埠模擬刷牌
├─ (card_input_rfid.h)    ← 之後寫：RC522＋TCRT5000 實體刷牌
├─ buttons.h              按鈕防彈跳、短按／長按（1200ms）
├─ actions.h              動作：刷牌、停牌、復原、切換、洗牌
├─ menu.h                 選單、YES／NO
└─ console.h              序列埠指令
```

## 換成實體刷牌

1. 寫 `card_input_rfid.h`，提供跟序列埠版一樣的三個函式（說明在 `card_input.h`）。
2. `config.h` 把 `#define CARD_INPUT_SERIAL` 註解掉，打開 `#define CARD_INPUT_RFID`。

其他檔案都不用改。

## 按鈕（麵包板由左到右）

| 按鈕 | 名稱 | 短按 | 長按 1.2 秒 |
|---|---|---|---|
| 第 1 顆 GPIO32 | YES | 停牌；選單裡＝確認 | － |
| 第 2 顆 GPIO25 | NO | 復原上一步；選單裡＝返回 | － |
| 第 3 顆 GPIO26 | STATS | 切換主畫面／統計畫面 | 顯示／隱藏建議（模式二） |
| 第 4 顆 GPIO27 | MENU | 打開選單／選單裡換下一個 | － |

OLED 底部的按鈕提示也是四格，跟實體按鈕對齊：√ 確認、x 離開、← 返回、↓ 下一個。

選單（放著 15 秒沒動會自動關）：

| 選項 | 按 YES |
|---|---|
| Mode | 切換模式 1／2（只能在局與局之間） |
| Shuffle deck | 再按一次 YES 確認 → 洗牌：整副牌紀錄清除、Hi-Lo 重算；戰績和局數保留 |
| Reset all | 再按一次 YES 確認 → 全部重來：洗牌＋戰績、局數歸零（跟重新開機一樣） |
| Sound | 聲音開／關 |

按鈕對應在 `smart_poker.ino` 的 `handleButtons()`，選單在 `menu.h`。

## OLED 標題列

左邊 `M2 PLAYER TURN`（模式＋階段，發牌中 `DEALING` 後面點點會動），右上角 `#3` 是局數流水號：洗牌不會清，重新開機或 Reset all 才歸零。
覆蓋視窗（`< MENU`、`< STATS`）標題前面有 `< `，不顯示流水號。

## 序列埠指令（115200，結尾選 Newline）

一行可以打好幾個，用空白隔開，例如 `r4`、`KS 6H 5D TC`、`y`。

| 輸入 | 作用 |
|---|---|
| `KS` `5h` `TD` `AC` | 刷指定的牌，固定 2 個字元（點數 A 2~9 T J Q K，T=10；花色 S♠ H♥ D♦ C♣） |
| `r` | 從牌盒剩下的牌隨機抽一張 |
| `r4` | 連抽 4 張（開局）；數字可以改 |
| `yes`／`y`、`no`／`n`、`stats`、`menu`／`m` | 跟四顆按鈕一樣 |
| `stand`、`undo`、`mode`、`shuffle`、`reset`、`hint`、`sound` | 直接做，不用進選單 |
| `status` | 印出目前狀態 |
| `help` | 說明 |

好幾張牌一起打時，每張間隔 0.35 秒才送出，像真的一張一張發。

**RC522 刷卡＝隨機**：序列埠模式下，`config.h` 有 `#define RC522_TAP_RANDOM` 時，RC522 刷到任何一張卡就等於打一次 `r`（卡要拿開再刷才算下一次）。沒接 RC522 也能跑，序列埠會顯示「找不到 RC522」，其他照常。需要 MFRC522 函式庫。

## LED 燈號

規則：**恆亮＝現在的狀態，閃爍＝剛發生的事**。

| 燈 | 意思 |
|---|---|
| 🟡 黃 恆亮 | 等待刷卡（開局前、發牌中、玩家回合、莊家補牌） |
| 🔴 紅 恆亮 | 不能刷卡：選單打開時（刷了會跳警告、不發牌）、牌盒空了 |
| 🟢 綠 亮一下 | 刷卡成功（0.2 秒） |
| 🔴 紅 快閃 | 錯誤，跟 OLED 警告一起（1 秒） |
| 🟢 綠 閃 | 贏，閃到下一個輸入（Blackjack 閃更快） |
| 🔴 紅 閃 | 輸，閃到下一個輸入 |
| 🟡 黃 閃 | 平手，閃到下一個輸入 |

開機時三個燈一起閃三下（自我檢查）。

## 其他接線

OLED SDA21／SCL22；LED 紅13 黃14 綠33（亮度 PWM R255 Y255 G130，在 `config.h` 改）；有源蜂鳴器 16（刷牌短嗶、警告長嗶、洗牌嗶 3 聲）。

注意：型別（enum、struct）要放在 `.h` 或 `.ino` 最前面，Arduino 自動產生函式宣告時才找得到。
