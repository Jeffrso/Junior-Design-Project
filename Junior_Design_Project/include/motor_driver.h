// Motor driver: 2 motors
#pragma once
#include <Arduino.h>

#define FORWARD 10 // motor 0 = M1
#define REVERSE 11 // motor 0
#define FORWARD_2 12 // motor 1 = M2
#define REVERSE_2 13 // motor 1

// true = motor bench test (no WiFi / no state machine, both motors forward at 200)
const bool MOTOR_TEST_MODE = false;

// Calibration Related Things
const uint8_t LEFT_MOTOR = 0; // SWAP IF TURNS GO WRONG WAY
const uint8_t RIGHT_MOTOR = 1;

// Motor mismatch: lower faster motor's trim until bot drives straight (keep both <= 1.0)
const float LEFT_TRIM = 1.00;
const float RIGHT_TRIM = 1.00;

const int DRIVE_PWM = 60; // forward/backward speed (0-255)
const int DEFAULT_TURN_PWM = 45;

//used for turning
typedef enum {
    LEFT,
    RIGHT
} Directions;


void motorSetup(); // call once in setup(): makes 4 motor pins outputs, motors stopped

// Both wheels at once: -255...255 each (+ is forward, - is backward, 0 = stop)
void drive(int left, int right);

// if motor is 0, then first motor runs
// if motor is 1, then second motor runs
void drive_forward(uint8_t motor, int pwm);
void drive_reverse(uint8_t motor, int pwm);
void drive_stop();
void turn_for_time(Directions dir, uint32_t time, int pwm);
void turn90deg(Directions dir);
void turn180deg(Directions dir);