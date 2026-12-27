// cli.h：序列埠畫面的排版（Arduino IDE 不能清除畫面，所以印很多空行，把舊畫面往上推）
#pragma once

const char CLI_LINE[] = "+--------------------------------------------+\n";

// 這張牌讀了多久，跟刷牌結果或警告印在同一行；打字的牌沒有
char readInfo[48] = "";

void cliGap() {
  for (int i = 0; i < CLI_GAP; i++) Serial.write('\n');
}
