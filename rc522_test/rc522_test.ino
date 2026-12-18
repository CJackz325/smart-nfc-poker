// RC522 讀卡測試：讀到卡片就在序列埠和 OLED 顯示 UID、卡片類型、讀取次數
// 接線：RC522 SDA(SS)→GPIO5、SCK→18、MOSI→23、MISO→19、RST→4、3.3V→3V3（不可接 5V）、GND→GND、IRQ 不接
//       OLED SDA→21、SCL→22、VCC→3V3、GND→GND
//       有源蜂鳴器：長腳(+)→100Ω 電阻→GPIO16、短腳(-)→GND（電阻可降低音量，也保護腳位）
// 函式庫：MFRC522（作者 GithubCommunity）、Adafruit SSD1306、Adafruit GFX
// 序列埠監控視窗設 115200
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int SS_PIN = 5, RST_PIN = 4;
const int BUZZER = 16;
MFRC522 rfid(SS_PIN, RST_PIN);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

int readCount = 0;
String lastUid = "";
String lastType = "";
float iconAngle = 0;   // 右上角兩張牌圖示目前的角度（度）

// 畫一張旋轉過的牌（cx,cy 為圖示中心，ox,oy 為這張牌相對中心的位移）
void drawCard(float cx, float cy, float ox, float oy, float deg) {
  const float w = 4, h = 5.5;  // 半寬、半高（整張 8×11）
  float r = deg * PI / 180.0, c = cos(r), s = sin(r);
  float px[4], py[4];
  float lx[4] = { ox - w, ox + w, ox + w, ox - w };
  float ly[4] = { oy - h, oy - h, oy + h, oy + h };
  for (int i = 0; i < 4; i++) {
    px[i] = cx + lx[i] * c - ly[i] * s;
    py[i] = cy + lx[i] * s + ly[i] * c;
  }
  // 先塗黑（蓋住後面那張），再畫白框
  display.fillTriangle(px[0], py[0], px[1], py[1], px[2], py[2], SSD1306_BLACK);
  display.fillTriangle(px[0], py[0], px[2], py[2], px[3], py[3], SSD1306_BLACK);
  for (int i = 0; i < 4; i++) {
    int j = (i + 1) % 4;
    display.drawLine(px[i], py[i], px[j], py[j], SSD1306_WHITE);
  }
}

// 右上角：兩張疊在一起的牌
void drawIcon(float deg) {
  drawCard(115, 10, -2, -2, deg);  // 後面那張
  drawCard(115, 10, 2, 2, deg);    // 前面那張
}

// 畫讀卡結果畫面
void drawCardScreen(float deg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("CARD #");
  display.print(readCount);
  drawIcon(deg);
  display.setTextSize(2);
  display.setCursor(0, 22);
  display.print(lastUid.substring(0, 5));   // UID 前兩組
  display.setCursor(0, 40);
  display.print(lastUid.substring(6));      // UID 後兩組
  display.setTextSize(1);
  display.setCursor(0, 57);
  display.print(lastType);
  display.display();
}

// 把 UID 轉成像 "A1 B2 C3 D4" 的字串
String uidToString() {
  String s = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) s += "0";
    s += String(rfid.uid.uidByte[i], HEX);
    if (i < rfid.uid.size - 1) s += " ";
  }
  s.toUpperCase();
  return s;
}

void showWaiting(byte version) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("RC522 ver: 0x");
  display.print(version, HEX);
  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print("Scan card");
  display.setTextSize(1);
  display.setCursor(0, 54);
  display.print("Reads: ");
  display.print(readCount);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  delay(500);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
  Wire.setClock(400000);  // I2C 加速，旋轉動畫比較順

  SPI.begin(18, 19, 23, SS_PIN);  // SCK, MISO, MOSI, SS
  rfid.PCD_Init();
  delay(50);

  // 檢查 RC522 有沒有接好：正常是 0x91 或 0x92（相容晶片可能是 0x88、0xB2）
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.print("RC522 版本：0x");
  Serial.println(version, HEX);
  if (version == 0x00 || version == 0xFF) {
    Serial.println("找不到 RC522，請檢查接線！");
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.println("RC522");
    display.println("NOT FOUND");
    display.setTextSize(1);
    display.println();
    display.println("Check wiring!");
    display.display();
    while (true) delay(1000);
  }
  Serial.println("請把卡片靠近讀卡機...");
  showWaiting(version);
}

void loop() {
  // 沒有新卡片就不做事
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  readCount++;
  String uid = uidToString();
  MFRC522::PICC_Type type = rfid.PICC_GetType(rfid.uid.sak);

  // 序列埠
  Serial.print("[");
  Serial.print(readCount);
  Serial.print("] UID: ");
  Serial.print(uid);
  Serial.print("  類型: ");
  Serial.println(rfid.PICC_GetTypeName(type));

  // OLED：每讀一次，右上角的兩張牌就往右（順時針）轉 90 度，
  // 就算連續刷同一張卡，也看得出來有讀到新的一次
  lastUid = uid;
  lastType = rfid.PICC_GetTypeName(type);
  // 蜂鳴器「嗶」一聲（約 60ms），跟旋轉動畫同時進行
  digitalWrite(BUZZER, HIGH);
  float from = iconAngle;
  for (int f = 1; f <= 8; f++) {
    drawCardScreen(from + 90.0 * f / 8);
    if (f == 2) digitalWrite(BUZZER, LOW);
    delay(25);
  }
  digitalWrite(BUZZER, LOW);
  iconAngle = from + 90;
  if (iconAngle >= 360) iconAngle -= 360;

  // 讓這張卡進入休眠，拿開再放回來才會再讀一次
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
