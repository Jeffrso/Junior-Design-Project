#include "color_sense.h"

// const float RED_CAL[NUM_COLORS] = {0.11, .15, 0.03};
// const float BLUE_CAL[NUM_COLORS] = {0.09, 1.21, 0.31};
// const float YELLOW_CAL[NUM_COLORS] = {0.4,1.54, 0.11};
// const float BLACK_CAL[NUM_COLORS] =  {0.05, .21, .03};

const float CAL[2][4][3] = {
  { // LEFT
    {0.0826, 0.0539, 0.1401}, // red
    {0.0385, 0.2411, 0.5081}, // blue
    {0.2264, 0.4255, 0.2731}, // yellow
    {0.0245, 0.0501, 0.1344}  // black
  },
  { // RIGHT
    {0.1438, 0.1110, 0.2358}, // red
    {0.0681, 0.4057, 0.8015}, // blue
    {0.3910, 0.7710, 0.4812}, // yellow
    {0.0387, 0.0956, 0.2179}  // black
  }
};

Colors detected_colors[NUM_SENSORS] = {NONE_t, NONE_t};
float brightness_offset[NUM_SENSORS] = {0};
//debugging variable
float d_v_values[NUM_SENSORS][NUM_COLORS] = {{0}, {0}};
 
//copied from old code, used as reference
// const float CAL[4][3] = { 
//         {0.11, .15, 0.03}, // red
//         {0.09, 1.21, 0.31}, // blue
//         {0.4,1.54, 0.11}, // yellow
//         {0.05, .21, .03}  // black
// };


Colors check_red(float red_voltage, uint8_t sensor_num) {
        float dr = CAL[sensor_num][0][0] - red_voltage; // distance from red component
        float db = CAL[sensor_num][3][0] - red_voltage; // distance from black component

        float min_distance = min(dr, db);

        if (min_distance == dr) {
                return RED_t;
        } else return BLACK_t;
}

void init_color_sensor() {
        //LEDs for sensor
        for (int s = 0; s < NUM_SENSORS; s++) {
                for (int c = 0; c < NUM_COLORS; c++) {
                        pinMode(LED_PINS[s][c], OUTPUT);
                        digitalWrite(LED_PINS[s][c], LOW);
                }
        }
        //init sensors to input
        for (int s = 0; s < NUM_SENSORS; s++) {
                pinMode(COLOR_PINS[s], INPUT);
        }

        // set the values of the ambient light for each sensor
        // calibrate_color_sensor(COLOR_PINS[0], 0);
        // calibrate_color_sensor(COLOR_PINS[1], 1);
}


// calculate squared distance between two points
float distance_squared(float *read_value, const float *ref_value) {
        float distance = 0;

        for (int i = 0; i < NUM_COLORS; i++) {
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
          raw_value = analogReadMilliVolts(pin);
          sensor_val = raw_value / 1000.0; 
        //   ((float)raw_value / ((1 << R_BITS) - 1)) * (float)MAX_VOLTS;
        //   Serial.printf("Pin %d, Sensor reads: %d\n", pin,raw_value);
          average_read += sensor_val;
          delay(1);
      }

      average_read = average_read / sample_size;
//       Serial.printf("pin: %d, average %f\n", pin, average_read);
      return average_read;
}

//Read ambient lighting
void calibrate_color_sensor(uint8_t pin, uint8_t sensor_num) {
      brightness_offset[sensor_num] = average_color_read(pin, DEFAULT_SAMPLE);
}

//sensor is 0 for left and 1 for right
Colors find_color_helper(float *read_values, uint8_t sensor) {
        Colors seen_color = NONE_t;

        float dr = distance_squared(read_values, CAL[sensor][0]);
        float db = distance_squared(read_values, CAL[sensor][1]);
        float dy = distance_squared(read_values, CAL[sensor][2]);
        float dd = distance_squared(read_values, CAL[sensor][3]);

        // Serial.printf("%f %f %f %f\n", dr, db, dy, dd);

        float min_distance = min(dy, min(dd, min(dr, db)));

        if (min_distance >= THRESHOLD) seen_color = NONE_t;
        else if (dr == min_distance) seen_color = RED_t;
        else if (db == min_distance) seen_color = BLUE_t;
        else if (dy == min_distance) seen_color = YELLOW_t;
        else if (dd == min_distance) seen_color = BLACK_t;

        if (seen_color == BLACK_t || seen_color == RED_t) {
                seen_color = check_red(read_values[0], sensor);
        }

        return seen_color;
}


//return the color that the sensor read
void read_color() {

        float voltage_values[NUM_SENSORS][NUM_COLORS] = {{0}, {0}};

        for (int c = 0; c < NUM_COLORS; c++) {

                for (int s = 0; s < NUM_SENSORS; s++) {
                        digitalWrite(LED_PINS[s][c], HIGH);
                        // delay(DEFAULT_LED_MS);
                        voltage_values[s][c] = average_color_read(COLOR_PINS[s], DEFAULT_SAMPLE) - brightness_offset[s];
                        d_v_values[s][c] = voltage_values[s][c]; 
                        // delay(DEFAULT_LED_MS - DEFAULT_SAMPLE); // For some reason causes readings to be 0?
                        digitalWrite(LED_PINS[s][c], LOW);
                        delay(DEFAULT_LED_MS); // For some reason causes readings to be 0?
                }

        }
        
        detected_colors[0] = find_color_helper(voltage_values[0], 0);
        detected_colors[1] = find_color_helper(voltage_values[1], 1);
    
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
        Serial.printf("%f %f\n", brightness_offset[0], brightness_offset[1]);
        read_color();
        Serial.printf("LEFT Voltages: R: %f G: %f B: %f\n", d_v_values[0][0], d_v_values[0][1], d_v_values[0][2]);
        Serial.printf("RIGHT Voltages: R: %f G: %f B: %f\n\n", d_v_values[1][0], d_v_values[1][1], d_v_values[1][2]);

        Serial.printf("LEFT: %s | RIGHT: %s \n\n", colorName(detected_colors[0]), colorName(detected_colors[1]));

}
