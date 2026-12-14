#include "distance.h"
#include <Arduino.h>
#include "motor_driver.h"
#include "color_sense.h"
#include "lane_follow.h"
#include "solo_demo_track.h"


// In the order the robot goes through:
typedef enum {
    STATE_INITIALIZE,       // 1
    STATE_IDLE,             // 2
    STATE_DRIVE_WALL_TURN,  // 3
    STATE_FIND_LANE,        // 4
    STATE_LANE_FOLLOW,      // 5
    STATE_RETURN_HOME      // 6
} RobotState;

typedef enum {
    LEFT,
    RIGHT
} Directions;

RobotState currentState = STATE_INITIALIZE;
const int STRAIGHT_PWM = 50;
unsigned long stateStartMs = 0; // when we entered current stateobotState currentStat
Colors targetColor = RED_t;
bool bot1 = true;

void startSelect() {
    if(bot1) {
        targetColor = RED_t;
    } else {
        targetColor = BLUE_t;
    }
}

void startFinding(Colors color) {
    targetColor = color;
    setLaneColor(color);
    findLaneStart();               
    currentState = STATE_FIND_LANE;
}

unsigned long timeInState() {
    return millis() - stateStartMs;   // safe across millis() rollover
}

// from distance demo
static void setStop() {
    drive_forward(0, 0);
    drive_forward(1, 0);
}

static void setFoward(int pwm) {
    drive_forward(0, pwm);
    drive_forward(1, pwm);
}

static void turn180deg(Directions dir) {
    if (dir == LEFT) {
        drive_reverse(1,50);
        drive_forward(0,50);
    } else {
        drive_reverse(0,50);
        drive_forward(1,50);
    }

    delay(2300);
    setStop();
}

static void turntiny(Directions dir) {
    if (dir == LEFT) {
        drive_reverse(1,50);
        drive_forward(0,50);
    } else {
        drive_reverse(0,50);
        drive_forward(1,50);
    }
    delay(1300);
    setStop();
}

static void turn90deg(Directions dir) {
    if (dir == LEFT) {
        drive_forward(0, 60); // both motors forward
        drive_forward(1, 0);
    } else {
        drive_forward(1, 60); // both motors forward
        drive_forward(0, 0);
    }

    delay(1900);
    setStop();
}

void updateLaneStateThing() {
    // debug_color_print();
    switch (currentState) {
        case STATE_INITIALIZE:   
        startSelect();
        delay(3000);
        // whatever we need for setup stuff should happen here
        currentState = STATE_DRIVE_WALL_TURN;

        break;
        case STATE_IDLE:    
        setStop();
        
        break;

        case STATE_DRIVE_WALL_TURN: 
            Serial.println("State: Drive wall turn"); 
            // drive straight into obstacle and then stop
            setFoward(60);  

            if (collisionUpdate()) {
                setStop();
                delay(50);
                // new funcs
                if (bot1) {
                    turn180deg(RIGHT);
                } else {
                    turn180deg(LEFT);
                }
                // this is new for target color
                startFinding(targetColor);

            }
        
        break;

        case STATE_FIND_LANE: 
       
            setFoward(STRAIGHT_PWM); 
            if (findLaneUpdate()) {
                // maybe we should turn a little here too just to start off straight on lane
                    // runs once
                setLaneColor(BLACK_t);
                while (!findLaneUpdate());
                setLaneColor(targetColor);
                if(bot1) {
                    turntiny(LEFT);
                } else {
                    turntiny(RIGHT);
                }
                currentState = STATE_LANE_FOLLOW;
            
            }
        break;
        
        case STATE_LANE_FOLLOW: 
            
            laneFollowStart();

            if (collisionUpdate()) {
                laneFollowStop();
                    // idk turn here or wiggle smthn?????????
                    if (targetColor != YELLOW_t) {
                        if(bot1) {
                            turn90deg(LEFT);
                        } else {
                            turn90deg(RIGHT);
                        }
                        startFinding(YELLOW_t);
                    } else {
                        if(bot1) {
                            turn90deg(LEFT);
                        } else {
                            turn90deg(RIGHT);
                        }
                        currentState = STATE_RETURN_HOME;
                    }
                } else {
                    laneFollowUpdate();
                }

        break;

        case STATE_RETURN_HOME:   
        // 90 degre turn but also idk how to like fix if we ended at an 
        // angle we would need a diff turn amount????
        // maybe we can turn until there is no more object


        
            Serial.println("Go home");
            setFoward(STRAIGHT_PWM);
            if (collisionUpdate()) {
                currentState = STATE_IDLE;
            }
        
        break;
        default:                    
        break;
    }
}
