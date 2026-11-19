/*
  ESP32-CAM OV5640 - FIRST ROUND DIAGNOSTICS v1.0
  For classic 2x8 pin AI-Thinker-style ESP32-CAM, with or without CAM-MB.
  Arduino ESP32 core 2.x / 3.x.

  Checks:
    1) ESP32, flash and PSRAM information
    2) PSRAM allocation + 3 write/read passes over 512 KiB
    3) Camera power, XCLK and SCCB probe
    4) OV5640 ID registers 0x300A and 0x300B

  This does NOT test picture capture, the entire PSRAM capacity, or
  the physical flash capacity independently of the programmed image.
*/

#include <Arduino.h>
#include <Wire.h>
#include <esp_heap_caps.h>
#include <esp_arduino_version.h>

// Classic AI-Thinker ESP32-CAM GPIO wiring
static const int CAM_PWDN = 32;
static const int CAM_XCLK = 0;
static const int CAM_SDA  = 26;
static const int CAM_SCL  = 27;
static const uint8_t OV5640_ADDR = 0x3C;
static const size_t TEST_BYTES = 512UL * 1024UL;

struct TestResult {
  bool psramFound = false;
  bool psramOK = false;
  bool xclkOK = false;
  bool cameraACK = false;
  bool sensorReadOK = false;
  uint8_t sccbCode = 255;
  uint16_t sensorPID = 0;
};

uint8_t testPattern(size_t address, uint8_t seed) {
  return (uint8_t)(((address * 37UL) + seed) ^ (address >> 8) ^ (address >> 16));
}

