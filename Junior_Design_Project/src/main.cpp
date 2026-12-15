#include <Arduino.h>

#include "web.h"
#include "distance.h"
#include "battery.h"
#include "color_sense.h"
#include "battery.h"
#include "lane_follow.h"
#include "solo_demo_track.h"
#include "joint_demo_track.h"

//Note: Comment out all prints before running actual demos and test

void setup() {
  Serial.begin(115200);
  
  unsigned long serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 3000) {
    delay(10); // wait up to 3 s for serial monitor so startup prints aren't lost
  }
  Serial.println("Serial monitor connected");
  Serial.println("\n=== boot ===");

  //initializations for components
  motorSetup();
  init_color_sensor();
  irSensorSetup();
  battery_init();
}

void loop() {

// debug_color_print();
// delay(500);
  
// isolated test for lane follow
  // laneFollowUpdate();

  //code for solo demo tracking   
  updateLaneStateThing();


  //team demo code
  // jointDemoUpdate();
  // turntiny(LEFT);
  // check_low_battery();
  // delay(2000);
  // turntiny(RIGHT);
  // delay(2000);
}
