#include <Arduino.h>
// #include "state_machine.h"
// #include "motion_states.h"
#include "web.h"
#include "distance.h"
#include "motor_driver.h"
// #include "distancedemo.h"
#include "battery.h"
#include "color_sense.h"
#include "battery.h"
#include "lane_follow.h"
// #include "team_states.h"
#include "solo_demo_track.h"
#include "joint_demo_track.h"

void setup() {
  Serial.begin(115200);
  unsigned long serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 3000) {
    delay(10); // wait up to 3 s for serial monitor so startup prints aren't lost
  }
  Serial.println("Serial monitor connected");
  Serial.println("\n=== boot ===");
  motorSetup();
  battery_init();
  init_color_sensor();
  irSensorSetup();
  battery_init();
  init_color_sensor();

  if (LANE_TEST_MODE || COLLISION_TEST_MODE || MOTOR_TEST_MODE) {
    return; // bench tests don't need WiFi
  }

  // if (PARTNER_MODE) {
  //   partnerSetup();
  // } else if (MOTION_MODE) {
  //   motionSetup(); // bot motions milestone (motion_states.cpp)
  // } else {
  //   stateMachineSetup(); // state machine milestone (state_machine.cpp)
  // }

  // if (!TEST_MODE) {
  //   webSocket_ini(); // test mode doesn't need WiFi
  // }
}

void loop() {

// debug_color_print();
// delay(500);
// int counter = 0;
// drive_forward(0, 60);
// drive_forward(1,60);
// while (counter <= 3) {
//   debug_color_print();
//   delay(500);
//   counter++;
// }

// counter = 0; 
// drive_reverse(0, 60);
// drive_reverse(1,60);
// while (counter <=3) {
//   debug_color_print();
//   delay(500);
//   counter++;
// }

    // laneFollowUpdate();
  updateLaneStateThing();
  // delay(1000);
  // delay(10000);
}
