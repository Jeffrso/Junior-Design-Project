#include "motor_driver.h"
// #include "distance.h"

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

// PWM is set up ONCE in motorSetup(). After that, ledcWrite() only changes duty cycle.
const uint32_t PWM_FREQ = 1000; // Hz (same as analogWrite default)
const uint8_t PWM_BITS = 8; // duty 0-255

// One PWM channel per motor pin
const uint8_t CH_FORWARD = 0;
const uint8_t CH_REVERSE = 1;
const uint8_t CH_FORWARD_2 = 2;
const uint8_t CH_REVERSE_2 = 3;

static void pwmSetup(uint8_t pin, uint8_t channel) {
    ledcSetup(channel, PWM_FREQ, PWM_BITS);
    ledcAttachPin(pin, channel);
    ledcWrite(channel, 0); // start stopped
}

void motorSetup() {
    pwmSetup(FORWARD, CH_FORWARD);
    pwmSetup(REVERSE, CH_REVERSE);
    pwmSetup(FORWARD_2, CH_FORWARD_2);
    pwmSetup(REVERSE_2, CH_REVERSE_2);
}

// No delay: drive() sets both motors back to back so they start and stop together
void drive_forward(uint8_t motor, int pwm) {
    if (motor == 0) {
        ledcWrite(CH_REVERSE, 0);
        ledcWrite(CH_FORWARD, pwm);
    } else {
        ledcWrite(CH_REVERSE_2, 0);
        ledcWrite(CH_FORWARD_2, pwm);
    }
}

void drive_reverse(uint8_t motor, int pwm) {
    if (motor == 0) {
        ledcWrite(CH_FORWARD, 0);
        ledcWrite(CH_REVERSE, pwm);
    } else {
        ledcWrite(CH_FORWARD_2, 0);
        ledcWrite(CH_REVERSE_2, pwm);
    }
}

// One motor: + is forward, - is backward, 0 is stopped
// Both pins low = L293D brakes the motor
static void setMotor(uint8_t motor, int pwm) {
    pwm = constrain(pwm, -255, 255);
    if (pwm >= 0) {
        drive_forward(motor, pwm);
    } else {
        drive_reverse(motor, -pwm);
    }
}

void drive(int left, int right) {
    setMotor(LEFT_MOTOR, (int)(left * LEFT_TRIM));
    setMotor(RIGHT_MOTOR, (int)(right * RIGHT_TRIM));
}

void drive_stop() {
    drive(0,0);
}


void turn_for_time(Directions dir, uint32_t time, int pwm) {

    if (dir == LEFT) {
        drive_reverse(RIGHT_MOTOR, pwm);
        drive_forward(LEFT_MOTOR, pwm);
    } else {
        drive_reverse(LEFT_MOTOR, pwm);
        drive_forward(RIGHT_MOTOR, pwm);
    }

    delay(time);
    drive_stop();
}

void turn_until_no_wall(){
    // bool turned = false;
    collisionUpdate();
    while(obstacleAhead()){
        drive_forward(1, DRIVE_PWM);
        drive_reverse(0, DRIVE_PWM);
      
        collisionTestLoop();
        // turned = true;
    }
    turn_for_time(RIGHT, 700, DEFAULT_TURN_PWM);
}


void turn180deg(Directions dir) {
    turn_for_time(dir, 2400, DEFAULT_TURN_PWM);
}


void turn90deg(Directions dir) {
    turn_for_time(dir, 1300, DEFAULT_TURN_PWM);
}