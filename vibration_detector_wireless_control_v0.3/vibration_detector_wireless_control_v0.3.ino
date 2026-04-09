#include <Wire.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "MPU6050.h"

MPU6050 mpu;
Preferences storage;

// ---- Pins ----
#define BUZZER_PIN 5

// ---- BLE UUIDs ----
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define CONTROL_CHAR_UUID   "abcdef01-1234-1234-1234-abcdefabcdef"
#define LOG_CHAR_UUID       "abcdef02-1234-1234-1234-abcdefabcdef"

// ---- State ----
bool armed = false;
int eventCount = 0;

// ---- BLE globals ----
BLECharacteristic *controlChar;
BLECharacteristic *logChar;

// ---- BLE Write Callback ----
class ControlCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String cmd = pCharacteristic->getValue().c_str();
    cmd.trim();

    if (cmd == "ARM") {
      armed = true;
    } 
    else if (cmd == "DISARM") {
      armed = false;
      noTone(BUZZER_PIN);
    }
  }
};

// ---- Setup BLE ----
void setupBLE() {
  BLEDevice::init("VibeAlarm");
  BLEServer *server = BLEDevice::createServer();
  BLEService *service = server->createService(SERVICE_UUID);

  // Write characteristic (ARM/DISARM)
  controlChar = service->createCharacteristic(
    CONTROL_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  controlChar->setCallbacks(new ControlCallback());

  // Read characteristic (log counter)
  logChar = service->createCharacteristic(
    LOG_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ
  );

  service->start();
  server->getAdvertising()->start();
}

// ---- MPU Setup ----
void setupMPU() {
  Wire.begin();
  mpu.initialize();
}

// ---- EEPROM-style Storage ----
void setupStorage() {
  storage.begin("vibe", false);
  eventCount = storage.getInt("count", 0);
}

// ---- Update BLE log value ----
void updateLogBLE() {
  char buf[12];
  sprintf(buf, "%d", eventCount);
  logChar->setValue(buf);
}

// ---- Log vibration event ----
void logEvent() {
  eventCount++;
  storage.putInt("count", eventCount);
  updateLogBLE();
}

// ---- Siren ----
void siren() {
  for (int i = 0; i < 3; i++) {
    tone(BUZZER_PIN, 1200);
    delay(200);
    tone(BUZZER_PIN, 1800);
    delay(200);
  }
  noTone(BUZZER_PIN);
}

// ---- Setup ----
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  setupStorage();
  setupMPU();
  setupBLE();

  updateLogBLE();
}

// ---- Loop ----
void loop() {
  if (!armed) return;

  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);

  // rough vibration magnitude
  float vib =
    abs(ax) / 16384.0 +
    abs(ay) / 16384.0 +
    abs(az - 16384) / 16384.0;

  if (vib > 5) {
    logEvent();
    siren();
    delay(1000); // cooldown
  }

  delay(50);
}
