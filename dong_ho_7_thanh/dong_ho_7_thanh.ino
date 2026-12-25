#include <ThreeWire.h>
#include <RtcDS1302.h>

// --- Khai báo chân module RTC DS1302 ---
// Thứ tự tham số ThreeWire: (DAT/IO, CLK/SCLK, RST/CE)
const int DS1302_DAT = 4;
const int DS1302_CLK = 5;
const int DS1302_RST = 2;

ThreeWire myWire(DS1302_DAT, DS1302_CLK, DS1302_RST);
RtcDS1302<ThreeWire> Rtc(myWire);

// --- Khai báo chân LED 7 thanh 4 số 5641AS (Âm chung / Common Cathode) ---
// Thứ tự các thanh: A, B, C, D, E, F, G, DP
const int segPins[8] = {6, 7, 8, 9, 10, 11, 12, 3};
// Thứ tự 4 chữ số: DIG.1 (chục giờ), DIG.2 (đơn vị giờ), DIG.3 (chục phút), DIG.4 (đơn vị phút)
const int digitPins[4] = {A0, A1, A2, A3};

// --- Khai báo chân báo thức và nút tắt ---
const int BUZZER_PIN = A4;
const int BUTTON_PIN = A5; // Nút nhấn thường mở nối về GND (dùng INPUT_PULLUP)

// --- Cài đặt giờ báo thức (15:05) ---
const int ALARM_HOUR   = 6;
const int ALARM_MINUTE = 0;

// Bảng mã bit cho các số 0..9 (bit 0 = A, ..., bit 6 = G, bit 7 = DP)
const byte DIGIT_PATTERNS[10] = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
};

const byte PATTERN_DASH = 0b01000000; // Ký tự '-' (chỉ sáng thanh G)
const byte BIT_DP       = 0b10000000; // Dấu chấm thập phân DP

// Bộ đệm 4 chữ số đang hiển thị
byte displayBuffer[4] = {0, 0, 0, 0};

// Biến quét LED từng thanh (không dùng delay)
unsigned long lastScanMicros = 0;
const unsigned long scanIntervalMicros = 1000; // 1ms/thanh (~125 Hz toàn màn hình)
int currentSeg = 0;

// Biến đọc thời gian từ DS1302
unsigned long lastPollMillis = 0;
const unsigned long pollIntervalMillis = 250;
int lastSecond = -1;

// Biến trạng thái báo thức và nhịp còi "bíp - bíp - bíp - bíp - nghỉ"
bool alarmActive = false;
bool alarmTriggeredForThisMinute = false;
const unsigned long alarmStepDurations[8] = {150, 100, 150, 100, 150, 100, 150, 500};
const int ALARM_STEPS = 8;
const unsigned int ALARM_FREQ = 2500; // Tần số cộng hưởng rõ của passive buzzer
int alarmStep = 0;
unsigned long lastAlarmStepMillis = 0;

// Biến chống dội phím (debounce) cho nút nhấn tắt báo thức
int lastButtonReading = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceMillis = 0;
const unsigned long DEBOUNCE_MS = 30;

// Hàm quét từng thanh trên tối đa 4 số (chống bóng mờ và đảm bảo sáng đều)
void refreshDisplay() {
  unsigned long nowMicros = micros();
  if (nowMicros - lastScanMicros < scanIntervalMicros) {
    return;
  }
  lastScanMicros = nowMicros;

  // Tắt toàn bộ 4 số và thanh trước đó để tránh bóng mờ
  for (int d = 0; d < 4; d++) {
    digitalWrite(digitPins[d], HIGH); // Âm chung: HIGH = TẮT
  }
  digitalWrite(segPins[currentSeg], LOW); // Thanh dương: LOW = TẮT

  // Chuyển sang thanh kế tiếp (0..7 tương ứng A..DP)
  currentSeg = (currentSeg + 1) & 0x07;

  // Bật những số cần sáng thanh hiện tại
  byte mask = (1 << currentSeg);
  for (int d = 0; d < 4; d++) {
    if (displayBuffer[d] & mask) {
      digitalWrite(digitPins[d], LOW); // Âm chung: LOW = SÁNG
    }
  }

  // Cấp nguồn cho thanh hiện tại
  digitalWrite(segPins[currentSeg], HIGH); // Thanh dương: HIGH = SÁNG
}

void updateClockBuffer(int hour, int minute, int second) {
  displayBuffer[0] = DIGIT_PATTERNS[hour / 10];
  displayBuffer[1] = DIGIT_PATTERNS[hour % 10];
  displayBuffer[2] = DIGIT_PATTERNS[minute / 10];
  displayBuffer[3] = DIGIT_PATTERNS[minute % 10];

  // Bật dấu chấm "." ở chữ số thứ 2 vào giây chẵn, tắt vào giây lẻ
  if (second % 2 == 0) {
    displayBuffer[1] |= BIT_DP;
  }
}

