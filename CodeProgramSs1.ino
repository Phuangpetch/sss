/************************************************************
  โปรเจกต์ตัวอย่าง (สำหรับฝึกหัดมือใหม่)
  Arduino UNO + Slide Switch 3 ตัว + LED + Pot + Servo + TM1637

  ======================= สรุปการทำงาน =======================
  1) S1 = สวิตช์หลัก ON/OFF ของระบบทั้งหมด
     - S1 ON  -> LED ติด, ระบบทำงาน
     - S1 OFF -> LED ดับ, TM1637 เคลียร์, Servo ไป 0 องศา

  2) Potentiometer ควบคุม Servo จาก 0 ถึง 90 องศา
     - หมุนต่ำสุด  -> 0°
     - หมุนกลาง ๆ -> ~45°
     - หมุนสูงสุด -> 90°

  3) TM1637 แสดงผล 4 หลักรูปแบบ: [S2][S3][องศาหลักสิบ][องศาหลักหน่วย]
     ตัวอย่าง: S2=1, S3=1, Degree=85 -> แสดง "1185"

  4) S2 และ S3 เป็นสวิตช์ช่วยกำหนดตัวเลข 2 หลักหน้าของ TM1637
     - สวิตช์ ON  -> 1
     - สวิตช์ OFF -> 0

  ======================= การต่อวงจร (แนะนำ) =======================
  - ใช้ INPUT_PULLUP กับสวิตช์ เพื่อให้ค่านิ่ง
  - ต่อสวิตช์แต่ละตัว (S1/S2/S3):
      ขาหนึ่งต่อเข้าขา Digital (D4/D5/D6)
      อีกขาหนึ่งต่อ GND
    เมื่อสวิตช์ ON ต่อถึง GND -> Arduino อ่านเป็น LOW
    ในโค้ดจะ “กลับค่า” ให้ ON = 1, OFF = 0

  - LED + R 1k:
      D7 -> R 1k -> ขา + LED
      ขา - LED -> GND

  - Potentiometer:
      ขากลาง -> A0
      อีกสองขา -> 5V และ GND

  - Servo:
      Signal -> D9
      VCC -> 5V
      GND -> GND (กราวด์ร่วมกัน)

  - TM1637:
      CLK -> D2
      DIO -> D3
      VCC -> 5V
      GND -> GND

  หมายเหตุ: ต้องติดตั้งไลบรารี "TM1637Display"
************************************************************/

#include <Arduino.h>            // ไลบรารีพื้นฐานของ Arduino
#include <Servo.h>              // ไลบรารีควบคุม Servo
#include <TM1637Display.h>      // ไลบรารีควบคุมจอ TM1637

// ======================= กำหนดขาใช้งาน =======================

static const uint8_t PIN_S1_MASTER = 4;   // S1 = สวิตช์หลัก ON/OFF
static const uint8_t PIN_S2        = 5;   // S2 = สวิตช์บิตตัวที่ 1
static const uint8_t PIN_S3        = 6;   // S3 = สวิตช์บิตตัวที่ 2

static const uint8_t PIN_LED       = 7;   // LED แดง (ผ่าน R 1k)
static const uint8_t PIN_POT       = A0;  // Potentiometer (ขากลาง)
static const uint8_t PIN_SERVO     = 9;   // สัญญาณ Servo

static const uint8_t PIN_TM_CLK    = 2;   // TM1637 CLK
static const uint8_t PIN_TM_DIO    = 3;   // TM1637 DIO

// ======================= สร้างออบเจ็กต์อุปกรณ์ =======================

Servo gServo;                              // ออบเจ็กต์สำหรับ Servo
TM1637Display gDisplay(PIN_TM_CLK, PIN_TM_DIO); // ออบเจ็กต์สำหรับ TM1637

// ======================= ตัวแปรใช้งาน =======================

