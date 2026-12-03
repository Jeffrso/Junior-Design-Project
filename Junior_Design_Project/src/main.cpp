#include "web.h"
#include "color_sense.h"



void setup() {
  Serial.begin(115200);
  init_color_sensor();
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
    debug_color_print();
    delay(1000);
  }
  delay(1000);

  // delay(1000000);
}