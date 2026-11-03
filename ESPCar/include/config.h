#ifndef CONFIG_H
#define CONFIG_H

//PIN kiosztas

const int STBY = 4;
const int PWMA = 5;
const int AIN1 = 6;
const int AIN2 = 7;

const int PWMB = 3;
const int BIN1 = 8;
const int BIN2 = 18;

const int POT = 15;


//Kormány poti határok
const int minPot = 380;
const int maxPot = 530;
const int centerPot = 405;
const int deadZone = 10;

//WiFi
const char* const WIFI_SSID = "XTRC-CAR";
const char* const WIFI_PASS = "pass1234";

#endif