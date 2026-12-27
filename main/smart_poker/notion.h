// notion.h：把每局紀錄存到 Notion，也能把以前的紀錄抓回來
//
// 在自己的任務（第 0 核心）裡跑：連 Notion 一次要一兩秒，才不會卡住刷牌，也不會卡住網頁。
// 只在「線上」而且 secrets.h 有填金鑰時才會動。沒存到的局不會留著補傳。
#pragma once
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include "certs.h"

#ifndef NOTION_KEY              // secrets.h 沒填就不用 Notion
#define NOTION_KEY ""
#endif
#ifndef NOTION_DB
#define NOTION_DB ""
#endif

const char* NOTION_VERSION = "2026-12-01";
const int UPLOAD_TRIES = 3;                     // 一局最多試幾次
const unsigned long NOTION_CHECK_MS = 30000;    // 連不上時多久再檢查一次
const int HISTORY_MAX = 200;                    // 最多載入幾局

enum NotionState { NT_UNSET, NT_CHECKING, NT_OK, NT_NO_NET, NT_BAD_KEY, NT_NO_ACCESS, NT_ERROR };
volatile NotionState notionState = NOTION_KEY[0] && NOTION_DB[0] ? NT_CHECKING : NT_UNSET;

enum HistState { HS_IDLE, HS_WANTED, HS_LOADING, HS_DONE, HS_FAILED };
volatile HistState histState = HS_IDLE;
char (*histRows)[ROW_MAX] = nullptr;           // 載入的歷史紀錄，拿資料前要先拿到 dataLock
int histN = 0;

// 離線或沒填金鑰：不上傳。斷線中：直接算沒存到（不留著補傳）。其他：排隊上傳
UpState firstUpState() {
  if (netState == NET_OFF || notionState == NT_UNSET) return UP_NONE;
  return netState == NET_JOINED ? UP_QUEUED : UP_FAILED;
}

// ---------- 連線 ----------
// 回傳 HTTP 代碼（200 成功），小於 0 是網路問題
int notionCall(const char* method, const String& path, const char* body, Stream* out) {
  NetworkClientSecure tls;
  tls.setCACert(NOTION_CA);
  HTTPClient http;
  http.setReuse(false);
  http.setConnectTimeout(8000);
  http.setTimeout(10000);
  if (!http.begin(tls, "https://api.notion.com/v1/" + path)) return -1;
  http.addHeader("Authorization", "Bearer " NOTION_KEY);
  http.addHeader("Notion-Version", NOTION_VERSION);
  http.addHeader("Content-Type", "application/json");
  int code = http.sendRequest(method, (uint8_t*)body, strlen(body));
  if (code == 200 && out) {
    int n = http.writeToStream(out);
    if (n < 0) code = n;
  } else if (code != 200) {
    Serial.printf("!! Notion 回應 %d：%s\n", code, code > 0 ? http.getString().substring(0, 300).c_str() : http.errorToString(code).c_str());
  }
  http.end();
  return code;
}

NotionState stateOf(int code) {
  if (code == 200) return NT_OK;
  if (code < 0) return NT_NO_NET;
  if (code == 401) return NT_BAD_KEY;
  if (code == 403 || code == 404) return NT_NO_ACCESS;
  return NT_ERROR;
}

// 從 Notion 很長的回應裡，只挑出 v1| 開頭的那幾行和下一頁的位置，不用整包放進記憶體
struct RowPicker : Stream {
  const char* KEYS[2] = { "\"plain_text\":\"", "\"next_cursor\":\"" };
  int at[2] = { 0, 0 };
  int inside = -1;              // 正在讀哪一種值
  char val[ROW_MAX];
  int len = 0;
  int rows = 0;                 // 這次讀到幾行
  String cursor;

