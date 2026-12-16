#include <Arduino.h>
// #include "state_machine.h"
// #include "motion_states.h"
#include "web.h"
#include "distance.h"
#include "motor_driver.h"
// #include "distancedemo.h"
#include "battery.h"
#include "color_sense.h"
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
  // colorSetup(); // color sensor LEDs off before IR baseline is taken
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
  
//  check_low_battery();
//  delay(1000);
  // if (JOINT_MODE) {
    jointDemoUpdate();
  //   return;
  // }
  // updateLaneStateThing();
// debug_color_print();
// delay(1000);
  // Serial.println("Right before running laneTestLoop");
  // if (LANE_TEST_MODE) {
  //   // Serial.println("Running laneTestLoop");
    // laneTestLoop(); // Enter = start/stop
  //   return;
  // }
  // if (STATE_TEST_MODE) {
  //   updateState();
  //   collisionTestLoop(); // Runs entire state machine loop (reads sensor + runs motors)
  //   return;
  // }
  // if (COLLISION_TEST_MODE) {
  //   collisionTestLoop(); // prints sensor data
  //   return;
  // } 
  // debug_color_print();
  // if (MOTOR_TEST_MODE) {
  //   drive_forward(0, 0); // both motors forward
  //   drive_forward(1, 60);
  //   delay(3800);
  //   drive_forward(0, 0); // both motors forward
  //   drive_forward(1, 0);
  //   // return;
  // }
  // delay(1000);
  // laneTestLoop();
  // if (!TEST_MODE) {
  //   webSocket_loop(); // check for new pings from server
  // }
  // Serial.println("collision update?");
  // collisionUpdate(); // keep obstacle decision up to date (obstacleAhead())
  // if (PARTNER_MODE) {
  //   partnerUpdate();
  // } else if (MOTION_MODE) {
  //   motionUpdate(); // Enter = next motion, websocket MOVE command = jump to that motion
  // } else {
  //   stateMachineUpdate(); // Enter = next state, websocket STATE command = jump to that state
  // }
}
