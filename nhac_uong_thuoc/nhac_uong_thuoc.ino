#include <LiquidCrystal.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>
#include <DHT.h>
#include <math.h>

// --- 1. Khai báo chân LCD 1602 (đấu trực tiếp chế độ 4-bit, không I2C) ---
const int LCD_RS = 7;
const int LCD_E  = 8;
const int LCD_D4 = 9;
const int LCD_D5 = 10;
const int LCD_D6 = 11;
const int LCD_D7 = 12;
LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

// --- 2. Khai báo chân module RTC DS1302 ---
// Thứ tự tham số ThreeWire: (DAT/IO, CLK/SCLK, RST/CE)
const int DS1302_DAT = 4;
const int DS1302_CLK = 5;
const int DS1302_RST = 2;
ThreeWire myWire(DS1302_DAT, DS1302_CLK, DS1302_RST);
RtcDS1302<ThreeWire> Rtc(myWire);

// --- 3. Khai báo cảm biến DHT11 ---
const int DHT_PIN = 3;
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// --- 4. Khai báo đèn LED báo thuốc, còi và nút nhấn tắt ---
const int LED_PIN    = 6;  // Nối qua điện trở 220 Ohm về GND
const int BUZZER_PIN = A4; // Passive buzzer 2 chân
const int BUTTON_PIN = A5; // Nút nhấn thường mở nối về GND (INPUT_PULLUP)

// --- 5. Cài đặt giờ uống thuốc hàng ngày (06:00 sáng) ---
const int ALARM_HOUR   = 6;
const int ALARM_MINUTE = 0;

// Múi giờ Việt Nam (UTC+7) để tính lịch âm
const int TIMEZONE_VN = 7;

// --- Biến lưu dữ liệu cảm biến DHT11 ---
int currentTemp = 0;
int currentHum  = 0;
bool dhtValid   = false;
unsigned long lastDhtMillis = 0;
const unsigned long DHT_INTERVAL_MS = 2500;

// --- Biến đọc RTC định kỳ ---
unsigned long lastRtcPollMillis = 0;
const unsigned long RTC_POLL_MS = 250;
int lastSecond = -1;
bool rtcWasInvalid = false;

// --- Biến trạng thái báo thuốc, nhịp chuông + LED ---
bool alarmActive = false;
bool alarmTriggeredForThisMinute = false;
const unsigned long alarmStepDurations[8] = {200, 150, 200, 150, 200, 150, 200, 500};
const int ALARM_STEPS = 8;
const unsigned int ALARM_FREQ = 2500;
int alarmStep = 0;
unsigned long lastAlarmStepMillis = 0;

// Biến nhấp nháy chữ "UONG THUOC TG" ở hàng trên mỗi 1 giây
bool alarmBlinkState = true;
unsigned long lastBlinkMillis = 0;
const unsigned long ALARM_BLINK_MS = 1000;

// Biến chống dội phím (debounce) cho nút nhấn thường mở
int lastButtonReading = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceMillis = 0;
const unsigned long DEBOUNCE_MS = 30;

// Tên thứ trong tuần (0 = Chủ nhật .. 6 = Thứ bảy)
const char* DAY_NAMES[7] = {"CN", "T2", "T3", "T4", "T5", "T6", "T7"};

// Cache lịch âm (chỉ tính lại khi sang ngày dương mới)
int lastSolarDay = -1, lastSolarMonth = -1, lastSolarYear = -1;
int lunarDay = 1, lunarMonth = 1, lunarYear = 2026, lunarLeap = 0;
int solarDow = 0;

// =====================================================================
// THUẬT TOÁN ĐỔI DƯƠNG LỊCH -> ÂM LỊCH VIỆT NAM (HỒ NGỌC ĐỨC, UTC+7)
// =====================================================================
long jdFromDate(int dd, int mm, int yy) {
  long a = (14 - mm) / 12;
  long y = (long)yy + 4800 - a;
  long m = (long)mm + 12 * a - 3;
  return dd + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}

float wrap360(float deg) {
  while (deg >= 360.0f) deg -= 360.0f;
  while (deg < 0.0f)    deg += 360.0f;
  return deg;
}

