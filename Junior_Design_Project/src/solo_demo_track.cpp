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


RobotState currentState = STATE_INITIALIZE;
unsigned long stateStartMs = 0; // when we entered current stateobotState currentStat
Colors targetColor = RED_t;
bool bot1 = true;


void determine_bot() {
    pinMode(46, INPUT);
    pinMode(47, OUTPUT);
    pinMode(48, OUTPUT);

    digitalWrite(47, HIGH);
    digitalWrite(48, LOW);
    delay(500);
    if (digitalRead(46) == HIGH) {
        bot1 = true;
    } else {
        bot1 = false;
    }
}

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


static void setFoward(int pwm) {
    drive(pwm, pwm);
}


void updateLaneStateThing() {
    // debug_color_print();
    switch (currentState) {
        case STATE_INITIALIZE: 
        determine_bot();  
        startSelect();
        delay(1000);
        currentState = STATE_DRIVE_WALL_TURN;

        break;
        case STATE_IDLE:    
        drive_stop();
        
        break;

        case STATE_DRIVE_WALL_TURN: 
            // Serial.println("State: Drive wall turn"); 
            // drive straight into obstacle and then stop
            setFoward(DRIVE_PWM);  

            if (collisionUpdate()) {
                drive_stop();
                delay(50);
                // new funcs
                if (!bot1) {
                    turn180deg(RIGHT);
                } else {
                    turn180deg(LEFT);
                }
                // this is new for target color
                startFinding(targetColor);

            }
        
        break;

        case STATE_FIND_LANE: 
       
            setFoward(DRIVE_PWM); 
            if (findLaneUpdate()) {
                // maybe we should turn a little here too just to start off straight on lane
                    // runs once
                setLaneColor(BLACK_t);
                while (!findLaneUpdate());
                setLaneColor(targetColor);
                if(!bot1) {
                    turn_until_color(LEFT);
                } else {
                    turn_until_color(RIGHT);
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
                        if(!bot1) {
                            turn_until_no_wall(LEFT);
                        } else {
                            turn_until_no_wall(RIGHT);
                        }
                        startFinding(YELLOW_t);
                    } else {
                        if(!bot1) {
                            turn_until_no_wall(LEFT);
                        } else {
                            turn_until_no_wall(RIGHT);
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


        
            // Serial.println("Go home");
            setFoward(DRIVE_PWM);
            if (collisionUpdate()) {
                currentState = STATE_IDLE;
            }
        
        break;
        default:                    
        break;
    }
}
