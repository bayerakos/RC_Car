#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include<Arduino.h>

void initMotors();
int readSmoothedPot();
void stopSteering();
void moveForward();
void moveBackward();
void stopDrive();
void steerDrive();
void steerLeft();
void steerRight();
void steerCenter();

#endif