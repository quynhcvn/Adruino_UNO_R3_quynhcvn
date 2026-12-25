# Đồng Hồ Nhắc Uống Thuốc (`nhac_uong_thuoc.ino`)

Dự án đồng hồ thời gian thực kiêm nhắc lịch uống thuốc chạy trên **Arduino UNO R3** (biên dịch và nạp bằng **Arduino IDE 2.3.11**), sử dụng màn hình **LCD 1602 đấu nối trực tiếp (chế độ 4-bit, không qua I2C)**, cảm biến nhiệt độ – độ ẩm **DHT11**, module thời gian thực **RTC DS1302**, **passive buzzer 2 chân**, **đèn LED báo hiệu** và **nút bấm thường mở (NO)**.

> **Thông số nhanh**
> | Hạng mục | Chi tiết |
> |---|---|
> | Vi điều khiển | Arduino UNO R3 (ATmega328P, logic 5V) |
> | Phần mềm | Arduino IDE 2.3.11 |
> | Màn hình | LCD 1602 (16×2), đấu trực tiếp 4-bit (không I2C), đèn nền luôn sáng |
> | Thời gian thực | Module RTC DS1302 + pin nút CR2032 (3V) |
> | Cảm biến môi trường | Module DHT11 (nhiệt độ °C, độ ẩm %) |
> | Lịch âm Việt Nam | Tính trực tiếp trên UNO (thuật toán Hồ Ngọc Đức, UTC+7, 2000–2099) |
> | Chế độ báo uống thuốc | **06:00 sáng hàng ngày** — hàng trên nháy `UONG THUOC TG` mỗi 1 giây, còi kêu + LED sáng theo nhịp |
> | Dừng báo thuốc | Nút bấm thường mở (NO) tại `A5` (`INPUT_PULLUP`) |
> | Thư viện cần cài | **`Rtc by Makuna`**, **`DHT sensor library` (by Adafruit)** *(LiquidCrystal có sẵn)* |
> | Chân Arduino sử dụng | `D2`–`D12`, `A4`, `A5` *(chừa trống `D0`/`D1` cho Serial, `A0`–`A3`, và tắt đèn `L` ở `D13`)* |

Video demo: https://www.youtube.com/watch?v=RD0YS3TM70I
---

## Mục lục

