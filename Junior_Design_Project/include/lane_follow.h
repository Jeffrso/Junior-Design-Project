// 2 color sensors (Left, Right)
#pragma once
#include "motor_driver.h"
#include "distance.h"
#include "color_sense.h"

void laneFollowStart(); // start following lane
void laneFollowStop(); // stop motors
void laneFollowUpdate(); // call every loop(): returns false when not running
bool findLaneUpdate();
void findLaneStart();


