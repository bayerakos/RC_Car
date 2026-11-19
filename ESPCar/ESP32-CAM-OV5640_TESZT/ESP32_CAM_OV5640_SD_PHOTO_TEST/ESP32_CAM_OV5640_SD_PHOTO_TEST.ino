/*
  ESP32-CAM OV5640 - SD PHOTO + FLASH LED TEST v1.0
  Board: AI Thinker ESP32-CAM (classic 2x8-pin module)
  Programmer: ESP32-CAM-MB

  On boot: one photo test. Send R/r via Serial Monitor to repeat.
  SD_MMC in 1-bit mode so GPIO4 can control the white flash LED.
  The SD volume is unmounted after every attempt, including failures.
  Requires Arduino-ESP32 with esp_camera and SD_MMC libraries.
*/

#include <Arduino.h>
#include "esp_camera.h"
#include "esp_err.h"
#include "SD_MMC.h"

// AI-Thinker ESP32-CAM camera pinout
#define CAM_PWDN       32
#define CAM_RESET      -1
#define CAM_XCLK        0
#define CAM_SDA        26
#define CAM_SCL        27
#define CAM_D0          5
#define CAM_D1         18
#define CAM_D2         19
#define CAM_D3         21
#define CAM_D4         36
#define CAM_D5         39
#define CAM_D6         34
#define CAM_D7         35
#define CAM_VSYNC      25
#define CAM_HREF       23
#define CAM_PCLK       22
#define FLASH_LED_PIN   4

static void flashOff() {
  digitalWrite(FLASH_LED_PIN, LOW);
}

static void releaseSD() {
  SD_MMC.end();
  flashOff();
}

static bool getFreeName(char *out, size_t capacity) {
  for (unsigned i = 1; i <= 9999; ++i) {
    snprintf(out, capacity, "/IMG%04u.JPG", i);
    if (!SD_MMC.exists(out)) return true;
  }
  return false;
}

static bool startCamera() {
  camera_config_t c = {};
  c.pin_pwdn = CAM_PWDN;
  c.pin_reset = CAM_RESET;
  c.pin_xclk = CAM_XCLK;
  c.pin_sccb_sda = CAM_SDA;
  c.pin_sccb_scl = CAM_SCL;
  c.pin_d0 = CAM_D0;
  c.pin_d1 = CAM_D1;
  c.pin_d2 = CAM_D2;
  c.pin_d3 = CAM_D3;
  c.pin_d4 = CAM_D4;
  c.pin_d5 = CAM_D5;
  c.pin_d6 = CAM_D6;
  c.pin_d7 = CAM_D7;
  c.pin_vsync = CAM_VSYNC;
  c.pin_href = CAM_HREF;
  c.pin_pclk = CAM_PCLK;

  c.xclk_freq_hz = 20000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = FRAMESIZE_XGA;  // 1024 x 768
  c.jpeg_quality = 12;          // 0 = better quality, 63 = lower quality
  c.fb_count = 1;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

  esp_err_t err = esp_camera_init(&c);
  Serial.printf("Camera init: 0x%X (%s)\n", (unsigned)err, esp_err_to_name(err));
  if (err != ESP_OK) return false;

  sensor_t *s = esp_camera_sensor_get();
  if (!s) {
    Serial.println("HIBA: A kamera szenzorobjektuma nem erheto el.");
    esp_camera_deinit();
    return false;
  }
  Serial.printf("Sensor PID: 0x%04X\n", s->id.PID);
  if (s->id.PID != 0x5640) {
    Serial.println("HIBA: Nem OV5640 szenzor kerult felismeresre.");
    esp_camera_deinit();
    return false;
  }
  return true;
}

