#include <Arduino.h>
#include "distance_sensor.h"
#include "color_sensor.h"
#include "motor_driver.h"
#include "lane_follow.h"
#include "solo_demo_track.h"


// In the order the robot goes through:
typedef enum {
    STATE_INITIALIZE,       // 1
    STATE_IDLE,             // 2
    STATE_DRIVE_WALL_TURN,  // 3
    STATE_FIND_LANE,        // 4
    STATE_LANE_FOLLOW,      // 5
    STATE_RETURN_HOME       // 6
} RobotState;


RobotState currentState = STATE_INITIALIZE;
unsigned long stateStartMs = 0; 
Colors targetColor = RED_t;
bool bot1 = true;

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
static void determine_bot() {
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


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void startSelect() {
    if(bot1) {
        targetColor = RED_t;
    } else {
        targetColor = BLUE_t;
    }
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void startFinding(Colors color) {
    targetColor = color;
    setLaneColor(color);
    findLaneStart();               
    currentState = STATE_FIND_LANE;
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
unsigned long timeInState() {
    return millis() - stateStartMs;   // safe across millis() rollover
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
static void setFoward() {
    drive(DRIVE_PWM, DRIVE_PWM);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void soloDemoUpdate() {
    switch (currentState) {
        case STATE_INITIALIZE: 

            determine_bot();  
            startSelect();
            delay(1000);
            currentState = STATE_DRIVE_WALL_TURN;
            break;

        case STATE_IDLE:  
        //s
            drive_stop();
            Serial.println("STOP");
            break;

        case STATE_DRIVE_WALL_TURN: 

            setFoward();  

            if (collisionUpdate()) {
                drive_stop();
                delay(50);

                if (!bot1) {
                    turn180deg(RIGHT);
                } else {
                    turn180deg(LEFT);
                }
                startFinding(targetColor);

            }
            break;

        case STATE_FIND_LANE: 
       
            setFoward(); 
            if (findLaneUpdate()) {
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

            setFoward();
            if (collisionUpdate()) {
                Serial.println("Going to IDLE");
                currentState = STATE_IDLE;
            }
            break;

        default:                    
            break;
    }
}
