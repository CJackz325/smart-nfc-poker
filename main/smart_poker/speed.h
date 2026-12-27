// speed.h：量主迴圈一圈要多久（除錯用）。刷牌變慢時，打 speed 比較線上和離線的數字
#pragma once

unsigned long loopLastUs = 0, loopMaxUs = 0, loopSumUs = 0, loopCount = 0;

void speedTick() {
  unsigned long now = micros();
  if (loopLastUs) {
    unsigned long d = now - loopLastUs;
    loopMaxUs = max(loopMaxUs, d);
    loopSumUs += d;
    loopCount++;
  }
  loopLastUs = now;
  if (loopSumUs > 60000000UL) loopSumUs = loopCount = loopMaxUs = 0;   // 每分鐘重新算
}

void speedPrint() {
  Serial.printf("主迴圈：平均 %.2f ms，最慢 %.1f ms，Wi-Fi %s\n",
                loopCount ? loopSumUs / 1000.0 / loopCount : 0, loopMaxUs / 1000.0, netState == NET_OFF ? "關" : "開");
  loopSumUs = loopCount = loopMaxUs = 0;
}
