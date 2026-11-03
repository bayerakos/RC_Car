#include <Arduino.h>
#include "config.h"
#include "motor_control.h"
#include "web_server.h"

void setup() {
    Serial.begin(115200);
    delay(1000);

    initMotors();     // Hardver inicializálás
    initWebServer();  // Wi-Fi és szerver indítás
}

void loop() {
    handleWebServerClient(); // Hálózati kérések folyamatos kezelése
}