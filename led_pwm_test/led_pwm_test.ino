// LED 亮度測試：三顆輪流從最亮慢慢變暗，OLED 大字顯示目前 PWM 值
// 接線：LED R→GPIO13、Y→GPIO14、G→GPIO33、GND→GND
//       OLED SDA→21、SCL→22、VCC→3V3、GND→GND
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

const int RED = 13, YELLOW = 14, GREEN = 33;

const int STEP = 15;        // 每次降低多少（255→0 共 18 段）
const int STEP_MS = 500;    // 每 0.5 秒換一次
const int GAP_MS = 2000;    // 每顆之間間隔 2 秒

void show(const char* name, int v) {
  display.clearDisplay();
  // 第一行：顏色名稱
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(name);
  // 第二行：PWM 值（特大字）＋百分比
  display.setTextSize(3);
  display.setCursor(0, 22);
  display.print(v);
  display.setTextSize(2);
  display.setCursor(72, 26);
  display.print(v * 100 / 255);
  display.print('%');
  // 最下面：亮度條
  display.drawRect(0, 54, 128, 10, SSD1306_WHITE);
  display.fillRect(0, 54, v * 128 / 255, 10, SSD1306_WHITE);
  display.display();
}

void fadeTest(int pin, const char* name) {
  for (int v = 255; v >= 0; v -= STEP) {
    analogWrite(pin, v);
    show(name, v);
    delay(STEP_MS);
  }
  analogWrite(pin, 0);
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print("Next...");
  display.display();
  delay(GAP_MS);
}

void setup() {
  analogWrite(RED, 0);
  analogWrite(YELLOW, 0);
  analogWrite(GREEN, 0);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  fadeTest(GREEN, "GREEN");
  fadeTest(YELLOW, "YELLOW");
  fadeTest(RED, "RED");
}
