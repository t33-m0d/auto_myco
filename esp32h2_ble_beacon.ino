// ======= BEACON (ESP32-H2) =======
#include <Arduino.h>
#include <NimBLEDevice.h>

// 128-bit Service UUID to identify our frames (keep same on both sketches)
static const char* kServiceUUID = "8d3f2a70-9e4d-4a0c-9a8b-9dc1f5c5b4e1";

// Optional Manufacturer ID (not required; we use service data instead)
// static const uint16_t kMfrId = 0x02E5; // Example

NimBLEAdvertising* adv;
uint16_t counter = 0;

std::string makePayload(uint16_t c) {
  // payload: [ver=0x01][flags=0xA5][counter lo][counter hi]
  std::string d;
  d.reserve(4);
  d.push_back((char)0x01);
  d.push_back((char)0xA5);
  d.push_back((char)(c & 0xFF));
  d.push_back((char)((c >> 8) & 0xFF));
  return d;
}

void setAdvFrame(uint16_t c) {
  NimBLEAdvertisementData advData;
  // Flags 0x06 = LE General Discoverable + BR/EDR not supported
  advData.setFlags(0x06);
  // Optional: include name (goes in adv, not scan response, to keep it simple)
  advData.setName("CERES-Beacon");

  // Add our service data
  advData.addServiceData(NimBLEUUID(kServiceUUID), makePayload(c));

  adv->setAdvertisementData(advData);
  // Non-connectable, non-directed beacon style
  adv->setType(ADV_TYPE_NONCONN_IND);
  // Reasonable interval (units of 0.625 ms) ~100–200 ms
  adv->setMinInterval(160);  // ~100 ms
  adv->setMaxInterval(240);  // ~150 ms
}

void setup() {
  Serial.begin(115200);
  delay(200);

  NimBLEDevice::init("CERES-Beacon");
  // Set radio power (dBm). Range: -12 .. +9 (mapped internally)
  NimBLEDevice::setPower(7); // a bit below max to be friendly

  adv = NimBLEDevice::getAdvertising();
  setAdvFrame(counter);

  adv->start();
  Serial.println("Beacon advertising started.");
}

uint32_t last = 0;

void loop() {
  // Update counter + payload once per second (no need to stop advertising on NimBLE)
  if (millis() - last >= 1000) {
    last = millis();
    counter++;
    setAdvFrame(counter);
    // Restart to push new adv data immediately (safe on NimBLE)
    adv->stop();
    adv->start();
    // Debug
    Serial.printf("Updated beacon payload, counter=%u\n", counter);
  }
}
