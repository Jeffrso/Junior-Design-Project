#include "web.h"
#include "color_sense.h"
#include "motor_driver.h"
#include "distance.h"


void setup() {
  Serial.begin(115200);
  init_color_sensor();
  irSensorSetup();
  motorSetup();
  // delay(3000);
  
}


void loop() {
  Serial.println("Start main\n");
  // calibrate_color_sensor(COLOR_PINS[1]);
  // digitalWrite(LED_PINS[1][1], LOW);
  // digitalWrite(LED_PINS[1][0], HIGH);
  // digitalWrite(LED_PINS[1][2], LOW);
  // float res = average_color_read(9, 10);
  // Serial.printf("Read %f\n", res);

  while(1) {
   // Simple driving
    drive(255, 255);
    // debug_color_print();
    if (collisionUpdate()) {
      drive(0,0);
    }
      // collisionTestLoop();
    // delay(1000);
    // drive(0,0);
    delay(10);

  }
  delay(1000);

  // delay(1000000);
}