int gServoDeg = 0;   // เก็บองศา Servo ล่าสุด
int gS2 = 0;         // เก็บค่า S2 หลังแปลงเป็น 0/1
int gS3 = 0;         // เก็บค่า S3 หลังแปลงเป็น 0/1

// ======================= ฟังก์ชันอ่านสวิตช์แบบ INPUT_PULLUP =======================
// แนวคิด: INPUT_PULLUP จะอ่านได้ HIGH ตอน “ไม่ต่อ GND” และอ่าน LOW ตอน “ต่อถึง GND”
// แต่โจทย์ต้องการ ON=1, OFF=0 เราจึงกลับค่าให้ตรงตามโจทย์
int readSwitch01(uint8_t pin)
{
  int raw = digitalRead(pin);            // อ่านค่าจากขา (HIGH/LOW)
  return (raw == LOW) ? 1 : 0;           // ถ้า LOW แปลว่าสวิตช์ ON -> คืนค่า 1, ไม่งั้นคืน 0
}

// ======================= ฟังก์ชันแสดงผลบน TM1637 เป็น 4 หลัก =======================
// รูปแบบ: [S2][S3][หลักสิบองศา][หลักหน่วยองศา]
void showTM1637(int s2, int s3, int deg)
{
  if (deg < 0) deg = 0;                  // ป้องกันค่าองศาติดลบ
  if (deg > 90) deg = 90;                // ป้องกันค่าเกิน 90

  int tens = deg / 10;                   // หลักสิบขององศา
  int ones = deg % 10;                   // หลักหน่วยขององศา

  uint8_t digits[4];                     // เตรียมช่องแสดงผล 4 หลัก

  digits[0] = (uint8_t)s2;               // หลักที่ 1 = S2
  digits[1] = (uint8_t)s3;               // หลักที่ 2 = S3
  digits[2] = (uint8_t)tens;             // หลักที่ 3 = หลักสิบองศา
  digits[3] = (uint8_t)ones;             // หลักที่ 4 = หลักหน่วยองศา

  gDisplay.setSegments(digits, 4);       // สั่งจอให้แสดง 4 หลักตาม digits[]
}

// ======================= setup(): ทำครั้งเดียวตอนเปิดเครื่อง =======================
void setup()
{
  Serial.begin(115200);                  // เปิด Serial เพื่อดู log
  Serial.println();
  Serial.println("=== System Boot ===");

  pinMode(PIN_S1_MASTER, INPUT_PULLUP);  // ตั้ง S1 เป็น INPUT_PULLUP
  pinMode(PIN_S2,        INPUT_PULLUP);  // ตั้ง S2 เป็น INPUT_PULLUP
  pinMode(PIN_S3,        INPUT_PULLUP);  // ตั้ง S3 เป็น INPUT_PULLUP

  pinMode(PIN_LED, OUTPUT);              // ตั้ง LED เป็น OUTPUT
  digitalWrite(PIN_LED, LOW);            // เริ่มต้นให้ LED ดับ

  gServo.attach(PIN_SERVO);              // ผูก Servo กับขา D9
  gServoDeg = 0;                         // เริ่มที่ 0 องศา
  gServo.write(gServoDeg);               // สั่ง Servo ไปที่ 0 องศา

  gDisplay.setBrightness(7);             // ตั้งความสว่างจอ (0-7)
  gDisplay.clear();                      // เคลียร์จอ

  Serial.println("Setup done.");
}

