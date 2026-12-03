// Lane following with 2 color sensors (Left, Right), both over a lane:
//   both see the lane -> go straight
//   only left sees it -> turn left (drifted right) until both see it again
//   only right sees it -> turn right (drifted left) until both see it again
//   neither sees it -> keep doing last move
#include <Arduino.h>
#include "lane_follow.h"
#include "motor_driver.h"
#include "color_sense.h"

extern Colors detected_colors[NUM_SENSORS]; // filled by read_color(): [0] Left, [1] Right
const char* colorName(Colors c); // defined in color_sense.cpp

const Colors LANE_COLOR = BLUE_t; // lane color to follow
const int STRAIGHT_PWM = 120; // both wheels when going straight (0-255)
const int TURN_PWM = 120; // outer wheel while turning (inner wheel stops)

static bool running = false;

void laneFollowStart() {
    init_color_sensor(); // color sensor LED pins as outputs
    running = true;
    Serial.printf("following the %s lane\n", colorName(LANE_COLOR));
}

void laneFollowStop() {
    running = false;
    drive(0, 0);
    Serial.println("lane follow stopped");
}

bool laneFollowUpdate() {
    if (!running) {
        return false;
    }

    read_color();
    bool left = (detected_colors[0] == LANE_COLOR);
    bool right = (detected_colors[1] == LANE_COLOR);

    const char* move = "keep last move";
    if (left && right) {
        drive(STRAIGHT_PWM, STRAIGHT_PWM);
        move = "straight";
    } else if (left) {
        drive(0, TURN_PWM);
        move = "turn LEFT";
    } else if (right) {
        drive(TURN_PWM, 0);
        move = "turn RIGHT";
    }

    Serial.printf("L %-6s R %-6s -> %s\n",
                  colorName(detected_colors[0]), colorName(detected_colors[1]), move);
    return true;
}

// LANE_TEST_MODE: Enter toggles start / stop
void laneTestLoop() {
    while (Serial.available()) {
        if (Serial.read() == '\n') {
            if (running) laneFollowStop();
            else laneFollowStart();
        }
    }
    laneFollowUpdate();
}
