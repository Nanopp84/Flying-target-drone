/*
  按照你的流程 100% 客製版
  Nano Every + TM1637 4線數碼管
*/
#include <Arduino.h>
#include <TM1637Display.h>

//==================== 腳位定義 =====================
const int PIN_KEY1   = 2;    // 啟動/停止
const int PIN_KEY2   = 3;    // +0.5秒
const int PIN_KEY3   = 4;    // -0.5秒
const int PIN_RELAY1 = 5;    // 動作繼電器
const int PIN_RELAY2 = 9;    // 電源繼電器

const int PIN_CLK  = 8;      // TM1637 CLK
const int PIN_DIO  = 6;      // TM1637 DIO

TM1637Display display(PIN_CLK, PIN_DIO);

//==================== 系統參數 =====================
float setTime    = 3.0;    // 預設時間 3.0秒
float currentTime;
bool isRunning   = false;
bool isDelayMode = false;  // 啟動延遲3秒

unsigned long delayTimer;   // 延遲計時器
unsigned long runTimer;     // 倒數計時器

int repeatCount = 0;        // 重複次數
const int MAX_REPEAT = 6;   // 總共重複 6 次

//==================== 初始化 =====================
void setup() {
  pinMode(PIN_KEY1, INPUT_PULLUP);
  pinMode(PIN_KEY2, INPUT_PULLUP);
  pinMode(PIN_KEY3, INPUT_PULLUP);
  
  pinMode(PIN_RELAY1, OUTPUT);
  pinMode(PIN_RELAY2, OUTPUT);

  digitalWrite(PIN_RELAY1, LOW);
  digitalWrite(PIN_RELAY2, LOW);
  
  display.setBrightness(5);
  currentTime = setTime;
  display.showNumberDec(30, true); // 開機顯示 3.0
}

//==================== 主迴圈 =====================
void loop() {
  handleKey();
  
  if (isRunning) {
    runSequence();
  } else {
    showSetTime(); // 待機模式：顯示設定時間
  }
}

//==================== 按鍵處理 =====================
void handleKey() {
  static unsigned long lastKeyTime = 0;
  if (millis() - lastKeyTime < 200) return; // 防抖

  // 按鍵1：啟動 / 停止
  if (digitalRead(PIN_KEY1) == LOW) {
    lastKeyTime = millis();
    isRunning = !isRunning;

    if (isRunning) {
      // 啟動流程
      digitalWrite(PIN_RELAY2, HIGH);  // 開繼電器2
      isDelayMode = true;
      delayTimer = millis();
      repeatCount = 0;
    } else {
      // 強制停止
      digitalWrite(PIN_RELAY1, LOW);
      digitalWrite(PIN_RELAY2, LOW);
      isDelayMode = false;
      repeatCount = 0;
      currentTime = setTime;
    }
  }

  // 待機模式才能調時間
  if (!isRunning) {
    // 按鍵2：+0.5秒
    if (digitalRead(PIN_KEY2) == LOW) {
      lastKeyTime = millis();
      setTime += 0.5;
      currentTime = setTime;
    }
    // 按鍵3：-0.5秒
    if (digitalRead(PIN_KEY3) == LOW && setTime > 0.5) {
      lastKeyTime = millis();
      setTime -= 0.5;
      currentTime = setTime;
    }
  }
}

//==================== 主要運行流程 =====================
void runSequence() {
  // 1. 剛啟動 → 延遲 3 秒
  if (isDelayMode) {
    if (millis() - delayTimer < 3000) {
      display.showNumberDec(0, true); // 顯示 0.0
      return;
    } else {
      isDelayMode = false;
      currentTime = setTime;
      runTimer = millis();
    }
  }

  // 2. 倒數計時
  if (millis() - runTimer >= 100) {
    runTimer = millis();
    currentTime -= 0.1;
  }

  showFloatTime(); // 顯示 3.0 / 2.5 這種格式

  // 3. 倒數歸零 → 動作繼電器1
  if (currentTime <= 0) {
    // 繼電器1 打開 1 秒
    digitalWrite(PIN_RELAY1, HIGH);
    delay(1000);
    digitalWrite(PIN_RELAY1, LOW);

    repeatCount++;
    currentTime = setTime; // 回到設定時間，重新倒數
  }

  // 4. 重複 6 次後結束
  if (repeatCount >= MAX_REPEAT) {
    delay(1000);          // 最後延遲 1 秒
    digitalWrite(PIN_RELAY2, LOW); // 關閉繼電器2
    isRunning = false;
    repeatCount = 0;
    currentTime = setTime;
  }
}

//==================== 顯示小數點時間（3.0 / 2.5） =====================
void showFloatTime() {
  int val = currentTime * 10;
  display.showNumberDecEx(val, 0b01000000, true);
}

//==================== 待機模式：顯示設定時間 =====================
void showSetTime() {
  int val = setTime * 10;
  display.showNumberDecEx(val, 0b01000000, true);
}