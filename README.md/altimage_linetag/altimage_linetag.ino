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

int baseSpeed = 150;
int maxAdjust = 100;
int lastDirection = 0; // -1 = ซ้าย, 1 = ขวา, 0 = ตรง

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

  // DEBUG
  Serial.print("Sensors: ");
  for (int i = 0; i < 5; i++) {
    Serial.print(s[i]); Serial.print(" ");
  }
  Serial.println();

  // แปลงเป็นค่าถ่วงน้ำหนัก
  int weights[5] = {-2, -1, 0, 1, 2};
  int total = 0, count = 0;
  for (int i = 0; i < 5; i++) {
    if (s[i] == 0) { // ตรวจเจอเส้น (ดำ)
      total += weights[i];
      count++;
    }
  }

  if (count == 0) {
    // ไม่พบเส้นเลย: กลับเข้ากลางตามทิศล่าสุด
    Serial.println("Lost line, recovering...");

    if (lastDirection == -1) {
      // หันซ้าย
      analogWrite(ENA, 100);
      analogWrite(ENB, 100);
      digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
      digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
    } else if (lastDirection == 1) {
      // หันขวา
      analogWrite(ENA, 100);
      analogWrite(ENB, 100);
      digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
      digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
    } else {
      // ไม่รู้ทิศ: หยุด
      stopMotors();
    }

    delay(100);
    return;
  }

  // คำนวณ error และทิศทาง
  float error = total / (float)count;

  if (error > 0.2) lastDirection = 1;   // ขวา
  else if (error < -0.2) lastDirection = -1; // ซ้าย
  else lastDirection = 0; // ตรง

  // คำนวณความเร็วซ้าย-ขวา
  int leftSpeed = constrain(baseSpeed - error * maxAdjust, 0, 255);
  int rightSpeed = constrain(baseSpeed + error * maxAdjust, 0, 255);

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
