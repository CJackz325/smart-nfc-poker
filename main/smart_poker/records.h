// records.h：每局紀錄（只放在記憶體，關機就沒了；長期保存靠 Notion）
//
// 一局結算後，按 YES 或刷下一局的牌就會呼叫 roundSaved()，在這裡留一筆。
// 刷牌的核心寫、網路的核心讀，所以都要先拿到 dataLock。
#pragma once
#include <time.h>

enum UpState : uint8_t { UP_NONE, UP_QUEUED, UP_SENDING, UP_SAVED, UP_FAILED };  // 沒上傳（離線）、排隊、上傳中、已存、沒存到

struct Round {
  uint32_t seq;                 // 開機後第幾筆
  uint32_t t;                   // 時間（Unix 秒），還沒對到時間就是 0
  int no;
  uint8_t mode, pn, dn, same, dec;   // same / dec：跟建議一致的次數 / 總決定次數
  int8_t p[MAX_HAND], d[MAX_HAND];
  char r;                       // W 勝、L 負、P 平手
  const char* why;
  UpState up;
};

const int ROUND_MAX = 200;      // 最多留幾局，超過就丟掉最舊的
Round rounds[ROUND_MAX];
uint32_t roundSeq = 0;          // 已經有幾筆（下一筆放在 roundSeq % ROUND_MAX）
volatile uint32_t roundsVer = 0;     // 紀錄或上傳狀態每變一次就加 1，網頁看到變了才來拿
volatile bool uploadFailed = false;  // 有一局沒存到，等 loop() 跳警告
SemaphoreHandle_t dataLock;
uint32_t bootId;                // 每次開機不同
UpState firstUpState();         // 在 notion.h：新的一局要排隊上傳還是不上傳

struct Locked {                 // 拿到鎖，離開 { } 時自動放開
  Locked() { xSemaphoreTake(dataLock, portMAX_DELAY); }
  ~Locked() { xSemaphoreGive(dataLock); }
};

void recordsBegin() {
  dataLock = xSemaphoreCreateMutex();
  bootId = esp_random();
}

// game.h 在一局確定後呼叫
void roundSaved() {
  Round x = {};
  time_t now = time(nullptr);
  x.t = now > 1700000000 ? now : 0;
  x.no = roundNumber();
  x.mode = mode;
  x.pn = pN;
  x.dn = dN;
  for (int i = 0; i < pN; i++) x.p[i] = pCards[i];
  for (int i = 0; i < dN; i++) x.d[i] = dCards[i];
  x.same = decSame;
  x.dec = decTotal;
  x.r = isWin() ? 'W' : isLose() ? 'L' : 'P';
  x.why = reason;
  x.up = firstUpState();
  Locked lock;
  x.seq = roundSeq;
  rounds[roundSeq % ROUND_MAX] = x;
  roundSeq = roundSeq + 1;
  roundsVer = roundsVer + 1;
}

// 每局唯一的編號：有時間用時間，沒有就用開機代碼
void roundId(const Round& x, char* out, int cap) {
  if (x.t) {
    time_t t = x.t;
    struct tm tm;
    localtime_r(&t, &tm);
    int n = strftime(out, cap, "%Y%m%d-%H%M%S", &tm);
    snprintf(out + n, cap - n, "-%d", x.no);
  } else snprintf(out, cap, "%08lX-%lu", (unsigned long)bootId, (unsigned long)x.seq);
}

// 一局寫成一行：v1|編號|時間|局|模式|玩家牌|莊家牌|勝負|原因|一致|決定
// 網頁和 Notion 的 data 欄都用這個格式，載入歷史紀錄時才能直接用
const int ROW_MAX = 176;
void roundLine(const Round& x, char* out) {
  char id[32];
  roundId(x, id, sizeof(id));
  JsonBuf j = { out, ROW_MAX, 0 };
  j.add("v1|%s|%lu|%d|%d|", id, (unsigned long)x.t, x.no, x.mode);
  for (int i = 0; i < x.pn; i++) j.add("%s%d", i ? "," : "", x.p[i]);
  j.add("|");
  for (int i = 0; i < x.dn; i++) j.add("%s%d", i ? "," : "", x.d[i]);
  j.add("|%c|%s|%d|%d", x.r, x.why, x.same, x.dec);
}
