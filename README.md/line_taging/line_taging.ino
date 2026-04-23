#define IN1 13
#define IN2 12
#define ENA 11
#define ENB 10
#define IN3 9
#define IN4 8
#define S1 3
#define S2 4
#define S3 5
#define S4 6
#define S5 7

int baseSpeed = 150;     // ความเร็วพื้นฐาน
int maxAdjust = 100;     // ความเร็วที่ใช้ปรับเมื่อเบี่ยง

void setup() {
  Serial.begin(9600);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(S1, INPUT); pinMode(S2, INPUT);
  pinMode(S3, INPUT); pinMode(S4, INPUT); pinMode(S5, INPUT);
}

void loop() {
  int s[5];
  s[0] = digitalRead(S1);
  s[1] = digitalRead(S2);
  s[2] = digitalRead(S3);
  s[3] = digitalRead(S4);
  s[4] = digitalRead(S5);

  // DEBUG: แสดงค่าเซนเซอร์
  Serial.print("Sensors: ");
  for (int i = 0; i < 5; i++) {
    Serial.print(s[i]); Serial.print(" ");
  }
  Serial.println();

  // แปลงเป็น weight: สมมุติ 0 = ดำ (เส้น), 1 = ขาว
  // ปรับน้ำหนักแต่ละตำแหน่ง: -2 -1 0 1 2
  int weights[5] = {-2, -1, 0, 1, 2};
  int total = 0;
  int activeCount = 0;
  for (int i = 0; i < 5; i++) {
    if (s[i] == 0) { // ตรวจจับเส้นสีดำ
      total += weights[i];
      activeCount++;
    }
  }

  // ถ้าไม่มีเซนเซอร์ใดเจอเส้น
  if (activeCount == 0) {
    stopMotors();
    return;
  }

  float error = total / (float)activeCount;

  // ปรับความเร็วล้อซ้าย-ขวา ตาม error
  int leftSpeed  = constrain(baseSpeed - error * maxAdjust, 0, 255);
  int rightSpeed = constrain(baseSpeed + error * maxAdjust, 0, 255);

  // สั่งหมุนล้อหน้า
  analogWrite(ENA, leftSpeed);
  analogWrite(ENB, rightSpeed);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);

  delay(20);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}