static void runTest() {
  Serial.println();
  Serial.println("==========================================");
  Serial.println("ESP32-CAM OV5640 SD PHOTO TEST v1.0");
  Serial.println("==========================================");
  Serial.printf("PSRAM: %s, mapped: %lu bytes\n",
                psramFound() ? "OK" : "NINCS",
                (unsigned long)ESP.getPsramSize());

  flashOff();
  Serial.println("SD-kartya ellenorzese (1 bites SD_MMC mod)...");
  // false = NEVER format the customer's card automatically!
  if (!SD_MMC.begin("/sdcard", true, false)) {
    Serial.println("NINCS SD-KARTYA, vagy nem olvashato / nem tamogatott a fajlrendszer.");
    releaseSD();
    Serial.println("Tegyen be egy FAT32-re formazott microSD-kartyat!");
    Serial.println("Ezutan kuldj egy R karaktert az ujraprobalashoz.");
    return;
  }
  if (SD_MMC.cardType() == CARD_NONE) {
    Serial.println("NINCS SD-KARTYA!");
    releaseSD();
    Serial.println("Tegy be microSD-kartyat, majd kuldj R-t!");
    return;
  }

  Serial.printf("SD-kartya: OK, meret: %llu MiB\n",
                (unsigned long long)(SD_MMC.cardSize() / 1048576ULL));

  if (!psramFound()) {
    Serial.println("HIBA: Nem detektalhato PSRAM. A kepkeszites nem indul.");
    releaseSD();
    Serial.println("SD-kartya levalasztva; kiveheto. R = uj teszt.");
    return;
  }

  if (!startCamera()) {
    releaseSD();
    Serial.println("HIBA: Kamera inicializalasa / felismerese sikertelen.");
    Serial.println("SD-kartya levalasztva; kiveheto. R = uj teszt.");
    return;
  }

  char filename[20];
  if (!getFreeName(filename, sizeof(filename))) {
    Serial.println("HIBA: Nincs szabad IMG0001.JPG ... IMG9999.JPG fajlnev.");
    esp_camera_deinit();
    releaseSD();
    Serial.println("SD-kartya levalasztva; kiveheto. R = uj teszt.");
    return;
  }

  // A kamera automatikus expoziciojanak beallasa az elso nehany kepen.
  Serial.println("Kamera stabilizalasa...");
  for (int i = 0; i < 2; ++i) {
    camera_fb_t *warmup = esp_camera_fb_get();
    if (warmup) esp_camera_fb_return(warmup);
  }

  // LED on BEFORE grabbing the actual frame, off immediately afterwards.
  Serial.println("FOTO KESZUL - vaku LED BE!");
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(250);
  camera_fb_t *fb = esp_camera_fb_get();
  flashOff();
  Serial.println("Vaku LED KI.");

  if (!fb || !fb->buf || fb->len < 4) {
    Serial.println("HIBA: Nem sikerult kepet kesziteni.");
    if (fb) esp_camera_fb_return(fb);
    esp_camera_deinit();
    releaseSD();
    Serial.println("SD-kartya levalasztva; kiveheto. R = uj teszt.");
    return;
  }

  const size_t imageLength = fb->len;
  bool jpegOK = fb->buf[0] == 0xFF && fb->buf[1] == 0xD8 &&
                fb->buf[imageLength - 2] == 0xFF && fb->buf[imageLength - 1] == 0xD9;
  Serial.printf("Kep: %u x %u, %u byte, JPEG-jelolok: %s\n",
                (unsigned)fb->width, (unsigned)fb->height,
                (unsigned)imageLength, jpegOK ? "OK" : "HIBA");

  Serial.printf("Mentes: %s\n", filename);
  File file = SD_MMC.open(filename, FILE_WRITE);
  size_t written = 0;
  if (file) {
    written = file.write(fb->buf, imageLength);
    file.flush();
    file.close();
  } else {
    Serial.println("HIBA: A fajl nem nyithato meg irasra.");
  }
  esp_camera_fb_return(fb);
  esp_camera_deinit();

  bool fileOK = false;
  if (written == imageLength) {
    File check = SD_MMC.open(filename, FILE_READ);
    if (check) {
      fileOK = (check.size() == imageLength);
      check.close();
    }
  }

  Serial.printf("Irt byte-ok: %u / %u\n", (unsigned)written, (unsigned)imageLength);
  Serial.printf("Fajl visszaellenorzes: %s\n", fileOK ? "OK" : "HIBA");
  releaseSD(); // All file handles are closed, the SD card is unmounted.

  Serial.println("------------------------------------------");
  if (fileOK && jpegOK) {
    Serial.printf("SIKER! A kep elkeszult: %s\n", filename);
    Serial.println("KIVEHETED AZ SD-KARTYAT!");
  } else {
    Serial.println("HIBA: A kep nem biztos, hogy helyesen mentodott.");
    Serial.println("Az SD-kartya levalasztva, kiveheto.");
  }
  Serial.println("Uj fotohoz tedd vissza az SD-kartyat, majd kuldj R-t!");
  Serial.println("==========================================");
}

void setup() {
  Serial.begin(115200);
  pinMode(FLASH_LED_PIN, OUTPUT);
  flashOff();
  delay(1800);
  runTest();
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'R' || c == 'r') {
      runTest();
    }
  }
  delay(20);
}
