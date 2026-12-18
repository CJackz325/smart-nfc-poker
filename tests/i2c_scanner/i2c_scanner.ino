// I2C 掃描：確認 ESP32 有沒有找到 I2C 裝置（OLED 應為 0x3C 或 0x3D）
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  Wire.begin(21, 22);  // SDA, SCL
}

void loop() {
  Serial.println("掃描中...");
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("找到裝置：0x");
      Serial.println(addr, HEX);
      found++;
    }
  }
  if (found == 0) Serial.println("沒有找到任何裝置");
  delay(3000);
}
