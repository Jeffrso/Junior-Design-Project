#include "color_sense.h"

const uint8_t COLOR_PINS[2] = {7, 9}; 
const uint8_t LED_PINS[2][3] = { 
        // each sensor's own RGB LED: {red, green, blue}
    {16, 14, 15},// LED1 (RGB1)
    {38, 1, 2} // LED3 (RGB3)
};

Colors detected_colors[NUM_SENSORS] = {NONE_t, NONE_t};
float brightness_offset[NUM_SENSORS] = {0};

//debugging variable
float d_v_values[NUM_SENSORS][NUM_COLORS] = {{0}, {0}};


/*
 * name: determine_color  
 * purpose: Use the input voltages to determine what color was detected
 * arguments: The voltages read after flashing red, green, and blue as well as 
 *             which sensor (0 for left and 1 for right)
 * returns: Detected color
 */
Colors determine_color(float rv, float gv, float bv, uint8_t sensor) {

        if (gv < 0.2) {
                return BLACK_t;
        }
        
        float r = rv / gv;
        float b = bv / gv;

        if (sensor == 0) {
                if (b >= 0.42) {
                        return BLUE_t;
                }
                else if (gv > 1.65 && r >= 0.35 && r <= 0.61) {
                        return YELLOW_t;
                }
                else if (r >= 0.51) {
                        return RED_t;
                } else {
                        return BLACK_t;
                }
        } else {
                if (b >= 0.38) {
                        return BLUE_t;
                }

                if ((gv > 1.16 && r >= 0.31 && r <= 0.49) || (b < 0.15 || gv > 1.8)) {
                        return YELLOW_t;
                }
                else if (r >= 0.35) {
                        return RED_t;
                } else {
                        return BLACK_t;
                }
        }
}


/*
 * name: init_color_sensor  
 * purpose: Initializes pins used for color sensor and calibrates sensors 
 *          to ambient light 
 * arguments: None
 * returns: none
 */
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


/*
 * name: average_color_read  
 * purpose: read in samples from a pin
 * arguments: Integer representing the pin being read from, an integer 
 *            indicating how many samples to read
 * returns: Average voltage at pin
 */
float average_color_read(uint8_t pin, uint8_t sample_size) {
      float sensor_val = 0;
      uint16_t raw_value = 0;
      float average_read = 0;

       for (int i = 0; i < sample_size; i++) {
          raw_value = analogReadMilliVolts(pin);
          sensor_val = raw_value / 1000.0; 
          average_read += sensor_val;
          delay(1);
      }

      average_read = average_read / sample_size;
      return average_read;
}

/*
 * name: calibrate_color_sensor  
 * purpose: Calibrate the color sensors to the ambient light 
 * arguments: The pin being read from and the sensor (0 left, 1 right)
 * returns: None
 */
void calibrate_color_sensor(uint8_t pin, uint8_t sensor_num) {
      brightness_offset[sensor_num] = average_color_read(pin, DEFAULT_SAMPLE);
}


/*
 * name: find_color_helper  
 * purpose: Determine the color read by the sensors
 * arguments: The set of voltages read from a sensor and the sensor being processed
 * returns: The detected color
 */
Colors find_color_helper(float *read_values, uint8_t sensor) {
        return determine_color(read_values[0], read_values[1], read_values[2], sensor);
}


/*
 * name: read_color  
 * purpose: Read in voltage values from each sensor and determine what colors 
 *          are detected
 * arguments: None
 * returns: None
 */
void read_color() {

        float voltage_values[NUM_SENSORS][NUM_COLORS] = {{0}, {0}};

        for (int c = 0; c < NUM_COLORS; c++) {

                for (int s = 0; s < NUM_SENSORS; s++) {
                        digitalWrite(LED_PINS[s][c], HIGH);
                        // delay(DEFAULT_LED_MS);
                        voltage_values[s][c] = average_color_read(COLOR_PINS[s],
                                         DEFAULT_SAMPLE) - brightness_offset[s];
                        d_v_values[s][c] = voltage_values[s][c]; 
                        digitalWrite(LED_PINS[s][c], LOW);
                        delay(DEFAULT_LED_MS); 
                }

        }
        
        detected_colors[0] = find_color_helper(voltage_values[0], 0);
        detected_colors[1] = find_color_helper(voltage_values[1], 1);
    
}


/*
 * name: colorName  
 * purpose: Return a string corresponding to the color provided
 * arguments: A color
 * returns: A string indicating the color provided
 */
const char* colorName(Colors c) {
    switch (c) {
        case RED_t: return "red";
        case BLUE_t: return "blue";
        case YELLOW_t: return "yellow";
        case BLACK_t: return "black";
        default: return "none";
    }
}


/*
 * name: debug_color_print  
 * purpose: Print put the voltage values read and the detected colors
 * arguments: None
 * returns: None
 */
void debug_color_print() {
        Serial.printf("%f %f\n", brightness_offset[0], brightness_offset[1]);
        read_color();
        Serial.printf("LEFT Voltages: R: %f G: %f B: %f\n", d_v_values[0][0], 
                        d_v_values[0][1], d_v_values[0][2]);
        Serial.printf("RIGHT Voltages: R: %f G: %f B: %f\n\n", d_v_values[1][0], 
                        d_v_values[1][1], d_v_values[1][2]);

        Serial.printf("LEFT: %s | RIGHT: %s \n\n", colorName(detected_colors[0]), 
                        colorName(detected_colors[1]));

}