1. [Linh kiện và dụng cụ cần chuẩn bị](#1-linh-kiện-và-dụng-cụ-cần-chuẩn-bị)
2. [Cấu trúc thư mục dự án](#2-cấu-trúc-thư-mục-dự-án)
3. [Sơ đồ đấu dây chi tiết](#3-sơ-đồ-đấu-dây-chi-tiết)
4. [Bố cục hiển thị trên LCD 1602](#4-bố-cục-hiển-thị-trên-lcd-1602)
5. [Cài đặt thư viện trên Arduino IDE 2.3.11](#5-cài-đặt-thư-viện-trên-arduino-ide-2311)
6. [Mã nguồn hoàn chỉnh (`nhac_uong_thuoc.ino`)](#6-mã-nguồn-hoàn-chỉnh-nhac_uong_thuocino)
7. [Nguyên lý hoạt động của chương trình](#7-nguyên-lý-hoạt-động-của-chương-trình)
8. [Nạp code và kiểm tra hoạt động](#8-nạp-code-và-kiểm-tra-hoạt-động)
9. [Tắt đèn ON & L trên bo Arduino UNO R3](#9-tắt-đèn-on--l-trên-bo-arduino-uno-r3)
10. [Xử lý sự cố thường gặp](#10-xử-lý-sự-cố-thường-gặp)
11. [Tùy chỉnh nhanh](#11-tùy-chỉnh-nhanh)

---

## 1. Linh kiện và dụng cụ cần chuẩn bị

| STT | Linh kiện / Dụng cụ | Số lượng | Ghi chú kỹ thuật |
|---:|---|---:|---|
| 1 | Arduino UNO R3 + cáp USB | 1 | Cáp có truyền dữ liệu (không dùng cáp chỉ sạc) |
| 2 | Màn hình **LCD 1602** (16 chân) | 1 | Loại không gắn module I2C (nền xanh dương hoặc vàng xanh) |
| 3 | Biến trở (triết áp) **10kΩ** | 1 | Bắt buộc để chỉnh độ tương phản chữ tại chân `V0` của LCD |
| 4 | Module cảm biến **DHT11** | 1 | Loại 3 chân trên PCB đã có sẵn trở kéo; nếu dùng cảm biến trần 4 chân cần thêm trở `4.7kΩ–10kΩ` giữa `VCC` và `DATA` |
| 5 | Module **RTC DS1302** | 1 | Loại 5 chân: `VCC`, `GND`, `CLK`, `DAT`, `RST` |
| 6 | Pin nút **CR2032 (3V)** | 1 | Bắt buộc lắp để giữ giờ khi mất điện (mặt dấu `+` hướng ra ngoài) |
| 7 | **Passive Buzzer 2 chân** | 1 | Loại thụ động (đáy thường lộ mạch xanh); nên mắc nối tiếp trở `100Ω–220Ω` nếu là loại từ trường |
| 8 | Nút bấm thường mở (**NO**) | 1 | Loại 2 chân hoặc 4 chân (dùng `INPUT_PULLUP`, không cần trở ngoài) |
| 9 | Đèn **LED 5mm** | 1 | Đèn báo hiệu uống thuốc (màu đỏ/vàng dễ chú ý) |
| 10 | Điện trở **220Ω** | 2 | 1 con hạn dòng cho LED báo thuốc (`D6`), 1 con hạn dòng cho đèn nền LCD (chân 15 `A`/`LED+`) |
| 11 | Breadboard loại lớn (830 lỗ) | 1 | Đủ không gian cắm LCD 1602, biến trở, DS1302, DHT11, buzzer, LED và nút bấm |
| 12 | Dây cắm jumper | ~25 sợi | Kết hợp dây đực–đực và đực–cái |

---

## 2. Cấu trúc thư mục dự án

Arduino IDE gộp và biên dịch **tất cả file `.ino` nằm trong cùng một thư mục** như một chương trình duy nhất. Để tránh lỗi `redefinition of 'void setup()'`, đặt `nhac_uong_thuoc.ino` trong một thư mục riêng trùng tên:

```text
nhac_uong_thuoc/
├── README.md
└── nhac_uong_thuoc.ino
```

---

## 3. Sơ đồ đấu dây chi tiết

> **CẢNH BÁO AN TOÀN:** Rút cáp USB khỏi Arduino UNO R3 trước khi cắm hoặc tháo dây. Kiểm tra kỹ chân `VCC` và `GND` trên LCD 1602, DS1302 và DHT11 trước khi cấp nguồn — cắm ngược cực có thể làm hỏng linh kiện.
>
> Không cấp nguồn `3.3V` cho DS1302 khi nối trực tiếp chân tín hiệu với mức logic `5V` của UNO R3. Cấp chung **`5V`** từ chân `5V` của Arduino ra thanh dương (`+`) trên breadboard cho LCD 1602, DS1302 và DHT11.

### 3.1. Kết nối LCD 1602 trực tiếp (chế độ 4-bit, không I2C)

| Chân LCD | Ký hiệu | Nối về | Ghi chú |
|---:|---|---|---|
| **1** | `VSS` | **`GND`** | Thanh âm (`-`) chung |
| **2** | `VDD` | **`5V`** | Thanh dương (`+`) chung |
| **3** | `V0` | **Chân giữa biến trở 10kΩ** | Hai chân bìa biến trở nối `5V` và `GND` để vặn chỉnh độ nét chữ |
| **4** | `RS` | Arduino **`D7`** | Chọn thanh ghi lệnh/dữ liệu |
| **5** | `RW` | **`GND`** | Cố định chế độ ghi để tiết kiệm chân Arduino |
| **6** | `E` | Arduino **`D8`** | Xung cho phép (Enable) |
| **7–10** | `D0`–`D3` | *Để trống* | Không sử dụng ở chế độ 4-bit |
| **11** | `D4` | Arduino **`D9`** | Bus dữ liệu 4-bit |
| **12** | `D5` | Arduino **`D10`** | Bus dữ liệu 4-bit |
| **13** | `D6` | Arduino **`D11`** | Bus dữ liệu 4-bit |
| **14** | `D7` | Arduino **`D12`** | Bus dữ liệu 4-bit |
| **15** | `A` (`LED+`) | Qua trở **220Ω** → **`5V`** | Đèn nền luôn sáng (đảm bảo đọc rõ trên LCD nền xanh dương) |
| **16** | `K` (`LED-`) | **`GND`** | Mass đèn nền LCD |

*(Nếu tạm thời chưa có biến trở `10kΩ`, có thể nối chân `V0` về `GND` qua một điện trở `1kΩ–2.2kΩ` để vẫn nhìn được chữ.)*

### 3.2. Kết nối RTC DS1302, DHT11, LED, Passive Buzzer và Nút bấm

| Linh kiện | Chân linh kiện | Nối về Arduino UNO R3 | Ghi chú |
|---|---|---|---|
| **RTC DS1302** | `VCC` / `GND` | **`5V`** / **`GND`** | Nguồn chung từ breadboard |
| **RTC DS1302** | `RST` *(hoặc `CE`)* | **`D2`** | Chân chọn chip |
| **RTC DS1302** | `DAT` *(hoặc `IO`)* | **`D4`** | Đường dữ liệu |
| **RTC DS1302** | `CLK` *(hoặc `SCLK`)* | **`D5`** | Xung nhịp |
| **Module DHT11** | `VCC` / `GND` | **`5V`** / **`GND`** | Nguồn cảm biến |
| **Module DHT11** | `DATA` *(hoặc `OUT`/`S`)* | **`D3`** | Tín hiệu số 1 dây |
| **Đèn LED báo thuốc** | Chân dài (`+`) / Chân ngắn (`-`) | Qua trở **220Ω** → **`D6`** / **`GND`** | Sáng nhấp nháy đồng bộ theo nhịp chuông |
| **Passive Buzzer** | Chân dài (`+`) / Chân ngắn (`-`) | **`A4`** *(nên qua trở 100Ω–220Ω)* / **`GND`** | Chọn `A4` để tránh tiếng kêu lách tách khi khởi động |
| **Nút bấm NO** | 2 chân *(nút 4 chân chọn 2 chân chéo)* | **`A5`** và **`GND`** | Dùng trở kéo lên nội bộ `INPUT_PULLUP` |

### 3.3. Bảng tổng hợp phân bổ chân Arduino UNO R3

| Chân UNO | Chức năng | Chân UNO | Chức năng |
|---|---|---|---|
| `D0` (RX) | Trống *(Serial Monitor)* | `D9`–`D12` | LCD `D4`, `D5`, `D6`, `D7` |
| `D1` (TX) | Trống *(Serial Monitor)* | `D13` | Đèn LED `L` tích hợp *(tắt chủ động trong `setup()`)* |
| `D2` | DS1302 `RST` / `CE` | `A0`–`A3` | Trống *(dự phòng mở rộng)* |
| `D3` | DHT11 `DATA` | `A4` | Passive Buzzer 2 chân |
| `D4` | DS1302 `DAT` / `IO` | `A5` | Nút bấm thường mở (`INPUT_PULLUP`) |
| `D5` | DS1302 `CLK` / `SCLK` | `5V` | Nguồn chung LCD (`VDD`, `LED+` qua 220Ω), DS1302, DHT11 |
| `D6` | LED báo thuốc (qua trở 220Ω) | `GND` | Mass chung toàn mạch |
| `D7`, `D8` | LCD `RS`, `E` | | |

---

## 4. Bố cục hiển thị trên LCD 1602

Màn hình LCD 1602 có 2 dòng × 16 ký tự. Chương trình hiển thị tiếng Việt không dấu gọn gàng, **không nhảy lịch** và **không chạy chữ**:

### 4.1. Chế độ bình thường
* **Hàng trên (Dòng 1):** Giờ:Phút:Giây + Nhiệt độ + Độ ẩm (đúng 16 ký tự).
* **Hàng dưới (Dòng 2):** Cố định dạng `<Thứ> <Ngày dương>/<Tháng dương> (<Ngày âm>/<Tháng âm>)` (đúng 16 ký tự).

```text
┌────────────────┐
│08:30:45 28C 65%│  <- Hàng trên: Giờ:Phút:Giây + Nhiệt độ + Độ ẩm
│T6 25/12 (17/11)│  <- Hàng dưới: Thứ + Dương lịch + (Âm lịch), cố định
└────────────────┘
```

*(Nếu DHT11 chưa đọc được dữ liệu, góc phải hàng trên hiện `--C --%`. Nếu độ ẩm đạt `100%`, hiển thị tự bỏ dấu cách thành `28C100%` để không bị tràn dòng.)*

### 4.2. Chế độ báo uống thuốc (đúng `06:00` sáng hàng ngày)
* **Hàng trên (Dòng 1):** Thay bằng dòng chữ căn giữa **`UONG THUOC TG`**, **nhấp nháy mỗi 1 giây** (`1 giây hiện / 1 giây tắt`).
* **Hàng dưới (Dòng 2):** Giữ nguyên cố định lịch `<Thứ> <dd>/<mm> (<al_dd>/<al_mm>)`.
* **Âm thanh & đèn:** Passive buzzer kêu theo nhịp 4 tiếng bíp lặp lại, đèn LED ở chân `D6` bật sáng đồng bộ đúng theo nhịp còi.
* **Tắt báo thuốc:** Còi, LED và chữ nháy **tiếp tục duy trì** kể cả khi qua `06:01` cho đến khi người dùng nhấn nút thường mở ở chân `A5`; ngay khi nhấn nút, còi và LED tắt hẳn và hàng trên lập tức quay về hiển thị giờ + nhiệt độ + độ ẩm.

```text
┌────────────────┐       ┌────────────────┐
│ UONG THUOC TG  │  <->  │                │  (nháy mỗi 1 giây)
│T6 25/12 (17/11)│       │T6 25/12 (17/11)│  (giữ cố định)
└────────────────┘       └────────────────┘
```

---

## 5. Cài đặt thư viện trên Arduino IDE 2.3.11

1. **`LiquidCrystal`:** Có sẵn trong Arduino IDE, không cần cài thêm.
2. **`Rtc by Makuna`:** Mở **Library Manager** (biểu tượng chồng sách bên trái hoặc **Sketch → Include Library → Manage Libraries...**) → tìm **`Rtc by Makuna`** → nhấn **Install**.
3. **`DHT sensor library` by Adafruit:** Trong **Library Manager**, tìm **`DHT sensor library`** (của tác giả **Adafruit**) → nhấn **Install** → chọn **Install all** để cài kèm `Adafruit Unified Sensor`.

---

## 6. Mã nguồn hoàn chỉnh (`nhac_uong_thuoc.ino`)

Mở file `nhac_uong_thuoc.ino` trong Arduino IDE 2.3.11, xóa nội dung mặc định và dán toàn bộ đoạn mã sau vào:

```cpp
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

// --- 4. Khai báo đèn LED báo thuốc, còi và nút bấm tắt ---
const int LED_PIN    = 6;  // Nối qua điện trở 220 Ohm về GND
const int BUZZER_PIN = A4; // Passive buzzer 2 chân
const int BUTTON_PIN = A5; // Nút bấm thường mở nối về GND (INPUT_PULLUP)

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
const unsigned long DHT_INTERVAL_MS = 2500; // DHT11 cần nghỉ tối thiểu ~2s/lần đọc

// --- Biến đọc RTC định kỳ ---
unsigned long lastRtcPollMillis = 0;
const unsigned long RTC_POLL_MS = 250;
int lastSecond = -1;
bool rtcWasInvalid = false;

// --- Biến trạng thái báo thuốc, nhịp chuông + LED ---
bool alarmActive = false;
bool alarmTriggeredForThisMinute = false;
// Chu kỳ: (kêu+sáng 200ms - nghỉ+tắt 150ms) x 3, kêu+sáng 200ms - nghỉ+tắt 500ms
const unsigned long alarmStepDurations[8] = {200, 150, 200, 150, 200, 150, 200, 500};
const int ALARM_STEPS = 8;
const unsigned int ALARM_FREQ = 2500; // Tần số cộng hưởng rõ của passive buzzer
int alarmStep = 0;
unsigned long lastAlarmStepMillis = 0;

// Biến nhấp nháy chữ "UONG THUOC TG" ở hàng trên mỗi 1 giây
bool alarmBlinkState = true;
unsigned long lastBlinkMillis = 0;
const unsigned long ALARM_BLINK_MS = 1000;

// Biến chống dội phím (debounce) cho nút bấm thường mở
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
// Tách phần nguyên (long) và phần lẻ (float) cho độ chính xác cao trên
// Arduino UNO R3 (nơi float/double chỉ có 32-bit), giai đoạn 2000-2099.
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

  // Mốc Jd tại k=1237 (năm 2000): 2451550 + 0.09752716
  long jdInt = 2451550L + 29L * dk;
  float jdFrac = 0.09752716f + 0.53058868f * dkf + 0.0001178f * T2 - 0.000000155f * T3;
  float arg1 = wrap360(166.56f + 132.87f * T - 0.009173f * T2);
  jdFrac += 0.00033f * sin(arg1 * dr);

  // Luôn dùng kiểu long khi nhân dk để tránh tràn int 16-bit trên AVR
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

// Hàng trên chế độ bình thường: "HH:MM:SS 28C 65%"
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

// Hàng trên chế độ báo thuốc: nháy "UONG THUOC TG" mỗi 1 giây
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
  digitalWrite(LED_PIN, LOW);    // Tắt đèn LED báo thuốc

  // Ép vẽ lại hàng trên (giờ + nhiệt độ + độ ẩm) ngay lập tức
  lastSecond = -1;

  Serial.println(F("Da tat bao thuoc. Tro ve che do binh thuong."));
}

// Điều khiển nhịp còi buzzer + LED và nháy chữ hàng trên mỗi 1 giây
void updateAlarmOutput() {
  if (!alarmActive) return;

  unsigned long nowMillis = millis();

  // Nhịp còi + LED đồng bộ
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

  // Tắt đèn LED L tích hợp trên bo Arduino UNO R3 (chân D13)
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  // Khởi tạo LCD 1602 (16 cột, 2 dòng)
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("DONG HO NHAC    ");
  lcd.setCursor(0, 1);
  lcd.print("THUOC KHOI DONG.");

  // Khởi tạo LED báo thuốc, còi và nút bấm
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Khởi tạo DHT11
  dht.begin();

  // Khởi tạo DS1302 và đồng bộ giờ máy tính nếu cần
  Rtc.Begin();
  RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);

  if (!Rtc.IsDateTimeValid()) {
    Serial.println(F("RTC mat gio, dang cai dat theo may tinh..."));
    Rtc.SetDateTime(compiled);
  }
  if (Rtc.GetIsWriteProtected()) {
    Rtc.SetIsWriteProtected(false); // Đúng tên hàm của thư viện Rtc by Makuna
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
  // Kiểm tra nút bấm và xử lý nhịp còi + LED + nháy LCD liên tục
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

  // Chỉ tính lại thứ và lịch âm khi sang ngày dương mới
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
    // Rời khỏi phút 06:00 -> mở khóa để sáng hôm sau báo lại
    // (Không tự tắt alarmActive: chỉ dừng khi nhấn nút bấm thường mở)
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
```

---

## 7. Nguyên lý hoạt động của chương trình

* **Chế độ không chặn (`non-blocking`):** Toàn bộ vòng lặp `loop()` dùng `millis()` cho đọc DHT11 (`2500 ms`), đọc RTC (`250 ms`), nhịp còi + LED (`200/150/500 ms`), nháy chữ hàng trên (`1000 ms`) và chống dội phím (`debounce 30 ms`). Nhờ đó nhấn nút tắt báo thuốc phản hồi tức thì mà không bị trễ.
* **Tương thích `Timer` trên UNO R3:** Hàm `tone()` dùng `Timer2`, không xung đột với `millis()` (`Timer0`). `tone()` chỉ tắt PWM (`analogWrite()`) trên `D3` và `D11`, còn đọc/ghi số thông thường cho DHT11 (`D3`) và LCD `D6` (`D11`) hoạt động hoàn toàn bình thường.
* **Độ chính xác âm lịch Việt Nam (UTC+7):** Do `double` trên ATmega328P chỉ là 32-bit, thuật toán Hồ Ngọc Đức đã được tách phần nguyên (`long`) và phần lẻ (`float`) quanh mốc năm 2000 (kèm ép kiểu `long` tránh tràn `int` 16-bit), đảm bảo tính chính xác ngày/tháng âm lịch suốt giai đoạn **2000–2099** và chỉ tính lại 1 lần mỗi khi sang ngày dương mới.
* **Logic báo thuốc một chiều:** Đúng **06:00**, `alarmActive` bật và giữ trạng thái kể cả khi sang `06:01` trở đi — chỉ tắt khi người dùng nhấn nút `A5`. Cờ `alarmTriggeredForThisMinute` ngăn còi kêu lại nếu bạn đã nhấn tắt ngay trong phút `06:00`, rồi tự mở khóa lúc `06:01` để sẵn sàng cho sáng hôm sau.

---

## 8. Nạp code và kiểm tra hoạt động

### 8.1. Biên dịch và nạp
1. Nhấn **`Cmd + S`** (macOS) hoặc **`Ctrl + S`** (Windows) để lưu file (đảm bảo chấm tròn nhỏ cạnh tên tab đã biến mất).
2. Nhấn **Verify** (`✓`) → chờ thông báo `Done compiling.`.
3. Cắm cáp USB, chọn đúng bo mạch **Arduino Uno** và cổng **COM** / **`/dev/cu.usbmodem...`**.
4. Nhấn **Upload** (`→`) → chờ thông báo `Done uploading.`.

### 8.2. Kiểm tra nhanh chế độ báo thuốc (không cần đợi tới 06:00 sáng)
1. Tạm sửa `ALARM_HOUR` và `ALARM_MINUTE` thành giờ hiện tại **+ 1 phút**, sau đó nhấn **Upload**.
2. Đúng phút hẹn, xác nhận:
   * Hàng trên LCD nháy **`UONG THUOC TG`** mỗi 1 giây; hàng dưới vẫn giữ cố định lịch dương/âm.
   * Passive buzzer kêu nhịp 4 tiếng bíp và đèn LED (`D6`) sáng/tắt đồng bộ theo nhịp chuông.
   * Chờ qua phút tiếp theo để chắc chắn chuông và LED **không tự tắt**.
   * Nhấn nút thường mở (`A5`) → còi và LED tắt hẳn, hàng trên LCD quay lại hiển thị giờ + nhiệt độ + độ ẩm.
3. Đổi lại `const int ALARM_HOUR = 6;` và `const int ALARM_MINUTE = 0;`, lưu và **Upload** bản chính thức.

---

## 9. Tắt đèn ON & L trên bo Arduino UNO R3

* **Đèn `L` (chân `D13`):** Đã được tắt sẵn bằng code trong `setup()` (`pinMode(LED_BUILTIN, OUTPUT); digitalWrite(LED_BUILTIN, LOW);`). Đèn chỉ chớp nhanh 1–2 lần khi bo vừa khởi động rồi tắt hẳn.
* **Đèn `ON` (đèn báo nguồn `5V`):** Nối cứng trực tiếp vào nguồn nên **không thể tắt bằng code**. Cách an toàn nhất để không bị chói mắt ban đêm là cắt một mẩu nhỏ **băng dính điện màu đen** dán che trực tiếp lên mắt đèn `ON`.

---

## 10. Xử lý sự cố thường gặp

| Triệu chứng / Thông báo lỗi | Nguyên nhân | Cách khắc phục |
|---|---|---|
| LCD sáng đèn nền nhưng không thấy chữ (hoặc toàn ô vuông đen) | Sai độ tương phản `V0`, quên nối `RW → GND` hoặc nhầm dây `D7`–`D12` | Vặn từ từ biến trở `10kΩ` ở chân `V0`; soát lại `RW` (chân 5) nối `GND` và thứ tự `RS/E/D4–D7`. |
| Góc phải hàng trên hiện `--C --%` | Lỏng dây DHT11 hoặc thiếu điện trở kéo (với cảm biến trần 4 chân) | Kiểm tra dây `DATA` đúng chân `D3` và nguồn `5V`/`GND`; bổ sung trở `4.7kΩ–10kΩ` nếu là cảm biến 4 chân trần. |
| Màn hình hiện `Loi RTC DS1302!` | Sai thứ tự dây tín hiệu DS1302 hoặc lỏng nguồn | Soát lại `RST → D2`, `DAT → D4`, `CLK → D5` (dễ cắm nhầm `DAT` và `CLK`). |
| Rút điện cắm lại bị mất giờ | Chưa lắp pin CR2032, lắp ngược cực hoặc pin yếu | Lắp pin CR2032 mới với mặt dấu **`+` hướng ra ngoài**. |
| Lỗi `no member named 'SetWriteProtected'` | Thiếu chữ `Is` trong tên hàm của `Rtc by Makuna` | Đảm bảo viết đúng **`Rtc.SetIsWriteProtected(false);`**. |
| Lỗi `redefinition of 'void setup()'` | Có từ 2 file `.ino` trở lên cùng nằm trong một thư mục | Đặt duy nhất `nhac_uong_thuoc.ino` trong thư mục `nhac_uong_thuoc/`. |
| Còi kêu rất nhỏ hoặc chỉ nghe tiếng "tạch" | Dùng nhầm *active buzzer* (đáy phủ keo đen kín có dấu `+`) | Đổi `tone(BUZZER_PIN, ALARM_FREQ)` → `digitalWrite(BUZZER_PIN, HIGH)` và `noTone(BUZZER_PIN)` → `digitalWrite(BUZZER_PIN, LOW)`. |
| Nhấn nút không tắt được báo thuốc | Cắm vào 2 chân nối thông sẵn trên nút 4 chân hoặc hở dây `GND` | Chuyển dây sang 2 chân chéo nhau của nút bấm (`A5` và `GND`). |

---

## 11. Tùy chỉnh nhanh

* **Đổi giờ uống thuốc:** Sửa `ALARM_HOUR` (0–23) và `ALARM_MINUTE` (0–59) ở đầu file.
* **Đổi tốc độ nháy chữ `UONG THUOC TG`:** Sửa `ALARM_BLINK_MS` (mặc định `1000` ms = 1 giây hiện / 1 giây tắt; đổi thành `500` ms nếu muốn nháy nhanh hơn).
* **Căn lề trái thay vì căn giữa:** Trong `drawLine1Alarm()`, đổi `" UONG THUOC TG  "` thành `"UONG THUOC TG   "`.
* **Đổi tần số / nhịp chuông:** Sửa `ALARM_FREQ` (1500–4000 Hz) và mảng `alarmStepDurations[8]` (ms; vị trí chẵn = kêu + sáng LED, vị trí lẻ = nghỉ + tắt LED).
