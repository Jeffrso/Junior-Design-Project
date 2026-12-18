// 2 color sensors (Left, Right)
#pragma once
#include "motor_driver.h"
#include "distance_sensor.h"
#include "color_sensor.h"

void laneFollowStart(); // start following lane
void laneFollowStop(); // stop motors
void laneFollowUpdate(); // call every loop(): returns false when not running
bool findLaneUpdate();
void findLaneStart();


