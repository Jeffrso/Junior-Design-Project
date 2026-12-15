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
void init_robot() {
  motorSetup();
  init_color_sensor();
  irSensorSetup();
  battery_init();
}

void setup() {
  Serial.begin(115200);
  
  delay(3000);
  Serial.println("Serial monitor connected");
  Serial.println("\n=== boot ===");

  //initializations for components
  init_robot();
}

void loop() {

  // debug_color_print();
  // delay(500);
  
  //isolated test for lane follow
  // laneFollowUpdate();

  //code for solo demo tracking   
  updateLaneStateThing();


  //team demo code
  // jointDemoUpdate();
}
