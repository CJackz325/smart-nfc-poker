// LED 紅綠燈模組測試（模組板上已有限流電阻，直接接 GPIO）
// 接線：R→GPIO13、Y→GPIO14、G→GPIO33、GND→GND
const int RED = 13, YELLOW = 14, GREEN = 33;

void allOff() {
  digitalWrite(RED, LOW);
  digitalWrite(YELLOW, LOW);
  digitalWrite(GREEN, LOW);
}

void blink(int pin, int times, int ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(pin, HIGH); delay(ms);
    digitalWrite(pin, LOW);  delay(ms);
  }
}

void setup() {
  pinMode(RED, OUTPUT);
  pinMode(YELLOW, OUTPUT);
  pinMode(GREEN, OUTPUT);
  allOff();
}

void loop() {
  // 1. 一般紅綠燈
  digitalWrite(GREEN, HIGH);  delay(2000); allOff();
  digitalWrite(YELLOW, HIGH); delay(1000); allOff();
  digitalWrite(RED, HIGH);    delay(2000); allOff();
  delay(500);

  // 2. 專案狀態燈示範
  digitalWrite(YELLOW, HIGH); delay(1500); allOff(); // 黃燈：等待刷牌
  blink(GREEN, 1, 300);                              // 綠燈閃一下：讀取成功
  delay(500);
  blink(RED, 3, 150);                                // 紅燈快閃三下：錯誤（重複牌、漏讀）
  delay(1000);
}
