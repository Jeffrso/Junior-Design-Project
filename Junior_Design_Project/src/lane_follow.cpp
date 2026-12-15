// Lane following with 2 color sensors (Left, Right), both over a lane:
//   both see the lane -> go straight
//   only left sees it -> turn left (drifted right) until both see it again
//   only right sees it -> turn right (drifted left) until both see it again
//   neither sees it -> keep doing last move
#include <Arduino.h>
#include "lane_follow.h"
#include "color_sense.h"



extern Colors detected_colors[NUM_SENSORS]; // colors detected by read_color()

Colors LANE_COLOR = YELLOW_t; // lane color to follow
const int STRAIGHT_PWM = 50; // both wheels when going straight (0-255)
const int TURN_PWM = 45; // outer wheel while turning (inner wheel stops)

static bool running = false;
static int findHits = 0;
static int find_threshold = 2;

void setLaneColor(Colors c) { 
    LANE_COLOR = c; 
}

void laneFollowStart() {
    // init_color_sensor(); // color sensor LED pins as outputs
    running = true;
    // Serial.printf("following the %s lane\n", colorName(LANE_COLOR));
}

void laneFollowStop() {
    running = false;
    drive(0, 0);
    // Serial.println("lane follow stopped");
}

bool laneFollowUpdate() {
    // if (!running) {
    //     return false;
    // }

    if (collisionUpdate()) { // true while something is too close
        drive(0, 0);
        // Serial.println("obstacle: waiting");
        return true; // still running: resumes once it clears
    }
    
    read_color();
    bool left = (detected_colors[0] == LANE_COLOR);
    bool right = (detected_colors[1] == LANE_COLOR);

    const char* move = "keep last move";
    if (left && right) {
        drive(STRAIGHT_PWM, STRAIGHT_PWM);
        move = "straight";
    } else if (left) {
        drive(TURN_PWM, 0);
        move = "turn LEFT";
    } else if (right) {
        drive(0, TURN_PWM);
        move = "turn RIGHT";
    }

    // Serial.printf("L %-6s R %-6s -> %s\n",
    //        colorName(detected_colors[0]), colorName(detected_colors[1]), move);
    // debug_color_print();
    // drive(0,0);
    return true;
}

// For finding the lane:

void findLaneStart() {
    // init_color_sensor();
    findHits = 0;
    running = false;           // make sure lane follow isn't also on
    // Serial.printf("searching for the %s lane\n", colorName(LANE_COLOR));
}

// true once the lane is found.
bool findLaneUpdate() {
    // if (collisionUpdate()) {   
    //     drive(0, 0);  // maybe modify so it like goes backwards and can get unstick
    //     return false;
    // }

    read_color();
    bool seen = (detected_colors[0] == LANE_COLOR) &&
                (detected_colors[1] == LANE_COLOR);

    findHits = seen ? findHits + 1 : 0;

    // currently have this at 4 but should probs be way higher to account for randomness
    if (findHits >= find_threshold) {
        drive(0, 0);
        // Serial.println("lane found");
        return true;
    }

    drive(STRAIGHT_PWM, STRAIGHT_PWM);
    return false;
}



// LANE_TEST_MODE: Enter toggles start / stop
void laneTestLoop() {
    // while (Serial.available()) {
    //     if (Serial.read() == '\n') {
    //         if (running) {
    //             laneFollowStop();
    //         }
    //         else {
    //             laneFollowStart();
    //         }
    //     }
    // }
    laneFollowUpdate();
}
