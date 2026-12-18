// OLED 接線測試：顯示 Hello Jack!（2026-12-18 測試成功）
// 接線：GND-GND、VCC-3V3、SCL-GPIO22、SDA-GPIO21
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED 找不到");
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Hello");
  display.println("Jack!");
  display.display();
}

void loop() {}
