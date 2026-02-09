#include <Arduino.h>
#include <NimBLEDevice.h>

static const char* TARGET_UUID =
  "26D0814C-F81C-4B2D-AC57-032E2AFF8642";

static bool parseIBeacon(const std::string& mfg,
                         String& uuidStr, uint16_t& major,
                         uint16_t& minor, int8_t& txPower) {
  if (mfg.size() < 25) return false;
  const uint8_t* p = (const uint8_t*)mfg.data();
  if (p[0] != 0x4C || p[1] != 0x00 || p[2] != 0x02 || p[3] != 0x15) return false;

  char buf[37];
  snprintf(buf, sizeof(buf),
    "%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
    p[4],p[5],p[6],p[7], p[8],p[9],p[10],p[11],
    p[12],p[13], p[14],p[15], p[16],p[17],p[18],p[19]);
  uuidStr = buf;
  major   = (uint16_t)((p[20] << 8) | p[21]);
  minor   = (uint16_t)((p[22] << 8) | p[23]);
  txPower = (int8_t)p[24];
  return true;
}

class AdvCB : public NimBLEAdvertisedDeviceCallbacks {
  void onResult(NimBLEAdvertisedDevice* dev) override {
    if (!dev->haveManufacturerData()) return;

    String uuid; uint16_t major, minor; int8_t tx;
    if (!parseIBeacon(dev->getManufacturerData(), uuid, major, minor, tx)) return;
    if (!uuid.equalsIgnoreCase(TARGET_UUID)) return;

    Serial.println("---- iBeacon match ----");
    Serial.printf("Addr : %s\n", dev->getAddress().toString().c_str());
    Serial.printf("UUID : %s\n", uuid.c_str());
    Serial.printf("Major: %u  Minor: %u\n", major, minor);
    Serial.printf("TxPw : %d dBm  RSSI: %d dBm\n", tx, dev->getRSSI());
    Serial.println("-----------------------\n");
  }
};

void setup() {
  Serial.begin(115200);
  NimBLEDevice::init("CERES-iBeacon-Scanner");
  NimBLEDevice::setPower(7);

  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new AdvCB(), false);
  scan->setActiveScan(true);
  scan->setInterval(45);
  scan->setWindow(30);
  scan->setDuplicateFilter(true);

  // continuous scan
  scan->start(0, /*isContinue=*/true, /*restart=*/true);
}

void loop() { delay(100); }
