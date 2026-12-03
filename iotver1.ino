#include <ESP32Servo.h>

const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int SERVO_PIN = 13;
const int LED_GREEN = 25;
const int LED_RED = 26;

// ปรับระยะตรวจจับเป็น 50 ซม.
const float CLOSE_DISTANCE = 50.0; // ปิดแผงกั้นเมื่อน้ำหรือวัตถุเข้ามาใกล้กว่าหรือเท่ากับ 50 ซม.
const float OPEN_DISTANCE  = 55.0; // เปิดแผงกั้นเมื่อห่างออกไปตั้งแต่ 55 ซม. ขึ้นไป

const int ANGLE_OPEN  = 0;
const int ANGLE_CLOSE = 90;

Servo barrierServo;
bool isBarrierClosed = false;

void moveBarrier(int targetAngle) {
  barrierServo.setPeriodHertz(50);
  barrierServo.attach(SERVO_PIN, 500, 2400);
  barrierServo.write(targetAngle);
  delay(450);
  barrierServo.detach();
}

float readSingleDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;

  float cm = (duration * 0.0343) / 2.0;
  if (cm < 2.0 || cm > 200.0) return -1;
  return cm;
}

float getFilteredDistance() {
  float readings[5];
  int validCount = 0;

  for (int i = 0; i < 5; i++) {
    float d = readSingleDistance();
    if (d > 0) {
      readings[validCount++] = d;
    }
    delay(15);
  }

  if (validCount < 3) return -1;

  for (int i = 0; i < validCount - 1; i++) {
    for (int j = i + 1; j < validCount; j++) {
      if (readings[i] > readings[j]) {
        float temp = readings[i];
        readings[i] = readings[j];
        readings[j] = temp;
      }
    }
  }
  return readings[validCount / 2];
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);

  moveBarrier(ANGLE_OPEN);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);

  Serial.println("Smart Flood Barrier (50 cm) Ready!");
}

void loop() {
  float distance = getFilteredDistance();

  if (distance > 0) {
    Serial.print("ระยะห่าง: ");
    Serial.print(distance);
    Serial.println(" ซม.");

    if (distance <= CLOSE_DISTANCE && !isBarrierClosed) {
      Serial.println(">>> เตือนภัย! ปิดแผงกั้นน้ำ <<<");
      digitalWrite(LED_GREEN, LOW);
      digitalWrite(LED_RED, HIGH);
      moveBarrier(ANGLE_CLOSE);
      isBarrierClosed = true;
    } 
    else if (distance >= OPEN_DISTANCE && isBarrierClosed) {
      Serial.println(">>> ปกติ เปิดแผงกั้นน้ำ <<<");
      digitalWrite(LED_GREEN, HIGH);
      digitalWrite(LED_RED, LOW);
      moveBarrier(ANGLE_OPEN);
      isBarrierClosed = false;
    }
  } else {
    Serial.println("อยู่นอกระยะตรวจจับ (นิ่ง)");
  }

  delay(200);
}
