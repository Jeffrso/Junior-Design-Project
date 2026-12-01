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
  // digitalWrite(LED_PINS[0][1], HIGH);
  // digitalWrite(LED_PINS[0][0], LOW);
  // digitalWrite(LED_PINS[0][2], LOW);

  while(1) {
    debug_color_print();
    delay(1000);
  }

  // delay(1000000);
}