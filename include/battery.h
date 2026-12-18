#pragma once
#include <Arduino.h>

void battery_init();
float get_battery_volt();
void check_low_battery();