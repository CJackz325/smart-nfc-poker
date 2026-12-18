// 蜂鳴器 PWM 音量測試：從最大聲慢慢變小，OLED 大字顯示目前 PWM 值
// 接線：有源蜂鳴器 長腳(+)→GPIO16、短腳(-)→GND（不加電阻）
//       OLED SDA→21、SCL→22、VCC→3V3、GND→GND
// 需要 ESP32 Arduino 核心 3.x（用 ledcAttach / ledcWrite）
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

const int BUZZER = 16;

const int PWM_FREQ = 20000;  // PWM 頻率 20kHz（人耳聽不到，比較不會有沙沙聲）
                             // 如果音量幾乎沒變化，可以改成 2000 試試看
const int STEP = 15;         // 每次降低多少（255→0 共 18 段）
const int BEEP_MS = 300;     // 每一段嗶 0.3 秒
const int PAUSE_MS = 200;    // 停 0.2 秒（每段合計 0.5 秒）
const int GAP_MS = 3000;     // 一輪跑完停 3 秒再重來

void show(int v) {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("BUZZER");
  display.setTextSize(3);
  display.setCursor(0, 22);
  display.print(v);
  display.setTextSize(2);
  display.setCursor(72, 26);
  display.print(v * 100 / 255);
  display.print('%');
  display.drawRect(0, 54, 128, 10, SSD1306_WHITE);
  display.fillRect(0, 54, v * 128 / 255, 10, SSD1306_WHITE);
  display.display();
}

void setup() {
  Serial.begin(115200);
  ledcAttach(BUZZER, PWM_FREQ, 8);  // 8 位元：0～255
  ledcWrite(BUZZER, 0);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  for (int v = 255; v >= 0; v -= STEP) {
    show(v);
    Serial.print("BUZZER PWM = ");
    Serial.println(v);
    ledcWrite(BUZZER, v);
    delay(BEEP_MS);
    ledcWrite(BUZZER, 0);
    delay(PAUSE_MS);
  }
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print("Restart...");
  display.display();
  delay(GAP_MS);
}
