#include "motor_control.h"
#include "config.h"

void initMotors() 
{
  pinMode(STBY, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(POT, INPUT);

  digitalWrite(STBY, HIGH);  //Motorvezerlo ebresztese
}

int readSmoothedPot() 
{
  long sum = 0;
  const int samples = 5;
  for(int i = 0; i<samples; i++)
  {
    sum += analogRead(POT);
    delay(10);
  }

  return sum/samples;
}

// Aktív fék a kormánynak, hogy ne csússzon túl
void stopSteering() {
    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, HIGH); 
    analogWrite(PWMB, 255);
    delay(10);
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, 0);
}

void moveForward() {
    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, 220);
    Serial.println("Motor előre fut");
}

void moveBackward() {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    analogWrite(PWMA, 220);
    Serial.println("Motor hátra fut");
}

void stopDrive() {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, 0);
}

void steerLeft() {
    int current = readSmoothedPot();
    if (current > minPot) {
        digitalWrite(BIN1, HIGH);
        digitalWrite(BIN2, LOW);
        analogWrite(PWMB, 160);
        delay(100); 
        stopSteering();
    }
}

void steerRight() {
    int current = readSmoothedPot();
    if (current < maxPot) {
        digitalWrite(BIN1, LOW);
        digitalWrite(BIN2, HIGH);
        analogWrite(PWMB, 160);
        delay(100); 
        stopSteering();
    }
}

void steerCenter() {
    stopDrive(); // Hátsó motor megállítása is

    unsigned long startTime = millis();
    while (abs(readSmoothedPot() - centerPot) > 3 && (millis() - startTime < 1500)) {
        int current = readSmoothedPot();
        if (current > centerPot) {
            digitalWrite(BIN1, LOW);
            digitalWrite(BIN2, HIGH);
        } else {
            digitalWrite(BIN1, HIGH);
            digitalWrite(BIN2, LOW);
        }
        analogWrite(PWMB, 140);
    }
    stopSteering();
}