long getNewMoonDay(long k, int timeZone) {
  long dk = k - 1237L;
  float dkf = (float)dk;
  float T  = (float)k / 1236.85f;
  float T2 = T * T;
  float T3 = T2 * T;
  const float dr = 0.0174532925f;

  long jdInt = 2451550L + 29L * dk;
  float jdFrac = 0.09752716f + 0.53058868f * dkf + 0.0001178f * T2 - 0.000000155f * T3;
  float arg1 = wrap360(166.56f + 132.87f * T - 0.009173f * T2);
  jdFrac += 0.00033f * sin(arg1 * dr);

  float M   = wrap360(2.549671f   + (float)((29L * dk) % 360L) + 0.10535608f * dkf - 0.0000333f * T2);
  float Mpr = wrap360(201.552940f + (float)((25L * dk) % 360L) + 0.81691806f * dkf + 0.0107306f * T2);
  float F   = wrap360(160.712891f + (float)((30L * dk) % 360L) + 0.67050646f * dkf - 0.0016528f * T2);

  float Mr   = M * dr;
  float Mprr = Mpr * dr;
  float Fr   = F * dr;

  float C1 = (0.1734f - 0.000393f * T) * sin(Mr) + 0.0021f * sin(2.0f * Mr);
  C1 = C1 - 0.4068f * sin(Mprr) + 0.0161f * sin(2.0f * Mprr);
  C1 = C1 - 0.0004f * sin(3.0f * Mprr);
  C1 = C1 + 0.0104f * sin(2.0f * Fr) - 0.0051f * sin(Mr + Mprr);
  C1 = C1 - 0.0074f * sin(Mr - Mprr) + 0.0004f * sin(2.0f * Fr + Mr);
  C1 = C1 - 0.0004f * sin(2.0f * Fr - Mr) - 0.0006f * sin(2.0f * Fr + Mprr);
  C1 = C1 + 0.0010f * sin(2.0f * Fr - Mprr) + 0.0005f * sin(2.0f * Mprr + Mr);

  float deltat = -0.000278f + 0.000265f * T + 0.000262f * T2;
  float totalFrac = jdFrac + C1 - deltat + 0.5f + ((float)timeZone / 24.0f);
  return jdInt + (long)floor(totalFrac);
}

int getSunLongitude(long jdn, int timeZone) {
  long dInt = jdn - 2451545L;
  float offset = -0.5f - ((float)timeZone / 24.0f);
  float df = (float)dInt + offset;
  float T  = df / 36525.0f;
  float T2 = T * T;
  const float dr = 0.0174532925f;

  float dMod = (float)(dInt % 360L);
  float M  = wrap360(357.52910f + dMod - 0.014399718f * df + offset - 0.0001559f * T2);
  float L0 = wrap360(280.46645f + dMod - 0.014352640f * df + offset + 0.0003032f * T2);

  float Mr = M * dr;
  float DL = (1.914600f - 0.004817f * T - 0.000014f * T2) * sin(Mr);
  DL += (0.019993f - 0.000101f * T) * sin(2.0f * Mr) + 0.000290f * sin(3.0f * Mr);

  float Ldeg = wrap360(L0 + DL);
  return (int)floor(Ldeg / 30.0f);
}

long getLunarMonth11(int yy, int timeZone) {
  long off = jdFromDate(31, 12, yy) - 2451550L;
  long k = 1237L + (long)floor((float)off / 29.530588853f);
  long nm = getNewMoonDay(k, timeZone);
  if (getSunLongitude(nm, timeZone) >= 9) {
    nm = getNewMoonDay(k - 1L, timeZone);
  }
  return nm;
}

int getLeapMonthOffset(long a11, int timeZone) {
  long k = 1237L + (long)floor(((float)(a11 - 2451550L) - 0.415410f) / 29.530588853f + 0.5f);
  int last = 0;
  int i = 1;
  int arc = getSunLongitude(getNewMoonDay(k + i, timeZone), timeZone);
  do {
    last = arc;
    i++;
    arc = getSunLongitude(getNewMoonDay(k + i, timeZone), timeZone);
  } while (arc != last && i < 14);
  return i - 1;
}

