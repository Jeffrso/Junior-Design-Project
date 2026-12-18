#include "motor_driver.h"
#include "distance_sensor.h"
#include "color_sensor.h"

#define FORWARD 10 // motor 0 = M1
#define REVERSE 11 // motor 0
#define FORWARD_2 12 // motor 1 = M2
#define REVERSE_2 13 // motor 1

extern Colors targetColor;
const bool MOTOR_TEST_MODE = false;

const uint8_t LEFT_MOTOR = 0;
const uint8_t RIGHT_MOTOR = 1;

const int DRIVE_PWM = 90;
const int DEFAULT_TURN_PWM = 45;

// PWM is set up ONCE in motorSetup(). After that, ledcWrite() only changes duty cycle.
const uint32_t PWM_FREQ = 1000; // Hz (same as analogWrite default)
const uint8_t PWM_BITS = 8; // duty 0-255

// One PWM channel per motor pin
const uint8_t CH_FORWARD = 0;
const uint8_t CH_REVERSE = 1;
const uint8_t CH_FORWARD_2 = 2;
const uint8_t CH_REVERSE_2 = 3;


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
static void pwmSetup(uint8_t pin, uint8_t channel) {
    ledcSetup(channel, PWM_FREQ, PWM_BITS);
    ledcAttachPin(pin, channel);
    ledcWrite(channel, 0); // start stopped
}

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void motorSetup() {
    // pwmSetup(FORWARD, CH_FORWARD);
    // pwmSetup(REVERSE, CH_REVERSE);
    // pwmSetup(FORWARD_2, CH_FORWARD_2);
    // pwmSetup(REVERSE_2, CH_REVERSE_2);

    //test these later
    pinMode(FORWARD, OUTPUT);
    pinMode(REVERSE, OUTPUT);
    pinMode(FORWARD_2, OUTPUT);
    pinMode(REVERSE_2, OUTPUT);
}

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void drive_forward(uint8_t motor, int pwm) {
    if (motor == 0) {
        // ledcWrite(CH_REVERSE, 0);
        // ledcWrite(CH_FORWARD, pwm);
        digitalWrite(REVERSE, 0);
        analogWrite(FORWARD, pwm);
    } else {
        // ledcWrite(CH_REVERSE_2, 0);
        // ledcWrite(CH_FORWARD_2, pwm);

        digitalWrite(REVERSE_2, 0);
        analogWrite(FORWARD_2, pwm);
    }
}

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void drive_reverse(uint8_t motor, int pwm) {
    if (motor == 0) {
        // ledcWrite(CH_FORWARD, 0);
        // ledcWrite(CH_REVERSE, pwm);
          analogWrite(REVERSE, pwm);
        digitalWrite(FORWARD, 0);
    } else {
        // ledcWrite(CH_FORWARD_2, 0);
        // ledcWrite(CH_REVERSE_2, pwm);

        analogWrite(REVERSE_2, pwm);
        digitalWrite(FORWARD_2, 0);
    }
}

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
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


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void drive(int left, int right) {
    setMotor(LEFT_MOTOR, left);
    setMotor(RIGHT_MOTOR, right);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void drive_stop() {
    drive(0,0);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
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


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turn_until_no_wall(Directions dir){

    while(obstacleAhead()){
        if(dir == RIGHT){
            drive_forward(1, DRIVE_PWM);
            drive_reverse(0, DRIVE_PWM);
        } else {
            drive_forward(0, DRIVE_PWM);
            drive_reverse(1, DRIVE_PWM);
        }
        collisionUpdate();
    }

    turn_for_time(dir, 600, DEFAULT_TURN_PWM);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turn_until_color(Directions dir) {
    read_color();
        bool seen = (detected_colors[0] == targetColor) ||
            (detected_colors[1] == targetColor);

    while(!seen) {
         if(dir == RIGHT){
            drive_forward(1, DEFAULT_TURN_PWM);
            drive_reverse(0, DEFAULT_TURN_PWM);
            // drive(-DEFAULT_TURN_PWM, DEFAULT_TURN_PWM);
        } else {
            drive_forward(0, DEFAULT_TURN_PWM);
            drive_reverse(1, DEFAULT_TURN_PWM);
            // drive(DEFAULT_TURN_PWM, -DEFAULT_TURN_PWM);
        }
        read_color();

        seen = (detected_colors[0] == targetColor) ||
            (detected_colors[1] == targetColor);
    }
    drive(0,0);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turn180deg(Directions dir) {
    turn_for_time(dir, 2400, DEFAULT_TURN_PWM);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turn180butLess(Directions dir) {
    turn_for_time(dir, 2200, DEFAULT_TURN_PWM);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turn90deg(Directions dir) {
    turn_for_time(dir, 1370, DEFAULT_TURN_PWM);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turnOnYellow(Directions dir) {
    turn_for_time(dir, 900, DEFAULT_TURN_PWM);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void turnTinyAgain(Directions dir) {
    turn_for_time(dir, 1050, DEFAULT_TURN_PWM);
}
