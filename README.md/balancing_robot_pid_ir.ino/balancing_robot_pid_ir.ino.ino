
#include <PID_v1.h>
#include "I2Cdev.h"
#include "MPU6050_6Axis_MotionApps20.h"
#include <IRremote.h>
#include <Wire.h>

// === PIN DEFINITION ===
#define ENA 5
#define IN1 12
#define IN2 13
#define ENB 6
#define IN3 9
#define IN4 8
#define IR_PIN 3

// === MPU6050 + PID ===
MPU6050 mpu;
double input, output, setpoint = 180;
double Kp = 25, Ki = 0.015, Kd = 2.7;
PID pid(&input, &output, &setpoint, Kp, Ki, Kd, DIRECT);

// === IR ===
IRrecv irrecv(IR_PIN);
decode_results results;
int moveCommand = 0;

volatile bool mpuInterrupt = false;
uint8_t mpuIntStatus;
uint16_t packetSize, fifoCount;
uint8_t fifoBuffer[64];
Quaternion q;
VectorFloat gravity;
float ypr[3];

void dmpDataReady() {
  mpuInterrupt = true;
}

void setup() {
  Serial.begin(9600);
  Wire.begin();
  mpu.initialize();
  irrecv.enableIRIn();

  int devStatus = mpu.dmpInitialize();
  mpu.setXGyroOffset(220);
  mpu.setYGyroOffset(76);
  mpu.setZGyroOffset(-85);
  mpu.setZAccelOffset(1788);

  if (devStatus == 0) {
    mpu.setDMPEnabled(true);
    attachInterrupt(digitalPinToInterrupt(2), dmpDataReady, RISING);
    mpuIntStatus = mpu.getIntStatus();
    packetSize = mpu.dmpGetFIFOPacketSize();
    pid.SetMode(AUTOMATIC);
    pid.SetOutputLimits(-255, 255);
    pid.SetSampleTime(10);
  } else {
    Serial.print("DMP init failed: ");
    Serial.println(devStatus);
    while (1);
  }

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
}

void loop() {
  if (irrecv.decode(&results)) {
    switch (results.value) {
      case 0xFF629D: moveCommand = 1; break; // Forward
      case 0xFFA857: moveCommand = 2; break; // Backward
      case 0xFF22DD: moveCommand = 3; break; // Turn Left
      case 0xFFC23D: moveCommand = 4; break; // Turn Right
      case 0xFF02FD: moveCommand = 0; break; // Stop
    }
    irrecv.resume();
  }

  if (!mpuInterrupt || fifoCount < packetSize) return;

  mpuInterrupt = false;
  mpuIntStatus = mpu.getIntStatus();
  fifoCount = mpu.getFIFOCount();

  if ((mpuIntStatus & 0x10) || fifoCount == 1024) {
    mpu.resetFIFO();
    Serial.println("FIFO overflow!");
    return;
  }

  if (mpuIntStatus & 0x02) {
    while (fifoCount < packetSize) fifoCount = mpu.getFIFOCount();
    mpu.getFIFOBytes(fifoBuffer, packetSize);
    fifoCount -= packetSize;
    mpu.dmpGetQuaternion(&q, fifoBuffer);
    mpu.dmpGetGravity(&gravity, &q);
    mpu.dmpGetYawPitchRoll(ypr, &q, &gravity);
    input = ypr[1] * 180 / M_PI + 180;

    pid.Compute();

    adjustMotor(output, moveCommand);
  }
}

void adjustMotor(double baseOut, int cmd) {
  double left = baseOut, right = baseOut;

  if (cmd == 3) {  // Turn Left
    left -= 20;
    right += 20;
  } else if (cmd == 4) {  // Turn Right
    left += 20;
    right -= 20;
  } else if (cmd == 1) {  // Forward
    left += 10;
    right += 10;
  } else if (cmd == 2) {  // Backward
    left -= 10;
    right -= 10;
  }

  moveMotor(left, right);
}

void moveMotor(double left, double right) {
  analogWrite(ENA, constrain(abs(left), 0, 255));
  digitalWrite(IN1, left > 0 ? LOW : HIGH);
  digitalWrite(IN2, left > 0 ? HIGH : LOW);

  analogWrite(ENB, constrain(abs(right), 0, 255));
  digitalWrite(IN3, right > 0 ? LOW : HIGH);
  digitalWrite(IN4, right > 0 ? HIGH : LOW);
}