void convertSolar2Lunar(int dd, int mm, int yy, int timeZone,
                        int &lDay, int &lMonth, int &lYear, int &lLeap) {
  long dayNumber = jdFromDate(dd, mm, yy);
  long k = 1237L + (long)floor(((float)(dayNumber - 2451550L) - 0.415410f) / 29.530588853f);
  long monthStart = getNewMoonDay(k + 1L, timeZone);
  while (monthStart > dayNumber) {
    monthStart = getNewMoonDay(k, timeZone);
    k--;
  }
  long a11 = getLunarMonth11(yy, timeZone);
  long b11 = a11;
  if (a11 >= monthStart) {
    lYear = yy;
    a11 = getLunarMonth11(yy - 1, timeZone);
  } else {
    lYear = yy + 1;
    b11 = getLunarMonth11(yy + 1, timeZone);
  }
  lDay = (int)(dayNumber - monthStart + 1L);
  int diff = (int)((monthStart - a11) / 29L);
  lLeap = 0;
  lMonth = diff + 11;
  if (b11 - a11 > 365L) {
    int leapMonthDiff = getLeapMonthOffset(a11, timeZone);
    if (diff >= leapMonthDiff) {
      lMonth = diff + 10;
      if (diff == leapMonthDiff) {
        lLeap = 1;
      }
    }
  }
  if (lMonth > 12) lMonth -= 12;
  if (lMonth >= 11 && diff < 4) lYear -= 1;
}

// =====================================================================
// HIỂN THỊ LCD 1602, ĐỌC DHT11 VÀ XỬ LÝ BÁO THUỐC
// =====================================================================
void readDHT11() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    dhtValid = false;
    return;
  }
  dhtValid = true;
  currentTemp = (int)(t + 0.5f);
  currentHum  = (int)(h + 0.5f);
  if (currentTemp < 0)  currentTemp = 0;
  if (currentTemp > 99) currentTemp = 99;
  if (currentHum  < 0)  currentHum  = 0;
  if (currentHum > 100) currentHum  = 100;
}

// Hàng trên ở chế độ bình thường: "HH:MM:SS 28C 65%"
void drawLine1Normal(int hour, int minute, int second) {
  char line1[17];
  if (!dhtValid) {
    snprintf(line1, sizeof(line1), "%02d:%02d:%02d --C --%%", hour, minute, second);
  } else if (currentHum >= 100) {
    snprintf(line1, sizeof(line1), "%02d:%02d:%02d %2dC100%%", hour, minute, second, currentTemp);
  } else {
    snprintf(line1, sizeof(line1), "%02d:%02d:%02d %2dC %2d%%", hour, minute, second, currentTemp, currentHum);
  }
  lcd.setCursor(0, 0);
  lcd.print(line1);
}

// Hàng trên ở chế độ báo thuốc: nháy "UONG THUOC TG" mỗi 1 giây
void drawLine1Alarm() {
  lcd.setCursor(0, 0);
  if (alarmBlinkState) {
    lcd.print(" UONG THUOC TG  "); // Đúng 16 ký tự (căn giữa)
  } else {
    lcd.print("                "); // 16 khoảng trắng để tắt chữ
  }
}

// Hàng dưới cố định (không nhảy lịch): "<Thứ> <dd>/<mm> (<al_dd>/<al_mm>)"
void drawLine2Date(int day, int month) {
  char line2[17];
  snprintf(line2, sizeof(line2), "%s %02d/%02d (%02d/%02d)",
           DAY_NAMES[solarDow], day, month, lunarDay, lunarMonth);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void startAlarm() {
  alarmActive = true;
  alarmStep = 0;
  alarmBlinkState = true;
  lastAlarmStepMillis = millis();
  lastBlinkMillis = millis();

  tone(BUZZER_PIN, ALARM_FREQ);
  digitalWrite(LED_PIN, HIGH);
  drawLine1Alarm();

  Serial.println(F(">>> UONG THUOC TG (06:00)! Nhan nut de tat. <<<"));
}

void stopAlarm() {
  alarmActive = false;
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, LOW); // Ngắt hẳn điện áp DC khỏi passive buzzer
  digitalWrite(LED_PIN, LOW);    // Tắt đèn LED

  // Ép vẽ lại hàng trên (giờ + nhiệt độ + độ ẩm) ngay lập tức
  lastSecond = -1;

  Serial.println(F("Da tat bao thuoc. Tro ve che do binh thuong."));
}

// Điều khiển nhịp còi buzzer + LED và nháy chữ hàng trên mỗi 1 giây
void updateAlarmOutput() {
  if (!alarmActive) return;

  unsigned long nowMillis = millis();

  // Nhịp còi + LED
  if (nowMillis - lastAlarmStepMillis >= alarmStepDurations[alarmStep]) {
    lastAlarmStepMillis = nowMillis;
    alarmStep = (alarmStep + 1) % ALARM_STEPS;

    if (alarmStep % 2 == 0) {
      tone(BUZZER_PIN, ALARM_FREQ);
      digitalWrite(LED_PIN, HIGH);
    } else {
      noTone(BUZZER_PIN);
      digitalWrite(LED_PIN, LOW);
    }
  }

  // Nháy chữ "UONG THUOC TG" ở hàng trên mỗi 1 giây
  if (nowMillis - lastBlinkMillis >= ALARM_BLINK_MS) {
    lastBlinkMillis = nowMillis;
    alarmBlinkState = !alarmBlinkState;
    drawLine1Alarm();
  }
}

