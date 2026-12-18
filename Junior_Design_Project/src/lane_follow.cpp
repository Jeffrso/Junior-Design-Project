#include "lane_follow.h"

extern Colors targetColor;
Colors LANE_COLOR = YELLOW_t; // lane color to follow
const int TURN_PWM = DRIVE_PWM - 30; // outer wheel while turning (inner wheel stops)

static bool running = false;
static int findHits = 0;
static int find_threshold = 2;

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void setLaneColor(Colors c) { 
    LANE_COLOR = c; 
}

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void laneFollowStart() {
    running = true;
}

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void laneFollowStop() {
    running = false;
    drive(0, 0);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void laneFollowUpdate() {

    if (collisionUpdate()) { // true while something is too close
        drive(0, 0);
    }
    
    read_color();
    bool left = (detected_colors[0] == LANE_COLOR);
    bool right = (detected_colors[1] == LANE_COLOR);


    if (left && right) {
        drive(DRIVE_PWM, DRIVE_PWM);
    } else if (left) {
        drive(TURN_PWM, 0);
    } else if (right) {
        drive(0, TURN_PWM);
    }

}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void findLaneStart() {
    findHits = 0;
    running = false;           // make sure lane follow isn't also on
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
// true once the lane is found.
bool findLaneUpdate() {

    read_color();
    bool seen = false;
    
    if (LANE_COLOR == BLACK_t) {
        seen = (detected_colors[0] != targetColor) &&
                (detected_colors[1] != targetColor);
    } else {
        seen = (detected_colors[0] == LANE_COLOR) &&
                (detected_colors[1] == LANE_COLOR);
    }
 

    findHits = seen ? findHits + 1 : 0;

    if (findHits >= find_threshold) {
        drive(0, 0);
        return true;
    }

    drive(DRIVE_PWM, DRIVE_PWM);
    return false;
}
