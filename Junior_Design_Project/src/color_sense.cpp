#include "color_sense.h"

const uint8_t COLOR_PINS[2] = {7, 9}; // COLOR_SENSE_1, _2, _3 (ADC1 pins: still work with WiFi on)
const uint8_t LED_PINS[2][3] = { // each sensor's own RGB LED: {red, green, blue}
    {16, 14, 15},// LED1 (RGB1)
    {38, 1, 2} // LED3 (RGB3)
};

Colors detected_colors[NUM_SENSORS] = {NONE_t, NONE_t};
float brightness_offset[NUM_SENSORS] = {0};

//debugging variable
float d_v_values[NUM_SENSORS][NUM_COLORS] = {{0}, {0}};

Colors determine_color(float rv, float gv, float bv, uint8_t sensor) {

        // too little signal for anything to mean anything (black/red G is >= 0.45)
        if (gv < 0.2) {
                return BLACK_t;
        }
        float r = rv / gv;
        float b = bv / gv;

        if (sensor == 0) {
                // LEFT, order matters: yellow first, then blue, then red, else black

                // yellow: G 2.07-2.56 (blue 1.24, black/red <= 0.53), R/G 0.42-0.47
                // B is deliberately not used, since it is the channel that spikes
                if (gv > 1.65 && r >= 0.35 && r <= 0.61) {
                        return YELLOW_t;
                }
                // blue: G ~1.24, B/G ~0.60 (others <= 0.27), R/G ~0.16 (black 0.28)
                if (gv >= 0.89 && gv <= 1.65 && b >= 0.43 && r <= 0.22) {
                        return BLUE_t;
                }
                // red: G ~0.53, R/G ~0.75 (black 0.28), B/G ~0.27 (blue 0.60)
                if (gv < 0.89 && r >= 0.51 && b < 0.35) {
                        return RED_t;
                }
                return BLACK_t;
        } else {
                // RIGHT, same order

                // yellow: G 1.44-1.91 (blue 0.88, black/red <= 0.47), R/G 0.38-0.44
                if (gv > 1.16 && r >= 0.31 && r <= 0.49) {
                        return YELLOW_t;
                }
                // blue: G ~0.88, B/G ~0.54 (others <= 0.21), R/G ~0.16 (black 0.23)
                if (gv >= 0.67 && gv <= 1.16 && b >= 0.38 && r <= 0.20) {
                        return BLUE_t;
                }
                // red: G ~0.47, R/G ~0.55 (black 0.23), B/G ~0.21 (blue 0.54)
                if (gv < 0.67 && r >= 0.39 && b < 0.30) {
                        return RED_t;
                }
                return BLACK_t;
        }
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
        calibrate_color_sensor(COLOR_PINS[0], 0);
        calibrate_color_sensor(COLOR_PINS[1], 1);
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

//sensor is 0 for left and 1 for right (Distance code has be deprecated)
Colors find_color_helper(float *read_values, uint8_t sensor) {
        return determine_color(read_values[0], read_values[1], read_values[2], sensor);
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
                        // delay(DEFAULT_LED_MS); // For some reason causes readings to be 0?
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