# 主程式

目前 `blackjack_core/` 是單一 `.ino`（序列埠輸入牌面模擬刷牌），**先暫停**，等零件測試都完成再整合。

## 之後的拆法（草案，整合時再定）

`.h` 檔放在跟 `.ino` 同一個資料夾，Arduino IDE 會自動顯示成分頁、一起編譯。

```
main/blackjack_core/
├─ blackjack_core.ino   setup() / loop()，只負責把各模組串起來
├─ config.h             所有腳位、常數（改接線只改這裡）
├─ cards.h              牌面、UID→牌面對照表、點數計算
├─ game.h               一局流程、莊家規則、結算、復原
├─ counting.h           Hi-Lo、爆牌機率（模式二）
├─ display.h            OLED 畫面
├─ input.h              按鈕（短按／長按）
├─ reader.h             RC522＋TCRT5000 刷牌偵測
├─ feedback.h           LED 燈號、蜂鳴器
└─ web.h                WebServer（最後才做）
```

注意：型別（enum、struct）要放在 `.h` 或 `.ino` 最前面，Arduino 自動產生函式宣告時才找得到。
