#include <Arduino.h>

#include "web.h"
#include "distance.h"
#include "battery.h"
#include "color_sense.h"
#include "battery.h"
#include "lane_follow.h"
#include "solo_demo_track.h"
#include "joint_demo_track.h"


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void init_robot() {
  motorSetup();
  init_color_sensor();
  irSensorSetup();
  battery_init();
}

void setup() {
  Serial.begin(115200);
  
  delay(3000); //give time to set up robot
  Serial.println("Serial monitor connected");
  Serial.println("\n=== boot ===");

  //initializations for components
  init_robot();
  check_low_battery();
}

void loop() {

  //code for solo demo tracking
  soloDemoUpdate();
  // drive(100, 0);
  // delay(5000);
  // drive(0, 0);
  // delay(5000);

  //team demo code
  // jointDemoUpdate();
}
