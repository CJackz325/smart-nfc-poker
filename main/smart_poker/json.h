// json.h：把文字一段一段接起來，超過長度會自動截斷，不會寫壞記憶體
#pragma once

struct JsonBuf {
  char* s; int cap; int len;
  void add(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(s + len, cap - len, fmt, a);
    va_end(a);
    if (n > 0) len = min(len + n, cap - 1);
  }
};
