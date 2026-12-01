#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"

// A motorvezérlő ESP32-S3 Wi-Fi AP adatai
const char* WIFI_SSID = "XTRC-CAR";
const char* WIFI_PASS = "pass1234";

// Fix IP a kamera számára (elkerülve a 192.168.4.2 ütközést)
IPAddress local_IP(192, 168, 4, 50);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WebServer camServer(80);

// Klasszikus AI-Thinker ESP32-CAM pinout
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

bool initCamera() {
    camera_config_t config = {}; // Fontos: minden mező kinullázása
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        config.frame_size = FRAMESIZE_VGA; // 640x480
        config.jpeg_quality = 12;
        config.fb_count = 2;
        config.fb_location = CAMERA_FB_IN_PSRAM;
        config.grab_mode = CAMERA_GRAB_LATEST;
    } else {
        config.frame_size = FRAMESIZE_QVGA; // 320x240
        config.jpeg_quality = 15;
        config.fb_count = 1;
        config.fb_location = CAMERA_FB_IN_DRAM;
        config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Kamera hiba: 0x%x\n", err);
        return false;
    }

    Serial.println("Kamera inicializalva!");
    return true;
}

void handleRoot() {
    camServer.send(200, "text/html",
        "<!DOCTYPE html><html><body style='margin:0;background:#000;display:flex;justify-content:center;align-items:center;height:100vh;'>"
        "<img src='/stream' style='max-width:100%;max-height:100%;'>"
        "</body></html>");
}

void handleStream() {
    WiFiClient client = camServer.client();
    client.print(
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n"
        "Cache-Control: no-cache\r\n"
        "Access-Control-Allow-Origin: *\r\n\r\n"
    );

    while (client.connected()) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("Kepkocka hiba");
            delay(20);
            continue;
        }

        client.printf("--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
        client.write(fb->buf, fb->len);
        client.print("\r\n");

        esp_camera_fb_return(fb);
        delay(10);
    }
}

void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true, true);
    WiFi.setSleep(false);
    delay(200);

    // Gyors keresés, hogy lássuk, érzékeli-e egyáltalán az autó AP-ját
    Serial.println("Wi-Fi halozatok keresese...");
    int n = WiFi.scanNetworks();
    bool found = false;
    for (int i = 0; i < n; i++) {
        if (WiFi.SSID(i) == WIFI_SSID) {
            Serial.printf("Megtalalva: %s (RSSI: %d dBm, Ch: %d)\n",
                          WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
            found = true;
        }
    }
    if (!found) {
        Serial.printf("FIGYELEM: A(z) '%s' halozat nem latszik! (Talalt halozatok szama: %d)\n", WIFI_SSID, n);
    }

    WiFi.config(local_IP, gateway, subnet);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.print("Csatlakozas az autohoz");
    int tries = 0;
    while (WiFi.status() != WL_CONNECTED && tries < 30) {
        delay(500);
        Serial.print(".");
        tries++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nCsatlakozva!");
        Serial.print("Stream: http://");
        Serial.print(WiFi.localIP());
        Serial.println("/stream");
    } else {
        Serial.printf("\nSikertelen csatlakozas! WiFi status kod: %d\n", WiFi.status());
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n--- ESP32-CAM inditas ---");

    if (!initCamera()) {
        Serial.println("Kamera inditas sikertelen, leallas.");
        return;
    }

    connectWiFi();

    camServer.on("/", HTTP_GET, handleRoot);
    camServer.on("/stream", HTTP_GET, handleStream);
    camServer.begin();
}

void loop() {
    camServer.handleClient();
}