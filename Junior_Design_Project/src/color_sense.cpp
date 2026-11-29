#include "color_sense.h"

const float RED_CAL[3] = {0.11, .15, 0.03};
const float BLUE_CAL[3] = {0.09, 1.21, 0.31};
const float YELLOW_CAL[3] = {0.4,1.54, 0.11};
const float BLACK_CAL[3] =  {0.05, .21, .03};
float brightness_offset = 0;

//debugging variable
float d_v_values[3] = {0};

//copied from old code, used as reference
// const float CAL[4][3] = { 
//         {0.11, .15, 0.03}, // red
//         {0.09, 1.21, 0.31}, // blue
//         {0.4,1.54, 0.11}, // yellow
//         {0.05, .21, .03}  // black
// };


void init_color_sensor() {
        //LEDs for sensor
        for (int s = 0; s < 2; s++) {
                for (int c = 0; c < 3; c++) {
                        pinMode(LED_PINS[s][c], OUTPUT);
                        digitalWrite(LED_PINS[s][c], LOW);
                }
        }
        //init sensors to input
        for (int c = 0; c < 2; c++) {
                pinMode(COLOR_PINS[c], INPUT);
        }
}

// calculate squared distance between two points
float distance_squared(float *read_value, const float *ref_value) {
        float distance = 0;

        for (int i = 0; i < 3; i++) {
                float difference = (ref_value[i] - read_value[i]);
                distance += difference * difference;
        }

        return distance;
}


//reads multiple samples from ADC and averages them
float average_color_read(uint8_t pin, uint8_t sample_size) {
      float sensor_val = 0;
      uint16_t raw_value = 0;
      float average_read = 0;

       for (int i = 0; i < sample_size; i++) {
          raw_value = analogRead(pin);
          sensor_val = ((float)raw_value / ((1 << R_BITS) - 1)) * (float)MAX_VOLTS;
          average_read += sensor_val;
          delay(1);
      }

      average_read = average_read / sample_size;
      if (average_read < 0) {
        return 0;
      } 

      return average_read;
}

//Read ambient lighting
void calibrate_color_sensor(uint8_t pin) {
      brightness_offset = average_color_read(pin, DEFAULT_SAMPLE);
}


//return the color that the sensor read
Colors read_color(uint8_t sensor_pin, const uint8_t *rby_pins) {

        float voltage_values[3] = {0};
        for (int i = 0; i < 3; i++) {
                digitalWrite(rby_pins[i], HIGH);
                voltage_values[i] = average_color_read(sensor_pin, DEFAULT_SAMPLE) - brightness_offset;
                d_v_values[i] = voltage_values[i]; 
                digitalWrite(rby_pins[i], LOW);
                delay(DEFAULT_LED_MS);
        }
      

        float dr = distance_squared(voltage_values, RED_CAL);
        float db = distance_squared(voltage_values, BLUE_CAL);
        float dy = distance_squared(voltage_values, YELLOW_CAL);
        float dd = distance_squared(voltage_values, BLACK_CAL);

        float min_distance = min(dy, min(dd, min(dr, db)));

        if (dr == min_distance) return RED_t;
        else if (db == min_distance) return BLUE_t;
        else if (dy == min_distance) return YELLOW_t;
        else return BLACK_t;
}


//convert colors to strings for debug prints
const char* colorName(Colors c) {
    switch (c) {
        case RED_t: return "red";
        case BLUE_t: return "blue";
        case YELLOW_t: return "yellow";
        case BLACK_t: return "black";
        default: return "none";
    }
}


//print sensor values for debugging purposes
void debug_color_print() {
        Colors left_read = read_color(COLOR_PINS[0], LED_PINS[0]);
        Serial.printf("LEFT Voltages: R: %f G: %f B: %f\n", d_v_values[0], d_v_values[1], d_v_values[2]);
        Colors right_read = read_color(COLOR_PINS[1], LED_PINS[1]);
        Serial.printf("RIGHT Voltages: R: %f G: %f B: %f\n\n", d_v_values[0], d_v_values[1], d_v_values[2]);

        Serial.printf("LEFT: %s | RIGHT: %s \n\n", colorName(left_read), colorName(right_read));

}