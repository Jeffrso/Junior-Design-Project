#include <Arduino.h>
#define R_BITS 12
#define MAX_VOLTS 3.3
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define DEFAULT_LED_MS 50
#define DEFAULT_SAMPLE 10
#define NUM_SENSORS 2
#define NUM_COLORS 3
#define THRESHOLD 2

// PCB pins. Order: Left, Middle, Right (sensor 1, 2, 3 on PCB)
const uint8_t COLOR_PINS[2] = {9, 8}; // COLOR_SENSE_1, _2, _3 (ADC1 pins: still work with WiFi on)
const uint8_t LED_PINS[2][3] = { // each sensor's own RGB LED: {red, green, blue}
    {16, 14, 15}, // LED1 (RGB1)
    {38, 1, 2} // LED3 (RGB3)
};


typedef enum {
        RED_t,
        BLUE_t,
        YELLOW_t, 
        BLACK_t,
        NONE_t
} Colors;

void init_color_sensor();
void calibrate_color_sensor(uint8_t pin, uint8_t sensor_num);
void read_color();
void debug_color_print();