// ======================= loop(): ทำซ้ำตลอดเวลา =======================
void loop()
{
  int masterOn = readSwitch01(PIN_S1_MASTER);  // อ่าน S1 ว่าระบบ ON หรือ OFF

  // ---------- กรณี S1 = OFF ----------
  if (masterOn == 0)
  {
    digitalWrite(PIN_LED, LOW);          // LED ดับ แสดงว่าระบบ OFF

    gServoDeg = 0;                       // ตั้งองศาไปที่ 0
    gServo.write(gServoDeg);             // สั่ง Servo ไปที่ 0

    gDisplay.clear();                    // เคลียร์จอ (โจทย์อนุโลมได้)
    delay(50);                           // หน่วงเล็กน้อยให้ระบบนิ่ง
    return;                              // ออกจาก loop รอบนี้ แล้วไปอ่าน S1 ใหม่
  }

  // ---------- กรณี S1 = ON ----------
  digitalWrite(PIN_LED, HIGH);           // LED ติด แสดงว่าระบบ ON

  gS2 = readSwitch01(PIN_S2);            // อ่าน S2 (แปลงเป็น 0/1 แล้ว)
  gS3 = readSwitch01(PIN_S3);            // อ่าน S3 (แปลงเป็น 0/1 แล้ว)

  int potRaw = analogRead(PIN_POT);      // อ่านค่า VR 0..1023
  int deg = map(potRaw, 0, 1023, 0, 90); // แปลงเป็นองศา 0..90 ตามโจทย์

  if (deg < 0) deg = 0;                  // ป้องกันค่าหลุดช่วง
  if (deg > 90) deg = 90;                // ป้องกันค่าหลุดช่วง

  gServoDeg = deg;                       // เก็บองศาไว้
  gServo.write(gServoDeg);               // สั่ง Servo หมุนตามองศา

  showTM1637(gS2, gS3, gServoDeg);       // แสดงผลเป็น 4 หลัก: S2 S3 Degree

  // พิมพ์ log ลง Serial เพื่อให้มือใหม่ดูการทำงานได้ทันที
  Serial.print("S1=");
  Serial.print(masterOn);
  Serial.print("  S2=");
  Serial.print(gS2);
  Serial.print("  S3=");
  Serial.print(gS3);
  Serial.print("  POT=");
  Serial.print(potRaw);
  Serial.print("  DEG=");
  Serial.println(gServoDeg);

  delay(50);                             // หน่วงเพื่อให้ค่าดูนิ่ง และไม่อัปเดตถี่เกิน
}

