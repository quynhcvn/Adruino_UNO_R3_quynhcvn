[huong_dan_dong_ho_7_thanh.md](https://github.com/user-attachments/files/36753934/huong_dan_dong_ho_7_thanh.md)
# Hướng Dẫn Dự Án Đồng Hồ Báo Thức `dong_ho_7_thanh.ino`

Dự án đồng hồ thời gian thực hiển thị trên **LED 7 thanh 4 số 5641AS**, giữ giờ bằng module **RTC DS1302**, chạy trên **Arduino UNO R3** (biên dịch và nạp bằng **Arduino IDE 2.3.11**), tích hợp chức năng **báo thức lúc 15:05** bằng **passive buzzer** và chỉ dừng kêu khi nhấn **nút nhấn thường mở (NO)**.

> **Tóm tắt nhanh**
> | Hạng mục | Thông tin |
> |---|---|
> | Vi điều khiển | Arduino UNO R3 (ATmega328P, logic 5V) |
> | Phần mềm | Arduino IDE 2.3.11 |
> | Giữ giờ thực | Module RTC DS1302 + pin nút CR2032 (3V) |
> | Màn hình hiển thị | LED 7 thanh 4 số trần **5641AS** (12 chân, âm chung) |
> | Báo thức | Passive Buzzer tại `A4`, mặc định **15:05** (tần số 2500 Hz) |
> | Dừng báo thức | Nút nhấn thường mở (NO) tại `A5` (`INPUT_PULLUP`) |
> | Thư viện cần cài | **`Rtc by Makuna`** |
> | Chân Arduino sử dụng | `D2`–`D12`, `A0`–`A5` (chừa trống `D0`/`D1` cho Serial và `D13`) |

---

## Mục lục

1. [Linh kiện và dụng cụ cần chuẩn bị](#1-linh-kiện-và-dụng-cụ-cần-chuẩn-bị)
2. [Cấu trúc thư mục dự án](#2-cấu-trúc-thư-mục-dự-án)
3. [Sơ đồ chân và hướng dẫn đấu dây](#3-sơ-đồ-chân-và-hướng-dẫn-đấu-dây)
4. [Cài đặt thư viện trên Arduino IDE 2.3.11](#4-cài-đặt-thư-viện-trên-arduino-ide-2311)
5. [Mã nguồn hoàn chỉnh (`dong_ho_7_thanh.ino`)](#5-mã-nguồn-hoàn-chỉnh-dong_ho_7_thanhino)
6. [Nguyên lý hoạt động của chương trình](#6-nguyên-lý-hoạt-động-của-chương-trình)
7. [Nạp code và kiểm tra hoạt động](#7-nạp-code-và-kiểm-tra-hoạt-động)
8. [Xử lý sự cố thường gặp](#8-xử-lý-sự-cố-thường-gặp)
9. [Tùy chỉnh nhanh và hướng mở rộng](#9-tùy-chỉnh-nhanh-và-hướng-mở-rộng)

---

## 1. Linh kiện và dụng cụ cần chuẩn bị

| STT | Linh kiện / Dụng cụ | Số lượng | Ghi chú kỹ thuật |
|---:|---|---:|---|
| 1 | Arduino UNO R3 + cáp USB | 1 | Cáp có truyền dữ liệu (không phải cáp chỉ sạc) |
| 2 | Module RTC DS1302 | 1 | Loại 5 chân: `VCC`, `GND`, `CLK`, `DAT`, `RST` |
| 3 | Pin nút **CR2032 (3V)** | 1 | Bắt buộc lắp để giữ giờ khi rút nguồn (dấu `+` hướng ra ngoài) |
| 4 | LED 7 thanh 4 số **5641AS** | 1 | Loại âm chung (*Common Cathode*), 12 chân, không có IC tích hợp |
| 5 | Điện trở **330Ω** hoặc **470Ω** | 4 | Mắc vào 4 chân chọn số `DIG.1`–`DIG.4` để bảo vệ LED và chân UNO |
| 6 | Passive Buzzer | 1 | Loại rời 2 chân hoặc module 3 chân |
| 7 | Điện trở **100Ω–220Ω** *(khuyến nghị)* | 1 | Dùng hạn dòng nối tiếp cho passive buzzer rời 2 chân nếu là loại từ trường |
| 8 | Nút nhấn thường mở (**NO**) | 1 | Loại 2 chân hoặc 4 chân (không cần điện trở kéo ngoài) |
| 9 | Breadboard loại lớn (830 lỗ) | 1 | Đủ không gian cắm LED 12 chân, DS1302, buzzer, nút nhấn và trở |
| 10 | Dây cắm jumper | ~20–25 sợi | Kết hợp dây đực–đực và đực–cái |

> **Nếu không có sẵn điện trở 330Ω–470Ω:**
> Không nên dùng trực tiếp 1 con điện trở `220Ω` đơn lẻ cho mỗi chân `DIG.1`–`DIG.4` (khi cả 4 số cùng sáng chung một thanh, dòng đỉnh sẽ vượt mức khuyến nghị trên chân tín hiệu). Bạn có thể **mắc nối tiếp 2 con `220Ω` (= `440Ω`)** cho mỗi chân `DIG` (cần tổng cộng 8 con `220Ω`). Điện trở `1kΩ` vẫn chạy an toàn nhưng độ sáng sẽ dịu hơn khi nhìn ngoài trời sáng.

---

## 2. Cấu trúc thư mục dự án

Arduino IDE áp dụng quy tắc: **mọi file `.ino` nằm trong cùng một thư mục sẽ được gộp lại và biên dịch thành một chương trình duy nhất**. Vì vậy, `dong_ho_7_thanh.ino` **phải nằm trong một thư mục riêng trùng tên** và không được chứa file `.ino` nào khác có hàm `setup()` hoặc `loop()`.

```text
Documents/Arduino/dong_ho_LED/
└── dong_ho_7_thanh/
    └── dong_ho_7_thanh.ino
```

* Lưu ý trên macOS: đường dẫn đầy đủ theo cấu trúc hiện tại của dự án là `/Users/qnguyenvan/Documents/Arduino/dong_ho_LED/dong_ho_7_thanh/dong_ho_7_thanh.ino`.
* Luôn giữ duy nhất 1 file có `setup()`/`loop()` trong thư mục `dong_ho_7_thanh/`.

---

## 3. Sơ đồ chân và hướng dẫn đấu dây

> **CẢNH BÁO AN TOÀN:** Rút cáp USB khỏi Arduino UNO R3 trước khi cắm hoặc tháo dây. Kiểm tra kỹ chân `VCC` và `GND` trên module DS1302 và module buzzer trước khi cấp nguồn — cắm ngược cực có thể làm hỏng linh kiện.
>
> Không cấp nguồn `3.3V` cho DS1302 khi nối trực tiếp chân tín hiệu `DAT`, `CLK`, `RST` với mức logic `5V` của Arduino UNO R3. Cấp chung **`5V`** cho DS1302 (và module buzzer 3 chân nếu có) qua thanh nguồn dương (`+`) trên breadboard.

### 3.1. Nhận diện thứ tự 12 chân của LED 5641AS

Đặt màn hình **nhìn thẳng từ mặt trước, dấu chấm thập phân (`.`) nằm ở phía dưới**. Đếm chân ngược chiều kim đồng hồ từ góc dưới bên trái (`1` → `6`) rồi sang hàng trên từ phải qua trái (`7` → `12`):

```text
   12(DIG.1)  11(A)   10(F)   9(DIG.2)  8(DIG.3)  7(B)
      │        │       │       │         │        │
   ┌───────────────────────────────────────────────────┐
   │    ┌──A──┐     ┌─────┐     ┌─────┐     ┌─────┐    │
   │    F     B     │     │     │     │     │     │    │
   │    ├──G──┤     ├─────┤     ├─────┤     ├─────┤    │
   │    E     C     │     │     │     │     │     │    │
   │    └──D──┘ ●   └─────┘ ●   └─────┘ ●   └─────┘ ●  │
   │   (DIG.1)  DP (DIG.2)  DP (DIG.3)  DP (DIG.4)  DP │
   └───────────────────────────────────────────────────┘
      │        │       │       │         │        │
     1(E)     2(D)    3(DP)   4(C)      5(G)     6(DIG.4)
```

*(5641AS không có dấu hai chấm `:` ở giữa như TM1637. Chương trình dùng dấu chấm thập phân **`DP` của chữ số thứ 2 (`DIG.2`)** nhấp nháy theo giây để ngăn cách giờ và phút: `08.05` ↔ `0805`.)*

### 3.2. Đấu nối module RTC DS1302

| Chân trên DS1302 | Nối về Arduino UNO R3 | Ghi chú |
|---|---|---|
| `VCC` | `5V` | Lấy từ thanh nguồn dương (`+`) chung trên breadboard |
| `GND` | `GND` | Lấy từ thanh âm (`-`) chung |
| `CLK` *(hoặc `SCLK`)* | `D5` | Xung nhịp |
| `DAT` *(hoặc `IO`)* | `D4` | Đường dữ liệu |
| `RST` *(hoặc `CE`)* | `D2` | Chân chọn chip |

### 3.3. Đấu nối LED 7 thanh 5641AS (12 chân)

| Chân 5641AS | Ký hiệu / Chức năng | Nối về Arduino UNO R3 | Linh kiện đệm |
|---:|---|---|---|
| **11** | `A` (thanh trên cùng) | `D6` | Nối trực tiếp |
| **7** | `B` (thanh trên phải) | `D7` | Nối trực tiếp |
| **4** | `C` (thanh dưới phải) | `D8` | Nối trực tiếp |
| **2** | `D` (thanh dưới cùng) | `D9` | Nối trực tiếp |
| **1** | `E` (thanh dưới trái) | `D10` | Nối trực tiếp |
| **10** | `F` (thanh trên trái) | `D11` | Nối trực tiếp |
| **5** | `G` (thanh giữa) | `D12` | Nối trực tiếp |
| **3** | `DP` (dấu chấm `.`) | `D3` | Nối trực tiếp |
| **12** | `DIG.1` (chục giờ) | `A0` | Qua trở **330Ω–470Ω** |
| **9** | `DIG.2` (đơn vị giờ) | `A1` | Qua trở **330Ω–470Ω** |
| **8** | `DIG.3` (chục phút) | `A2` | Qua trở **330Ω–470Ω** |
| **6** | `DIG.4` (đơn vị phút) | `A3` | Qua trở **330Ω–470Ω** |

### 3.4. Đấu nối Passive Buzzer và nút nhấn tắt báo thức

| Linh kiện | Cách nối dây vào Arduino UNO R3 |
|---|---|
| **Passive Buzzer (loại rời 2 chân)** | Chân **`+`** (chân dài) → **`A4`** *(nên nối tiếp qua trở 100Ω–220Ω nếu là loại từ trường)*<br>Chân **`-`** (chân ngắn) → **`GND`** |
| **Passive Buzzer (module 3 chân)** | `VCC` → **`5V`**, `GND` → **`GND`**, `I/O` *(hoặc `S`)* → **`A4`** |
| **Nút nhấn thường mở (NO)** | Một chân → **`A5`** *(dùng điện trở kéo lên nội bộ `INPUT_PULLUP`)*<br>Chân còn lại → **`GND`** *(nếu dùng nút 4 chân, chọn 2 chân chéo nhau để tránh nối vào cùng 1 cặp thông sẵn)* |

> Lý do chọn **`A4`** cho còi thay vì `D13`: tránh tiếng kêu lách tách khi Arduino UNO R3 khởi động lại hoặc đang nạp code.

### 3.5. Bảng tổng hợp phân bổ chân Arduino UNO R3

| Chân UNO | Chức năng | Chân UNO | Chức năng |
|---|---|---|---|
| `D0` (RX) | Trống *(dành cho Serial Monitor)* | `A0` | LED `DIG.1` (qua trở 330Ω–470Ω) |
| `D1` (TX) | Trống *(dành cho Serial Monitor)* | `A1` | LED `DIG.2` (qua trở 330Ω–470Ω) |
| `D2` | DS1302 `RST` / `CE` | `A2` | LED `DIG.3` (qua trở 330Ω–470Ω) |
| `D3` | LED `DP` | `A3` | LED `DIG.4` (qua trở 330Ω–470Ω) |
| `D4` | DS1302 `DAT` / `IO` | `A4` | Passive Buzzer (tín hiệu) |
| `D5` | DS1302 `CLK` / `SCLK` | `A5` | Nút nhấn thường mở (`INPUT_PULLUP`) |
| `D6`–`D12` | LED thanh `A`, `B`, `C`, `D`, `E`, `F`, `G` | `5V` / `GND` | Nguồn chung DS1302, buzzer, nút nhấn |
| `D13` | Trống *(LED `L` tích hợp)* | | |

---

## 4. Cài đặt thư viện trên Arduino IDE 2.3.11

Dự án **không cần** thư viện cho LED 5641AS (quét trực tiếp trong code). Bạn chỉ cần cài đúng 1 thư viện cho DS1302:

1. Mở **Arduino IDE 2.3.11**.
2. Mở **Library Manager** bằng biểu tượng chồng sách bên trái (hoặc menu **Sketch → Include Library → Manage Libraries...**).
3. Tìm kiếm từ khóa **`Rtc by Makuna`**.
4. Nhấn **Install** (nếu hiện hộp thoại hỏi cài thêm phụ thuộc thì chọn cài kèm).

---

## 5. Mã nguồn hoàn chỉnh (`dong_ho_7_thanh.ino`)

Mở file `dong_ho_7_thanh.ino`, nhấn `Cmd + A` (macOS) hoặc `Ctrl + A` (Windows), xóa toàn bộ nội dung cũ và dán đoạn code dưới đây vào. Phiên bản này đã sửa lỗi tên hàm `Rtc.SetIsWriteProtected(false);` của thư viện `Rtc by Makuna`.

```cpp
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
const int ALARM_HOUR   = 15;
const int ALARM_MINUTE = 5;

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
```

---

## 6. Nguyên lý hoạt động của chương trình

* **Quét từng thanh (*Segment-by-segment multiplexing*) thay vì quét từng số:** Mỗi `1 ms` chương trình chỉ cấp nguồn cho 1 thanh (`A`–`DP`) trên tối đa 4 chữ số có cùng thanh đó, nên 1 khung hình đầy đủ (8 thanh) mất `8 ms` (~`125 Hz`). Ưu điểm là **độ sáng giữa các số luôn đồng đều** (số `8` sáng ngang số `1`) và chỉ cần **4 điện trở** đặt ở `DIG.1`–`DIG.4`.
* **Chống bóng mờ (*anti-ghosting*):** Trước khi chuyển sang thanh kế tiếp, code tắt toàn bộ `digitPins` và thanh cũ rồi mới bật các chân mới.
* **Kiến trúc không chặn (*non-blocking*):** Toàn bộ quá trình quét LED (`micros()`), đọc DS1302 (`250 ms`), nhịp chuông buzzer (`150/100/500 ms`) và đọc nút nhấn (`debounce 30 ms`) đều **không dùng `delay()`**. Màn hình LED không bị tối hoặc nhấp nháy ngay cả khi còi đang kêu.
* **Tương thích `Timer` trên UNO R3:** Hàm `tone()` sử dụng `Timer2`, còn `millis()`/`micros()` dùng `Timer0` nên hoàn toàn không xung đột. `tone()` chỉ vô hiệu hóa PWM (`analogWrite`) trên chân `D3` và `D11`, nhưng hai chân này trong mạch chỉ dùng `digitalWrite()` nên hoạt động bình thường.
* **Quản lý giờ DS1302:** Hàm `RtcDateTime(__DATE__, __TIME__)` lấy ngày giờ của máy tính tại thời điểm biên dịch. Ở lần khởi động đầu tiên, nếu DS1302 chưa có giờ hợp lệ hoặc giờ lưu đang cũ hơn thời điểm biên dịch, chương trình tự đồng bộ; sau đó nhờ pin CR2032, đồng hồ vẫn chạy chính xác kể cả khi rút nguồn USB.
* **Logic báo thức một chiều (chỉ tắt bằng nút nhấn):**
  1. Đúng **15:05**, `startAlarm()` bật `alarmActive = true` và đặt `alarmTriggeredForThisMinute = true`.
  2. Còi kêu theo chu kỳ `bíp 150ms – nghỉ 100ms` (4 tiếng bíp) rồi `nghỉ 500ms` và lặp lại liên tục.
  3. Kể cả khi đồng hồ bước sang `15:06` trở đi, `alarmActive` **không tự reset** — còi chỉ dừng khi bạn nhấn nút `A5`.
  4. Nếu bạn nhấn tắt trong phút `15:05`, cờ `alarmTriggeredForThisMinute` ngăn báo thức kêu lại trong phần còn lại của phút đó và tự mở khóa lại khi sang `15:06` để sẵn sàng cho ngày hôm sau.

---

## 7. Nạp code và kiểm tra hoạt động

### 7.1. Quy trình biên dịch và nạp
1. Nhấn **`Cmd + S`** (macOS) hoặc **`Ctrl + S`** (Windows) để lưu file — kiểm tra **chấm tròn nhỏ** cạnh tên tab `dong_ho_7_thanh.ino` đã biến mất.
2. Nhấn **Verify** (`✓`) ở góc trên bên trái; chờ khung Output báo `Done compiling.`.
3. Cắm cáp USB kết nối Arduino UNO R3 với máy tính.
4. Trên thanh chọn bo mạch (góc trên bên trái), chọn **Arduino Uno** và đúng cổng **COM** (Windows) hoặc **`/dev/cu.usbmodem...`** (macOS).
5. Nhấn **Upload** (`→`); chờ thông báo `Done uploading.`.

### 7.2. Dấu hiệu hoạt động đúng
* Màn hình **5641AS** hiển thị giờ:phút hiện tại với dấu chấm `.` sau chữ số thứ 2 nhấp nháy mỗi giây (ví dụ `14.58` ↔ `1458`). Đồng hồ có thể chậm hơn máy tính khoảng 5–10 giây do thời gian biên dịch.
* Mở **Serial Monitor** ở tốc độ **`9600 baud`**, thấy dòng thời gian cập nhật đều mỗi giây dạng:
  ```text
  14:58:01  23/12/2026
  14:58:02  23/12/2026
  ```
* Khi đến **15:05**, Serial Monitor in:
  ```text
  >>> BAO THUC 15:05! Nhan nut de tat. <<<
  ```
  và còi kêu nhịp 4 tiếng bíp liên tục cho đến khi nhấn nút `A5` → Serial Monitor in `Da tat bao thuc.`.

### 7.3. Cách kiểm tra nhanh báo thức (không cần đợi tới 15:05)
1. Tạm sửa `ALARM_HOUR` và `ALARM_MINUTE` thành giờ hiện tại **+ 1 phút**.
2. Nhấn **Upload** và quan sát: đúng phút hẹn, còi kêu; chờ sang phút kế tiếp để xác nhận còi vẫn kêu không tự tắt; nhấn nút ở `A5` để xác nhận còi tắt hẳn.
3. Đổi lại `const int ALARM_HOUR = 15;` và `const int ALARM_MINUTE = 5;`, lưu và **Upload** lại bản chính thức.

---

## 8. Xử lý sự cố thường gặp

| Triệu chứng / Thông báo lỗi | Nguyên nhân | Cách khắc phục |
|---|---|---|
| `error: redefinition of 'void setup()'` hoặc `'void loop()'` | Có từ 2 file `.ino` trở lên cùng nằm trong một thư mục dự án | Tách mỗi sketch sang một thư mục riêng trùng tên file (ví dụ `dong_ho_7_thanh/dong_ho_7_thanh.ino`). |
| `'class RtcDS1302<ThreeWire>' has no member named 'SetWriteProtected'` | Gõ thiếu chữ `Is` trong tên hàm của `Rtc by Makuna` | Sửa `Rtc.SetWriteProtected(false);` thành **`Rtc.SetIsWriteProtected(false);`**. |
| Vẫn báo lỗi ở dòng 113 dù đã nhận bản code mới | Arduino IDE đang biên dịch phiên bản cũ chưa được lưu hoặc mở nhầm file trùng tên | Mở trực tiếp file báo lỗi qua Finder, nhấn `Cmd + A` → dán lại code mới → nhấn **`Cmd + S`** (hết dấu chấm trên tab) trước khi bấm Verify. |
| Màn hình hiện `----` và Serial báo `Loi doc RTC!` | Sai thứ tự dây DS1302 hoặc pin/module lỏng | Soát lại `RST → D2`, `DAT → D4`, `CLK → D5` (lỗi cắm nhầm `DAT`/`CLK` là phổ biến nhất), kiểm tra nguồn `5V`/`GND` và pin CR2032. |
| Rút cáp USB cắm lại bị mất giờ | Chưa lắp pin CR2032, lắp ngược cực hoặc pin yếu | Lắp pin CR2032 mới, mặt có dấu **`+` hướng ra ngoài**. |
| Màn hình tối om nhưng Serial Monitor vẫn nhảy giờ đúng | Lệch loại LED (mua nhầm **5641BS** dương chung) hoặc hở dây | Kiểm tra mã in cạnh hông LED. Nếu là **5641BS**, xem [Mục 9.4](#94-chuyển-đổi-nếu-led-là-5641bs-dương-chung). |
| Số hiển thị sai nét / thiếu nét | Đấu nhầm chân `A`–`G`, `DP` hoặc đếm ngược chiều 12 chân | Kiểm tra lại mặt trước (dấu `.` ở dưới), chân `1` nằm góc dưới bên trái. |
| Đèn LED hiển thị hơi mờ | Dùng điện trở giá trị cao (ví dụ `1kΩ`) | Thay bằng điện trở `330Ω` hoặc `470Ω` cho 4 chân `DIG.1`–`DIG.4`. |
| Còi kêu rất nhỏ hoặc chỉ nghe tiếng "tạch" | Gắn nhầm **active buzzer** thay vì *passive buzzer*, hoặc cắm ngược cực | Đáy *passive buzzer* thường lộ bo mạch xanh; đáy *active buzzer* phủ keo đen kín có nhãn `+`. Nếu là active buzzer, xem [Mục 9.3](#93-nếu-còi-thực-tế-là-active-buzzer). |
| Nhấn nút không tắt được báo thức | Đấu nhầm 2 chân nối thông sẵn trên nút 4 chân hoặc hở dây `GND` | Chuyển 2 dây sang 2 chân chéo nhau của nút nhấn và chắc chắn một đầu về `GND`, đầu kia về `A5`. |

---

## 9. Tùy chỉnh nhanh và hướng mở rộng

### 9.1. Đổi giờ báo thức
Tìm và chỉnh 2 hằng số ở đầu file:
```cpp
const int ALARM_HOUR   = 15; // Giờ (0–23)
const int ALARM_MINUTE = 5;  // Phút (0–59)
```

### 9.2. Chỉnh tần số và nhịp còi
* **Độ cao âm thanh:** chỉnh `ALARM_FREQ` (thường trong khoảng `1500`–`4000` Hz; `2500` Hz là ngưỡng cộng hưởng rõ trên đa số passive buzzer 5V).
* **Nhịp kêu:** chỉnh mảng `alarmStepDurations[8]` (đơn vị `ms`; phần tử chẵn là thời gian phát, phần tử lẻ là thời gian nghỉ).

### 9.3. Nếu còi thực tế là Active Buzzer
Nếu bạn sử dụng active buzzer (mặt đáy đen kín, tự kêu khi cấp 5V DC), hãy thay thế 2 lệnh trong `startAlarm()`, `stopAlarm()`, `updateAlarmSound()`:
* `tone(BUZZER_PIN, ALARM_FREQ);` → `digitalWrite(BUZZER_PIN, HIGH);`
* `noTone(BUZZER_PIN);` → `digitalWrite(BUZZER_PIN, LOW);`

### 9.4. Chuyển đổi nếu LED là 5641BS (dương chung)
Trong hàm `setup()` và `refreshDisplay()`, đảo ngược toàn bộ logic `HIGH` ↔ `LOW`:
* Khi tắt chân `digitPins[d]`: đổi `HIGH` → `LOW`; khi bật: đổi `LOW` → `HIGH`.
* Khi tắt chân `segPins[i]`: đổi `LOW` → `HIGH`; khi bật: đổi `HIGH` → `LOW`.

### 9.5. Ý tưởng nâng cấp tiếp theo
* **Báo lại (Snooze) 5 phút** hoặc phân biệt nhấn ngắn (Snooze) / nhấn giữ 2 giây (Tắt hẳn).
* **Hiển thị chữ `ALRM` hoặc nhấp nháy màn hình** khi đến giờ báo thức.
* **Hiển thị xen kẽ** giờ:phút (`HH.MM`) và ngày.tháng (`DD.MM`) mỗi vài giây.
* **Thay nhịp bíp bằng giai điệu nhạc ngắn** dùng mảng tần số nốt nhạc và thời lượng phát.
* **Giải phóng chân Arduino** bằng IC dịch thanh ghi `74HC595` nếu muốn gắn thêm nút chỉnh giờ trực tiếp.