  size_t write(uint8_t c) override {
    if (inside >= 0) {
      if (c != '"') { if (len < ROW_MAX - 1) val[len++] = c; return 1; }
      val[len] = 0;
      if (inside == 1) cursor = val;
      else if (strncmp(val, "v1|", 3) == 0 && !strchr(val, '\\')) {
        rows++;
        Locked lock;
        if (histN < HISTORY_MAX) memcpy(histRows[histN++], val, len + 1);
      }
      inside = -1;
      return 1;
    }
    if (c == ' ' || c == '\n') return 1;
    for (int k = 0; k < 2; k++) {
      at[k] = c == KEYS[k][at[k]] ? at[k] + 1 : c == '"' ? 1 : 0;
      if (!KEYS[k][at[k]]) { inside = k; len = 0; at[0] = at[1] = 0; break; }
    }
    return 1;
  }
  size_t write(const uint8_t* b, size_t n) override { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
};

// ---------- 存一局 ----------
const char* whyText(const char* w) {
  const char* T[][2] = { { "Dealer BUST", "莊家爆牌" }, { "Player BUST", "玩家爆牌" }, { "Higher total", "玩家點數較大" },
                         { "Dealer higher", "莊家點數較大" }, { "Same total", "點數相同" }, { "Both Blackjack", "雙方 Blackjack" },
                         { "Blackjack!", "Blackjack" }, { "Dealer Blackjack", "莊家 Blackjack" } };
  for (auto& x : T) if (strcmp(w, x[0]) == 0) return x[1];
  return w;
}

int cardsText(const int8_t* c, int n, char* out, int cap) {   // 寫成 ♠9 ♦3，回傳點數
  JsonBuf j = { out, cap, 0 };
  int hand[MAX_HAND];
  for (int i = 0; i < n; i++) {
    hand[i] = c[i];
    j.add("%s%s", i ? " " : "", SUIT_UTF8[suitOf(c[i])]);
    if (rankOf(c[i]) == 9) j.add("10"); else j.add("%c", RANK_CHAR[rankOf(c[i])]);
  }
  return handValue(hand, n, nullptr);
}

void buildPage(const Round& x, char* out, int cap) {
  char id[32], line[ROW_MAX], p[96], d[96];
  roundId(x, id, sizeof(id));
  roundLine(x, line);
  int pv = cardsText(x.p, x.pn, p, sizeof(p)), dv = cardsText(x.d, x.dn, d, sizeof(d));
  auto text = [](JsonBuf& j, const char* key, const char* v) {
    j.add(",\"%s\":{\"rich_text\":[{\"text\":{\"content\":\"%s\"}}]}", key, v);
  };
  auto num = [](JsonBuf& j, const char* key, int v) { j.add(",\"%s\":{\"number\":%d}", key, v); };
  JsonBuf j = { out, cap, 0 };
  j.add("{\"parent\":{\"type\":\"data_source_id\",\"data_source_id\":\"" NOTION_DB "\"},\"properties\":{");
  j.add("\"局\":{\"title\":[{\"text\":{\"content\":\"#%d\"}}]}", x.no);
  if (x.t) {
    time_t t = x.t;
    struct tm tm;
    localtime_r(&t, &tm);
    char when[32];
    strftime(when, sizeof(when), "%Y-%m-%dT%H:%M:%S+08:00", &tm);
    j.add(",\"時間\":{\"date\":{\"start\":\"%s\"}}", when);
  }
  j.add(",\"模式\":{\"select\":{\"name\":\"%s\"}}", x.mode == 1 ? "模式 1 隨性玩" : "模式 2 跟建議");
  text(j, "玩家", p); num(j, "玩家點數", pv);
  text(j, "莊家", d); num(j, "莊家點數", dv);
  j.add(",\"結果\":{\"select\":{\"name\":\"%s\"}}", x.r == 'W' ? "勝" : x.r == 'L' ? "負" : "平手");
  text(j, "原因", whyText(x.why));
  num(j, "跟建議一致", x.same); num(j, "決定次數", x.dec);
  text(j, "編號", id);
  text(j, "data", line);
  j.add("}}");
}

const char* DB_QUERY = "data_sources/" NOTION_DB "/query?filter_properties%5B%5D=data";

// 上一次送出去後斷線，不確定有沒有存到 → 先用編號查，才不會存成兩筆
bool alreadySaved(const Round& x) {
  char id[32], body[160];
  roundId(x, id, sizeof(id));
  snprintf(body, sizeof(body), "{\"page_size\":1,\"filter\":{\"property\":\"編號\",\"rich_text\":{\"equals\":\"%s\"}}}", id);
  struct Finder : Stream {      // 有找到的話，回應裡會有一個 page
    const char* KEY = "\"object\":\"page\"";
    int at = 0; bool found = false;
    size_t write(uint8_t c) override {
      if (found || c == ' ' || c == '\n') return 1;
      at = c == KEY[at] ? at + 1 : c == '"' ? 1 : 0;
      if (!KEY[at]) { found = true; at = 0; }
      return 1;
    }
    size_t write(const uint8_t* b, size_t n) override { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
  } f;
  return notionCall("POST", DB_QUERY, body, &f) == 200 && f.found;
}

void setUp(uint32_t seq, UpState s) {
  Locked lock;
  Round& x = rounds[seq % ROUND_MAX];
  if (x.seq == seq) x.up = s;
  roundsVer = roundsVer + 1;
}

bool nextQueued(Round& out) {
  Locked lock;
  uint32_t from = roundSeq > ROUND_MAX ? roundSeq - ROUND_MAX : 0;
  for (uint32_t s = from; s < roundSeq; s++) {
    if (rounds[s % ROUND_MAX].up == UP_QUEUED) { out = rounds[s % ROUND_MAX]; return true; }
  }
  return false;
}

void uploadRound(const Round& x) {
  static char body[2048];
  buildPage(x, body, sizeof(body));
  setUp(x.seq, UP_SENDING);
  int code = 0;
  for (int i = 0; i < UPLOAD_TRIES; i++) {
    if (netState != NET_JOINED) { code = -1; break; }
    if (i) {
      vTaskDelay(pdMS_TO_TICKS(1500 * i));
      if (code < 0 && alreadySaved(x)) { code = 200; break; }
    }
    code = notionCall("POST", "pages", body, nullptr);
    if (code == 200 || (code >= 400 && code < 500 && code != 409 && code != 429)) break;   // 成功，或再試也一樣會錯
  }
  notionState = stateOf(code);
  bool ok = code == 200;
  setUp(x.seq, ok ? UP_SAVED : UP_FAILED);
  if (!ok) uploadFailed = true;
  Serial.printf(ok ? "Notion：第 %d 局已存\n" : "!! Notion：第 %d 局沒存到\n", x.no);
}

// ---------- 載入歷史紀錄（最新的 200 局） ----------
void loadHistory() {
  histState = HS_LOADING;
  if (!histRows) histRows = (char(*)[ROW_MAX])malloc(HISTORY_MAX * ROW_MAX);
  if (!histRows) { histState = HS_FAILED; return; }
  { Locked lock; histN = 0; }
  String cursor;
  int code;
  do {
    String body = "{\"page_size\":50,\"sorts\":[{\"timestamp\":\"created_time\",\"direction\":\"descending\"}]";
    if (cursor.length()) body += ",\"start_cursor\":\"" + cursor + "\"";
    body += "}";
    RowPicker pick;
    code = notionCall("POST", DB_QUERY, body.c_str(), &pick);
    cursor = pick.cursor;
  } while (code == 200 && cursor.length() && histN < HISTORY_MAX);
  notionState = stateOf(code);
  histState = code == 200 ? HS_DONE : HS_FAILED;
  Serial.printf("Notion：載入 %d 局%s\n", histN, code == 200 ? "" : "，中途失敗");
}

// ---------- 任務 ----------
void notionTask(void*) {
  unsigned long checkedAt = 0;
  bool wasUp = false;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(100));
    bool up = netState == NET_JOINED;
    if (up && !wasUp) {
      configTzTime("CST-8", "pool.ntp.org", "time.google.com");   // 台灣時間
      checkedAt = 0;
      if (notionState != NT_UNSET) notionState = NT_CHECKING;
    }
    wasUp = up;
    if (notionState == NT_UNSET) { if (histState == HS_WANTED) histState = HS_FAILED; continue; }
    Round x;
    if (nextQueued(x)) { uploadRound(x); continue; }              // 斷線的話會標成沒存到
    if (!up) { if (histState == HS_WANTED) histState = HS_FAILED; continue; }
    if (histState == HS_WANTED) { loadHistory(); continue; }
    if (notionState != NT_OK && (!checkedAt || millis() - checkedAt >= NOTION_CHECK_MS)) {
      notionState = stateOf(notionCall("GET", "data_sources/" NOTION_DB, "", nullptr));
      checkedAt = millis();
      if (notionState == NT_OK) Serial.println("Notion：已連上");
    }
  }
}

// loop() 一直呼叫：有一局沒存到就跳警告
void notionUpdate() {
  if (!uploadFailed || warnTitle) return;
  uploadFailed = false;
  warn("NOT SAVED", "Notion upload failed");
}

void notionBegin() {
  xTaskCreatePinnedToCore(notionTask, "notion", 12288, nullptr, 1, nullptr, 0);
}
