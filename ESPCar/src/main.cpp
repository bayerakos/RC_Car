#include <Arduino.h>
#include <stdio.h>


//PIN kiosztas

const int STBY = 4;
const int PWMA = 5;
const int AIN1 = 6;
const int AIN2 = 7;

const int PWMB = 3;
const int BIN1 = 8;
const int BIN2 = 18;

const int POT = 15;

//Timer a gombhoz
unsigned long lastDriveTime = 0;
unsigned long lastSteerTime = 0;

const unsigned long DRIVE_TIMEOUT_MS = 300;
const unsigned long STEER_TIMEOUT_MS = 150;

bool motorRunning = false;
bool steeringActive = false;

//Kormány poti határok
const int minPot = 380;
const int maxPot = 530;
const int centerPot = 405;
const int deadZone = 10;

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

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Teszt setup elindul");
  
  unsigned long startTime = millis();
  while (!Serial && (millis() - startTime < 4000)) {
    delay(10);
  }

  pinMode(STBY, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(POT, INPUT);

  digitalWrite(STBY, HIGH);  //Motorvezerlo ebresztese

  Serial.println("Motor vezérlés:");
  Serial.println("Parancsok: w - elore; s - hatra; a - balra; d jobbra");

}

void loop() {

  int currentPotValue = readSmoothedPot();

  static unsigned long lastPrint = 0;
  if (millis()-lastPrint >250)
  {
    Serial.println(currentPotValue);
    lastPrint = millis();
  }
  /*
  char command = '\0';

  if(Serial.available()>0)
  {
    command = Serial.read();
  }

  if(command == 'w')
  {

    digitalWrite(AIN1, HIGH);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, 200);
    lastDriveTime = millis();
    motorRunning = true;
  }
  else if (command == 's')
  {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, HIGH);
    analogWrite(PWMA, 200);
    lastDriveTime = millis();
    motorRunning = true;
  }

  else if (command == 'a')
  {
    if(currentPotValue > minPot)
    {
      digitalWrite(BIN1, HIGH);
      digitalWrite(BIN2, LOW);
      analogWrite(PWMB, 200);
      lastSteerTime = millis();
      steeringActive = true;
    }
    else
    {
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, LOW);
      analogWrite(PWMB, 0);
    }
  }
  else if (command == 'd')
  {
    if(currentPotValue < maxPot)
    {
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, HIGH);
      analogWrite(PWMB, 200);
      lastSteerTime = millis();
      steeringActive = true;
    }
    else
    {
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, LOW);
      analogWrite(PWMB, 0);
    }
  }
  else 
  {
    if(currentPotValue > (centerPot + deadZone))
    {
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, HIGH);
      analogWrite(PWMB, 150); 
    }
    if(currentPotValue < (centerPot - deadZone))
    {
      digitalWrite(BIN1, HIGH);
      digitalWrite(BIN2, LOW);
      analogWrite(PWMB, 150); 
    }
    else
    {
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, LOW);
      analogWrite(PWMB, 0);
    }

  }

  //Ha fut a motor és nem jött további parancs, akkor stop
  if(motorRunning && (millis() - lastDriveTime > DRIVE_TIMEOUT_MS))
  {
    digitalWrite(AIN1, LOW);
    digitalWrite(AIN2, LOW);
    analogWrite(PWMA, 0);
    motorRunning = false;
  }

  int checkPot = analogRead(POT);
  if(steeringActive && ((millis() - lastSteerTime > STEER_TIMEOUT_MS) || (checkPot <= minPot && BIN1) || (checkPot >= maxPot && BIN2)))
  {
    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, 0);
    steeringActive = false;
  }
 */

}


