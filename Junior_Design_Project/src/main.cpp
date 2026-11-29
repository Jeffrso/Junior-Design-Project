// #include <Adafruit_NeoPixel.h>
#include "web.h"
// #include "motor_driver.h"



void setup() {

  // delay(3000);
  webSocket_ini();
  
}

void loop() {
  char* myMessage = "BITBANGER123:go";
  // webSocket_send_message("BITBANGER123");
  webSocket_send_message(myMessage);
  String message = get_message();
  Serial.println("Finished sending now message is: ");
  Serial.println(message);

  delay(500);
}