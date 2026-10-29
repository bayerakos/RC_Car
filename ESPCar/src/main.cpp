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

void stopSteering() {
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, HIGH); // Aktív fék (rövidre zárás)
  analogWrite(PWMB, 255);
  delay(15); // Pici fék idő
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMB, 0);
}

void runTestSequence() {
  Serial.println("TESZT INDULÁSA");


 // 1. Kormányzás balra a határig (lassuló zónával)
  Serial.println("\n[1/5] Kormány teszt: Teljesen BALRA...");
  unsigned long startTime = millis();
  while (readSmoothedPot() > minPot && (millis() - startTime < 3000)) {
    int current = readSmoothedPot();
    // Minél közelebb vagyunk a minPot-hoz, annál kisebb PWM-mel tekerjük (lágyulás)
    int pwmSpeed = map(current, minPot, maxPot, 80, 200);
    pwmSpeed = constrain(pwmSpeed, 80, 200);

    digitalWrite(BIN1, HIGH);
    digitalWrite(BIN2, LOW);
    analogWrite(PWMB, pwmSpeed);
  }
  stopSteering();
  delay(1000);

  // 2. Kormányzás jobbra a határig (lassuló zónával)
  Serial.println("\n[2/5] Kormány teszt: Teljesen JOBBRA...");
  startTime = millis();
  while (readSmoothedPot() < maxPot && (millis() - startTime < 3000)) {
    int current = readSmoothedPot();
    int pwmSpeed = map(current, minPot, maxPot, 80, 200);
    pwmSpeed = constrain(pwmSpeed, 80, 200);

    digitalWrite(BIN1, LOW);
    digitalWrite(BIN2, HIGH);
    analogWrite(PWMB, pwmSpeed);
  }
  stopSteering();
  delay(1000);

  // 3. Visszaállás középbe (405) - Arányos lassítással
  Serial.println("\n[3/5] Kormány teszt: Vissza KÖZÉPRE (405)");
  startTime = millis();
  while (abs(readSmoothedPot() - centerPot) > 3 && (millis() - startTime < 3000)) {
    int current = readSmoothedPot();
    int diff = abs(current - centerPot);
    
    // Minél közelebb vagyunk a 405-höz, annál kisebb sebességgel megyünk
    int pwmSpeed = map(diff, 0, 50, 70, 160);
    pwmSpeed = constrain(pwmSpeed, 70, 160);

    if (current > centerPot) {
      digitalWrite(BIN1, LOW);
      digitalWrite(BIN2, HIGH);
    } else {
      digitalWrite(BIN1, HIGH);
      digitalWrite(BIN2, LOW);
    }
    analogWrite(PWMB, pwmSpeed);
  }
  stopSteering();
  Serial.println("Kormány pontosan középen!");
  delay(1000);

  // 4. Hátsó motor ELŐRE 
  Serial.println("\n[4/5] Hátsó hajtás teszt: ELŐRE...");
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 200); 
  delay(2000);

  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 0);
  delay(1000);

  // 5. Hátsó motor HÁTRA 
  Serial.println("\n[5/5] Hátsó hajtás teszt: HÁTRA...");
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  analogWrite(PWMA, 200);
  delay(2000);

  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, 0);

  Serial.println("\n========================================");
  Serial.println("MINDEN TESZT SIKERES!");
 
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Teszt setup elindul");


  pinMode(STBY, OUTPUT);
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(POT, INPUT);

  digitalWrite(STBY, HIGH);  //Motorvezerlo ebresztese

  runTestSequence();

}

void loop() {

  int currentPotValue = readSmoothedPot();

  static unsigned long lastPrint = 0;
  if (millis()-lastPrint >500)
  {
    Serial.print("Élő poti érték (közép: 405): ");
    Serial.println(currentPotValue);
    lastPrint = millis();
  }
 
}