/********************************************************************
  ======================= ผลจำลอง (Simulated Run) =======================
  หมายเหตุ:
  - เพราะสวิตช์ใช้ INPUT_PULLUP:
        สวิตช์ ON  -> ต่อ GND -> digitalRead() = LOW -> readSwitch01() คืนค่า 1
        สวิตช์ OFF -> ไม่ต่อ GND -> digitalRead() = HIGH -> readSwitch01() คืนค่า 0
  - องศา Servo ได้จาก potRaw:
      potRaw = 0      -> deg = 0
      potRaw ≈ 512    -> deg ≈ 45
      potRaw = 1023   -> deg = 90
  - TM1637 แสดงเป็น [S2][S3][Dสิบ][Dหน่วย]

  ======================================================================
  กรณีที่ 1) S1 = OFF (ระบบปิด)
  ----------------------------------------------------------------------
  เงื่อนไขอินพุต:
    S1=0 (OFF)  | S2/S3 อะไรก็ได้ | potRaw อะไรก็ได้
  ผลลัพธ์ที่เกิดขึ้น:
    - LED = ดับ
    - Servo = 0°
    - TM1637 = เคลียร์จอ (ว่าง)
    - Serial = (ไม่มีบรรทัดใหม่ เพราะ return ก่อนพิมพ์ log)

  ตัวอย่าง:
    อินพุต: S1=OFF, S2=ON, S3=OFF, potRaw=800
    ผลลัพธ์: LED ดับ, Servo 0°, จอว่าง, ไม่พิมพ์ Serial

  ======================================================================
  กรณีที่ 2) S1 = ON และ S2/S3 = 00
  ----------------------------------------------------------------------
  2.1) potRaw ต่ำสุด
    อินพุต: S1=1, S2=0, S3=0, potRaw=0
    - Servo = 0°
    - TM1637 = "0000"
    - LED = ติด
    - Serial:
      S1=1  S2=0  S3=0  POT=0  DEG=0

  2.2) potRaw กลาง ๆ
    อินพุต: S1=1, S2=0, S3=0, potRaw=512
    - Servo ≈ 45°
    - TM1637 = "0045"
    - LED = ติด
    - Serial:
      S1=1  S2=0  S3=0  POT=512  DEG=45

  2.3) potRaw สูงสุด
    อินพุต: S1=1, S2=0, S3=0, potRaw=1023
    - Servo = 90°
    - TM1637 = "0090"
    - LED = ติด
    - Serial:
      S1=1  S2=0  S3=0  POT=1023  DEG=90

  ======================================================================
  กรณีที่ 3) S1 = ON และ S2/S3 = 01
  ----------------------------------------------------------------------
  3.1) potRaw ต่ำสุด
    อินพุต: S1=1, S2=0, S3=1, potRaw=0
    - Servo = 0°
    - TM1637 = "0100"
    - LED = ติด
    - Serial:
      S1=1  S2=0  S3=1  POT=0  DEG=0

  3.2) potRaw กลาง ๆ
    อินพุต: S1=1, S2=0, S3=1, potRaw=512
    - Servo ≈ 45°
    - TM1637 = "0145"
    - LED = ติด
    - Serial:
      S1=1  S2=0  S3=1  POT=512  DEG=45

  3.3) potRaw สูงสุด
    อินพุต: S1=1, S2=0, S3=1, potRaw=1023
    - Servo = 90°
    - TM1637 = "0190"
    - LED = ติด
    - Serial:
      S1=1  S2=0  S3=1  POT=1023  DEG=90

  ======================================================================
  กรณีที่ 4) S1 = ON และ S2/S3 = 10
  ----------------------------------------------------------------------
  4.1) potRaw ต่ำสุด
    อินพุต: S1=1, S2=1, S3=0, potRaw=0
    - Servo = 0°
    - TM1637 = "1000"
    - LED = ติด
    - Serial:
      S1=1  S2=1  S3=0  POT=0  DEG=0

  4.2) potRaw กลาง ๆ
    อินพุต: S1=1, S2=1, S3=0, potRaw=512
    - Servo ≈ 45°
    - TM1637 = "1045"
    - LED = ติด
    - Serial:
      S1=1  S2=1  S3=0  POT=512  DEG=45

  4.3) potRaw สูงสุด
    อินพุต: S1=1, S2=1, S3=0, potRaw=1023
    - Servo = 90°
    - TM1637 = "1090"
    - LED = ติด
    - Serial:
      S1=1  S2=1  S3=0  POT=1023  DEG=90

  ======================================================================
  กรณีที่ 5) S1 = ON และ S2/S3 = 11
  ----------------------------------------------------------------------
  5.1) potRaw ต่ำสุด
    อินพุต: S1=1, S2=1, S3=1, potRaw=0
    - Servo = 0°
    - TM1637 = "1100"
    - LED = ติด
    - Serial:
      S1=1  S2=1  S3=1  POT=0  DEG=0

  5.2) potRaw กลาง ๆ
    อินพุต: S1=1, S2=1, S3=1, potRaw=512
    - Servo ≈ 45°
    - TM1637 = "1145"
    - LED = ติด
    - Serial:
      S1=1  S2=1  S3=1  POT=512  DEG=45

  5.3) potRaw สูงสุด
    อินพุต: S1=1, S2=1, S3=1, potRaw=1023
    - Servo = 90°
    - TM1637 = "1190"
    - LED = ติด
    - Serial:
      S1=1  S2=1  S3=1  POT=1023  DEG=90

  ======================================================================
  ตัวอย่างตามโจทย์ที่ให้มา:
  ----------------------------------------------------------------------
  อินพุต: S1=ON, S2=1, S3=1, Degree=85
  ผลลัพธ์: TM1637 แสดง "1185"
  Serial (ตัวอย่าง):
    S1=1  S2=1  S3=1  POT=???  DEG=85
********************************************************************/
