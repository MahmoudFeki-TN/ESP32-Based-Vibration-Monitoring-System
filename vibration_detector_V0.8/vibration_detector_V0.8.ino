#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

#define ALARM_PIN 15

const float THRESHOLD = 8;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pinMode(ALARM_PIN, OUTPUT);
  digitalWrite(ALARM_PIN, LOW);

  if (!mpu.begin()) {
    Serial.println("MPU not found");
    while (1);
  }
}
void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float ax = a.acceleration.x;
  float ay = a.acceleration.y;
  float az = a.acceleration.z;

  float vibration = abs(ax) + abs(ay) + abs(az) - 9.8;
  Serial.print("Vibration: ");
  Serial.println(vibration);

  if (vibration > THRESHOLD) {
    
    for (int i = 0; i < 20; i++) {
      digitalWrite(ALARM_PIN, HIGH);
      delay(50);
      digitalWrite(ALARM_PIN, LOW);
      delay(50);
    }
  }

  delay(50);
}

