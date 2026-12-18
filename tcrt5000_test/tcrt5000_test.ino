// TCRT5000 紅外線反射感測器測試：模擬「牌經過出牌口」的偵測
// 接線：TCRT5000 VCC→3V3（不要接 5V）、GND→GND、DO→GPIO34、AO→GPIO35
//       OLED SDA→21、SCL→22、VCC→3V3、GND→GND
// 畫面：AO 類比值（反射強度）、DO 狀態、經過次數、上一次經過的時間長度
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

const int PIN_DO = 34;  // 數位輸出：偵測到物體時為 LOW
const int PIN_AO = 35;  // 類比輸出：越近／越白，數值越小

int passCount = 0;          // 牌經過的次數
bool lastDetected = false;
unsigned long startMs = 0;  // 這次開始偵測到的時間
unsigned long lastPassMs = 0; // 上一次經過持續多久

void setup() {
  pinMode(PIN_DO, INPUT);
  analogReadResolution(12);  // 0～4095
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Wire.setClock(400000);  // I2C 加速，畫面更新比較快，才不會漏掉快速經過的牌
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  int ao = analogRead(PIN_AO);
  bool detected = (digitalRead(PIN_DO) == LOW);
  int strength = 4095 - ao;  // 反過來，變成「越近數字越大」比較好讀

  // 偵測「有東西進來 → 離開」算一次經過
  if (detected && !lastDetected) {
    startMs = millis();
  }
  if (!detected && lastDetected) {
    unsigned long d = millis() - startMs;
    if (d > 20) {           // 少於 20ms 當作雜訊
      passCount++;
      lastPassMs = d;
    }
  }
  lastDetected = detected;

  display.clearDisplay();

  // 第一行：DO 狀態
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(detected ? "DETECT!" : "----");

  // 第二行：反射強度（大字）
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print("IR");
  display.setTextSize(2);
  display.setCursor(16, 18);
  display.print(strength);

  // 右邊：經過次數
  display.setTextSize(1);
  display.setCursor(80, 20);
  display.print("Pass");
  display.setTextSize(2);
  display.setCursor(80, 30);
  display.print(passCount);

  // 上一次經過時間
  display.setTextSize(1);
  display.setCursor(0, 40);
  display.print("Last: ");
  display.print(lastPassMs);
  display.print(" ms");

  // 最下面：反射強度條
  display.drawRect(0, 54, 128, 10, SSD1306_WHITE);
  display.fillRect(0, 54, strength * 128 / 4095, 10, SSD1306_WHITE);

  display.display();
  delay(10);
}