void checkStopButton() {
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonReading) {
    lastDebounceMillis = millis();
    lastButtonReading = reading;
  }
  if ((millis() - lastDebounceMillis) >= DEBOUNCE_MS) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW && alarmActive) {
        stopAlarm();
      }
    }
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW); // Tắt đèn L

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("DONG HO NHAC    ");
  lcd.setCursor(0, 1);
  lcd.print("THUOC KHOI DONG.");

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  dht.begin();

  Rtc.Begin();
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);

  if (!Rtc.IsDateTimeValid()) {
    Serial.println(F("RTC mat gio, dang cai dat theo may tinh..."));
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
    Serial.println(F("Dang cap nhat gio moi nhat tu may tinh..."));
    Rtc.SetDateTime(compiled);
  }

  delay(800);
  readDHT11();
  lastDhtMillis = millis();
  lcd.clear();
}

void loop() {
  checkStopButton();
  updateAlarmOutput();

  unsigned long nowMillis = millis();

  // 1. Đọc DHT11 mỗi 2.5 giây
  bool dhtUpdated = false;
  if (nowMillis - lastDhtMillis >= DHT_INTERVAL_MS) {
    lastDhtMillis = nowMillis;
    readDHT11();
    dhtUpdated = true;
  }

  // 2. Đọc RTC mỗi 250ms
  if (nowMillis - lastRtcPollMillis < RTC_POLL_MS && !dhtUpdated) {
    return;
  }
  lastRtcPollMillis = nowMillis;

  RtcDateTime now = Rtc.GetDateTime();
  if (!now.IsValid()) {
    if (!rtcWasInvalid) {
      lcd.setCursor(0, 0);
      lcd.print("--:--:--        ");
      lcd.setCursor(0, 1);
      lcd.print("Loi RTC DS1302! ");
      Serial.println(F("Loi doc RTC! Kiem tra day DS1302 va pin CR2032."));
      lastSecond = -1;
      rtcWasInvalid = true;
    }
    return;
  }
  rtcWasInvalid = false;

  int hour   = now.Hour();
  int minute = now.Minute();
  int second = now.Second();
  int day    = now.Day();
  int month  = now.Month();
  int year   = now.Year();

  // Tính lại thứ và lịch âm khi bước sang ngày dương mới
  if (day != lastSolarDay || month != lastSolarMonth || year != lastSolarYear) {
    lastSolarDay   = day;
    lastSolarMonth = month;
    lastSolarYear  = year;
    long jd = jdFromDate(day, month, year);
    solarDow = (int)((jd + 1L) % 7L); // 0=CN, 1=T2 .. 6=T7
    convertSolar2Lunar(day, month, year, TIMEZONE_VN,
                       lunarDay, lunarMonth, lunarYear, lunarLeap);
  }

  // 3. Kích hoạt chế độ báo thuốc lúc 06:00 sáng hàng ngày
  if (hour == ALARM_HOUR && minute == ALARM_MINUTE) {
    if (!alarmTriggeredForThisMinute && !alarmActive) {
      startAlarm();
      alarmTriggeredForThisMinute = true;
    }
  } else {
    alarmTriggeredForThisMinute = false;
  }

  // 4. Cập nhật LCD
  if (second != lastSecond || dhtUpdated) {
    bool secondTicked = (second != lastSecond);
    lastSecond = second;

    if (!alarmActive) {
      drawLine1Normal(hour, minute, second);
    }
    drawLine2Date(day, month);

    if (secondTicked) {
      char logBuf[64];
      snprintf(logBuf, sizeof(logBuf),
               "%02d:%02d:%02d | %s %02d/%02d (%02d/%02d) | %dC %d%%",
               hour, minute, second,
               DAY_NAMES[solarDow], day, month, lunarDay, lunarMonth,
               dhtValid ? currentTemp : -1,
               dhtValid ? currentHum : -1);
      Serial.println(logBuf);
    }
  }
}
