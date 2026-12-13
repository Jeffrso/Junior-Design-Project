// Lane following: 2 color sensors (Left, Right)
#pragma once
#include "motor_driver.h"
#include "distance.h"
// #include "color_sense.h"
// true = lane following bench test (no WiFi). In Serial Monitor, Enter = start / stop.
const bool LANE_TEST_MODE = true;

void laneFollowStart(); // start following lane (color = LANE_COLOR in lane_follow.cpp)
void laneFollowStop(); // stop motors
bool laneFollowUpdate(); // call every loop(): returns false when not running
void laneTestLoop(); // used when LANE_TEST_MODE is true
bool findLaneUpdate();
void findLaneStart();
// void setLaneColor(Colors c);