void testMemory(TestResult &r) {
  Serial.println("\n=== 1. CHIP / FLASH / PSRAM ===");
  Serial.printf("Arduino ESP32 core: %s\n", ESP_ARDUINO_VERSION_STR);
  Serial.printf("Chip: %s\n", ESP.getChipModel());
  Serial.printf("Chip revision (raw): %lu\n", (unsigned long)ESP.getChipRevision());
  Serial.printf("CPU frequency: %lu MHz\n", (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash size (reported): %lu bytes\n", (unsigned long)ESP.getFlashChipSize());
  Serial.printf("Flash frequency: %lu Hz\n", (unsigned long)ESP.getFlashChipSpeed());
  Serial.printf("Internal free heap: %lu bytes\n", (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));

  r.psramFound = psramFound();
  Serial.printf("PSRAM detected: %s\n", r.psramFound ? "YES" : "NO");

  if (!r.psramFound) {
    Serial.println("PSRAM TEST: NOT RUN (PSRAM not initialized)");
    return;
  }

  Serial.printf("PSRAM mapped: %lu bytes\n", (unsigned long)ESP.getPsramSize());
  Serial.printf("PSRAM free: %lu bytes\n", (unsigned long)ESP.getFreePsram());
  Serial.printf("PSRAM test area: %lu bytes\n", (unsigned long)TEST_BYTES);

  uint8_t *memory = (uint8_t *)heap_caps_malloc(TEST_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!memory) {
    Serial.println("PSRAM allocation: FAILED");
    Serial.println("PSRAM TEST: FAIL");
    return;
  }

  Serial.println("PSRAM allocation: OK");
  const uint8_t seeds[] = {0x13, 0xA5, 0x5A};
  r.psramOK = true;

  for (unsigned int pass = 0; pass < 3 && r.psramOK; pass++) {
    for (size_t i = 0; i < TEST_BYTES; i++) {
      memory[i] = testPattern(i, seeds[pass]);
    }

    for (size_t i = 0; i < TEST_BYTES; i++) {
      uint8_t expected = testPattern(i, seeds[pass]);
      if (memory[i] != expected) {
        Serial.printf("Pass %u: FAIL at offset %lu, read=0x%02X, expected=0x%02X\n",
                      pass + 1, (unsigned long)i, memory[i], expected);
        r.psramOK = false;
        break;
      }
    }

    if (r.psramOK) Serial.printf("Pass %u: OK\n", pass + 1);
  }

  free(memory);
  Serial.printf("PSRAM TEST: %s\n", r.psramOK ? "PASS" : "FAIL");
}

bool startCameraClock() {
  static bool clockStarted = false;
  pinMode(CAM_PWDN, OUTPUT);
  digitalWrite(CAM_PWDN, LOW); // Camera active, not powered down
  delay(100);
  if (clockStarted) return true;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  bool ok = ledcAttach(CAM_XCLK, 20000000, 1);
  if (ok) ok = ledcWrite(CAM_XCLK, 1); // 50% duty, 1-bit
  clockStarted = ok;
  return ok;
#else
  double actualFrequency = ledcSetup(0, 20000000, 1);
  ledcAttachPin(CAM_XCLK, 0);
  ledcWrite(0, 1);
  clockStarted = (actualFrequency > 0);
  return clockStarted;
#endif
}

int readOV5640Register(uint16_t reg) {
  Wire.beginTransmission(OV5640_ADDR);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  uint8_t writeResult = Wire.endTransmission(false);
  if (writeResult != 0) {
    Serial.printf("Register 0x%04X address write error: %u\n", reg, writeResult);
    return -1;
  }

  if (Wire.requestFrom(OV5640_ADDR, (uint8_t)1) != 1) {
    Serial.printf("Register 0x%04X data read error\n", reg);
    return -1;
  }
  return Wire.read();
}

void testCamera(TestResult &r) {
  Serial.println("\n=== 2. OV5640 SCCB / SENSOR ID ===");
  Serial.printf("GPIO: PWDN=%d XCLK=%d SDA=%d SCL=%d\n", CAM_PWDN, CAM_XCLK, CAM_SDA, CAM_SCL);

  r.xclkOK = startCameraClock();
  Serial.printf("XCLK 20 MHz setup: %s\n", r.xclkOK ? "OK" : "FAIL");
  if (!r.xclkOK) {
    Serial.println("Camera SCCB test skipped: no XCLK");
    return;
  }
  delay(200);

  Wire.begin(CAM_SDA, CAM_SCL, 100000);
  Wire.setTimeOut(150);
  delay(100);

  Wire.beginTransmission(OV5640_ADDR);
  r.sccbCode = Wire.endTransmission();
  r.cameraACK = (r.sccbCode == 0);
  Serial.printf("SCCB 0x3C result: %u\n", r.sccbCode);
  Serial.printf("OV5640 address ACK: %s\n", r.cameraACK ? "YES" : "NO");

  if (!r.cameraACK) {
    // A different sensor such as OV2640 might respond at 0x30.
    Wire.beginTransmission(0x30);
    uint8_t alternate = Wire.endTransmission();
    Serial.printf("Other common camera address 0x30 result: %u\n", alternate);
    Serial.println("SENSOR ID: NOT READ");
    Wire.end();
    return;
  }

  int hi = readOV5640Register(0x300A);
  int lo = readOV5640Register(0x300B);
  if (hi < 0 || lo < 0) {
    Serial.println("SENSOR ID READ: FAIL");
    Wire.end();
    return;
  }

  r.sensorReadOK = true;
  r.sensorPID = (uint16_t)((hi << 8) | lo);
  Serial.printf("Sensor PID: 0x%04X\n", r.sensorPID);
  Serial.printf("OV5640 IDENTIFICATION: %s\n", r.sensorPID == 0x5640 ? "PASS" : "FAIL (different PID)");
  Wire.end();
}

void runDiagnostics() {
  TestResult r;
  Serial.println("\n=================================================");
  Serial.println("ESP32-CAM OV5640 FIRST ROUND DIAGNOSTICS v1.0");
  Serial.println("Board wiring: classic AI-Thinker ESP32-CAM");
  Serial.println("=================================================");

  testMemory(r);
  testCamera(r);

  Serial.println("\n=== SUMMARY ===");
  Serial.printf("PSRAM detection: %s\n", r.psramFound ? "DETECTED" : "NOT DETECTED");
  Serial.printf("PSRAM 512 KiB write/read: %s\n", r.psramFound ? (r.psramOK ? "PASS" : "FAIL") : "NOT TESTED");
  Serial.printf("Camera XCLK setup: %s\n", r.xclkOK ? "OK" : "FAIL");
  Serial.printf("Camera SCCB 0x3C: %s\n", r.xclkOK ? (r.cameraACK ? "ACK" : "NO ACK / TIMEOUT") : "NOT TESTED");
  Serial.printf("Camera OV5640 ID: %s\n", r.sensorReadOK ? (r.sensorPID == 0x5640 ? "PASS (0x5640)" : "FAIL (other PID)") : "NOT READ");
  Serial.println("=== END OF REPORT ===");
  Serial.println("Send the full serial output to technical support.");
  Serial.println("Type R and press Enter to repeat the test.");
}

void setup() {
  Serial.begin(115200);
  delay(2500);
  runDiagnostics();
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'r' || c == 'R') {
      runDiagnostics();
    }
  }
  delay(20);
}
