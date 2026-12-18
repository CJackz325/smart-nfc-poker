// 智慧感應撲克牌系統：OLED 畫面預覽（模擬資料，不需要讀卡機）
// 接線：SDA 21、SCL 22、VCC 3V3、GND GND
// 函式庫：Adafruit SSD1306、Adafruit GFX
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// CP437 字型裡的花色符號
const char HEART = 3, DIAMOND = 4, CLUB = 5, SPADE = 6;

struct Card { const char* rank; char suit; };

// 模擬牌局：玩家 K♠ 5♥，莊家 6♦ + 暗牌 10♣，莊家補 8♥ 爆牌
Card player[] = { {"K", SPADE}, {"5", HEART} };
Card dealer[] = { {"6", DIAMOND}, {"10", CLUB}, {"8", HEART} };

int rc = 2;          // 模擬：這副牌之前已累積的 Hi-Lo 流水數
int cardsLeft = 35;  // 模擬：發牌前剩餘張數

void header(const char* text) {
  display.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(2, 1);
  display.print(text);
  display.setTextColor(SSD1306_WHITE);
}

void printHand(int y, const char* label, Card* cards, int n, bool hideLast, int total) {
  display.setCursor(0, y);
  display.print(label);
  for (int i = 0; i < n; i++) {
    if (hideLast && i == n - 1) {
      display.print("[?]");
    } else {
      display.print(cards[i].rank);
      display.write(cards[i].suit);
      display.print(' ');
    }
  }
  if (total > 0) {
    display.setCursor(104, y);
    display.print('=');
    display.print(total);
  }
}

void printCount(int y) {
  float tc = rc / (cardsLeft / 52.0);
  display.setCursor(0, y);
  display.print("RC ");
  if (rc >= 0) display.print('+');
  display.print(rc);
  display.print("  TC ");
  if (tc >= 0) display.print('+');
  display.print(tc, 1);
}

void printLeft(int y) {
  display.setCursor(0, y);
  display.print("Cards left: ");
  display.print(cardsLeft);
}

// 1. 開機畫面
void sceneBoot() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(19, 8);
  display.print("Smart NFC Poker");
  display.drawLine(0, 20, 127, 20, SSD1306_WHITE);
  display.setCursor(4, 28);
  display.print("Mode 2: Player view");
  display.setCursor(4, 44);
  display.print("Shuffle, then deal");
  display.display();
  delay(2500);
}

// 2. 初始發牌：玩家 → 莊家明牌 → 玩家 → 莊家暗牌
void sceneDeal() {
  int pN = 0, dN = 0;
  const int order[] = { 0, 1, 0, 1 };  // 0 = 玩家，1 = 莊家
  const int hiLo[] = { -1, +1, +1, 0 }; // K、6、5、暗牌先不算
  for (int step = 0; step < 4; step++) {
    if (order[step] == 0) pN++; else dN++;
    rc += hiLo[step];
    cardsLeft--;
    display.clearDisplay();
    header("MODE2   DEALING...");
    printHand(14, "P: ", player, pN, false, 0);
    printHand(26, "D: ", dealer, dN, dN == 2, 0);
    printCount(40);
    printLeft(54);
    display.display();
    delay(1200);
  }
}

// 3. 玩家回合（對應報告裡的主畫面範例）
void scenePlayerTurn() {
  display.clearDisplay();
  header("MODE2   PLAYER TURN");
  printHand(12, "P: ", player, 2, false, 15);
  printHand(22, "D: ", dealer, 2, true, 0);
  printCount(34);
  display.setCursor(0, 44);
  display.print("Bust 38%  Adv:STAND");
  printLeft(54);
  display.display();
  delay(4000);
}

// 4. 莊家回合：翻暗牌、補牌
void sceneDealerTurn() {
  // 翻開暗牌 10♣，這時才計入 Hi-Lo
  rc += -1;
  display.clearDisplay();
  header("MODE2   DEALER TURN");
  printHand(12, "P: ", player, 2, false, 15);
  printHand(22, "D: ", dealer, 2, false, 16);
  printCount(34);
  display.setCursor(0, 44);
  display.print("Hole card revealed");
  printLeft(54);
  display.display();
  delay(2500);

  // 莊家 16 點，必須補牌：8♥
  rc += 0;
  cardsLeft--;
  display.clearDisplay();
  header("MODE2   DEALER TURN");
  printHand(12, "P: ", player, 2, false, 15);
  printHand(22, "D: ", dealer, 3, false, 24);
  printCount(34);
  display.setCursor(0, 44);
  display.print("Dealer BUST!");
  printLeft(54);
  display.display();
  delay(2500);
}

// 5. 結算
void sceneResult() {
  display.clearDisplay();
  header("RESULT");
  display.setTextSize(2);
  display.setCursor(4, 18);
  display.print("PLAYER");
  display.setCursor(4, 36);
  display.print("WINS!");
  display.setTextSize(1);
  display.setCursor(80, 22);
  display.print("P 15");
  display.setCursor(80, 38);
  display.print("D 24");
  display.setCursor(0, 56);
  display.print("Deal to start next");
  display.display();
  delay(3000);
}

// 6. 統計畫面（按「切換」鍵進入）
void sceneStats() {
  display.clearDisplay();
  header("STATS");
  display.setCursor(0, 14);
  display.print("A:2 2:1 3:2 4:1 5:3");
  display.setCursor(0, 24);
  display.print("6:2 7:1 8:2 9:0 T:7");
  display.drawLine(0, 36, 127, 36, SSD1306_WHITE);
  display.setCursor(0, 42);
  display.print("Win 3  Lose 2  Push 1");
  printLeft(54);
  display.display();
  delay(3500);
}

// 7. 防呆訊息
void sceneError(const char* line1, const char* line2) {
  display.clearDisplay();
  header("! WARNING");
  display.setTextSize(2);
  display.setCursor(4, 22);
  display.print(line1);
  display.setTextSize(1);
  display.setCursor(4, 48);
  display.print(line2);
  display.display();
  delay(2000);
}

void setup() {
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED 找不到");
    while (true);
  }
  display.cp437(true);  // 開啟花色符號
}

void loop() {
  rc = 2;
  cardsLeft = 35;
  sceneBoot();
  sceneDeal();
  scenePlayerTurn();
  sceneDealerTurn();
  sceneResult();
  sceneStats();
  sceneError("DUPLICATE", "Card already dealt");
  sceneError("MISS READ", "Please swipe again");
}