void startAlarm() {
  alarmActive = true;
  alarmStep = 0;
  lastAlarmStepMillis = millis();
  tone(BUZZER_PIN, ALARM_FREQ);

  Serial.print(">>> BAO THUC ");
  if (ALARM_HOUR < 10) Serial.print('0');
  Serial.print(ALARM_HOUR);
  Serial.print(':');
  if (ALARM_MINUTE < 10) Serial.print('0');
  Serial.print(ALARM_MINUTE);
  Serial.println("! Nhan nut de tat. <<<");
}

void stopAlarm() {
  alarmActive = false;
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW); // Đảm bảo ngắt hẳn điện áp DC khỏi buzzer
  Serial.println("Da tat bao thuc.");
}

// Tạo nhịp chuông liên tục không chặn luồng quét LED
void updateAlarmSound() {
  if (!alarmActive) {
    return;
  }

  unsigned long nowMillis = millis();
  if (nowMillis - lastAlarmStepMillis >= alarmStepDurations[alarmStep]) {
    lastAlarmStepMillis = nowMillis;
    alarmStep = (alarmStep + 1) % ALARM_STEPS;

    // Bước chẵn (0, 2, 4, 6): phát âm thanh; bước lẻ (1, 3, 5, 7): nghỉ
    if (alarmStep % 2 == 0) {
      tone(BUZZER_PIN, ALARM_FREQ);
    } else {
      noTone(BUZZER_PIN);
    }
  }
}

// Kiểm tra nút nhấn thường mở (kèm chống dội phím) để tắt báo thức
void checkStopButton() {
  int reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {
    lastDebounceMillis = millis();
    lastButtonReading = reading;
  }

  if ((millis() - lastDebounceMillis) >= DEBOUNCE_MS) {
    if (reading != buttonState) {
      buttonState = reading;
      // Nút thường mở nối về GND nên khi nhấn sẽ chuyển xuống LOW
      if (buttonState == LOW && alarmActive) {
        stopAlarm();
      }
    }
  }
}

void setup() {
  Serial.begin(9600);

  // Cấu hình 8 chân thanh là OUTPUT và tắt mặc định
  for (int i = 0; i < 8; i++) {
    pinMode(segPins[i], OUTPUT);
    digitalWrite(segPins[i], LOW);
  }
  // Cấu hình 4 chân chọn số (A0-A3) là OUTPUT và tắt mặc định
  for (int d = 0; d < 4; d++) {
    pinMode(digitPins[d], OUTPUT);
    digitalWrite(digitPins[d], HIGH);
  }

  // Cấu hình còi và nút nhấn tắt báo thức
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Khởi động DS1302 và đồng bộ giờ từ máy tính nếu cần
  Rtc.Begin();
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);

  if (!Rtc.IsDateTimeValid()) {
    Serial.println("RTC mat thoi gian, dang cai dat theo may tinh...");
    Rtc.SetDateTime(compiled);
  }
  if (Rtc.GetIsWriteProtected()) {
    Rtc.SetIsWriteProtected(false);
  }
  if (!Rtc.GetIsRunning()) {
    Rtc.SetIsRunning(true);
  }
  RtcDateTime now = Rtc.GetDateTime();
  if (now < compiled) {
    Serial.println("Dang cap nhat thoi gian moi nhat tu may tinh...");
    Rtc.SetDateTime(compiled);
  }
}

void loop() {
  // Luôn gọi 3 hàm này liên tục để LED sáng đều, còi kêu đúng nhịp và bắt nút tức thì
  refreshDisplay();
  checkStopButton();
  updateAlarmSound();

  unsigned long nowMillis = millis();
  if (nowMillis - lastPollMillis < pollIntervalMillis) {
    return;
  }
  lastPollMillis = nowMillis;

  RtcDateTime now = Rtc.GetDateTime();
  if (!now.IsValid()) {
    for (int d = 0; d < 4; d++) {
      displayBuffer[d] = PATTERN_DASH;
    }
    if (lastSecond != -2) {
      Serial.println("Loi doc RTC! Kiem tra lai day noi DS1302 va pin CR2032.");
      lastSecond = -2;
    }
    return;
  }

  int hour   = now.Hour();
  int minute = now.Minute();
  int second = now.Second();

  // Kiểm tra kích hoạt báo thức tại 15:05
  if (hour == ALARM_HOUR && minute == ALARM_MINUTE) {
    if (!alarmTriggeredForThisMinute && !alarmActive) {
      startAlarm();
      alarmTriggeredForThisMinute = true;
    }
  } else {
    // Rời khỏi phút 15:05 -> mở khóa để ngày hôm sau báo thức lại
    // (Không tự tắt alarmActive: chỉ dừng khi người dùng nhấn nút)
    alarmTriggeredForThisMinute = false;
  }

  if (second != lastSecond) {
    lastSecond = second;
    updateClockBuffer(hour, minute, second);

    char buffer[25];
    snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d  %02d/%02d/%04d",
             hour, minute, second, now.Day(), now.Month(), now.Year());
    Serial.println(buffer);
  }
}
