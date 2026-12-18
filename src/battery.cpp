#include "battery.h"

#define R_BITS 12
#define MAX_VOLTS 3.3
#define BATTERY_IN 20 // subject to change (idk what current pins are)
#define LOW_BATTERY_PIN 40
#define GOOD_BATTERY_PIN 41
#define DEFAULT_SAMPLE 10

/*
 * name: average_read  
 * purpose: read in samples from a pin
 * arguments: Integer representing the pin being read from, an integer 
 *            indicating how many samples to read
 * returns: Average voltage at pin
 */
float average_read(uint8_t pin, uint8_t sample_size) {
      float sensor_val = 0;
      uint16_t raw_value = 0;
      float average_read = 0;

       for (int i = 0; i < sample_size; i++) {
          raw_value = analogRead(pin);
          sensor_val = (((float)raw_value / ((1 << R_BITS) - 1))) * (float)MAX_VOLTS;
          average_read += sensor_val;
          delayMicroseconds(100);
      }

      average_read = average_read / sample_size;
      if (average_read < 0) {
        return 0;
      } 

      return average_read;
}

/*
 * name: battery_init  
 * purpose: Initialize pins used for battery module
 * arguments: None
 * returns: None
 */
void battery_init() {
        pinMode(BATTERY_IN, INPUT);
        pinMode(LOW_BATTERY_PIN, OUTPUT);
        pinMode(GOOD_BATTERY_PIN, OUTPUT);
}

/*
 * name: get_battery_volt  
 * purpose: Scale the voltage read at the pin to account for votlage divide
 * arguments: None
 * returns: Actual battery voltage
 */
float get_battery_volt() {
        float battery_raw = average_read(BATTERY_IN, DEFAULT_SAMPLE);
        // Serial.println(battery_raw);
        return 2.77 * battery_raw;
}


/*
 * name: check_low_battery  
 * purpose: Flash LEDS to indicate if the battery needs to be replaced
 * arguments: None
 * returns: None
 */
void check_low_battery() {
        float curr_voltage = get_battery_volt();
        Serial.print("curr voltage: ");
        Serial.println(curr_voltage);
        if (curr_voltage < 7.7) {
                digitalWrite(LOW_BATTERY_PIN, HIGH);
                digitalWrite(GOOD_BATTERY_PIN, LOW);
        } else {
                digitalWrite(LOW_BATTERY_PIN, LOW);
                digitalWrite(GOOD_BATTERY_PIN, HIGH);
        }

        delay(1000);
        digitalWrite(LOW_BATTERY_PIN, LOW);
        digitalWrite(GOOD_BATTERY_PIN, LOW);
}