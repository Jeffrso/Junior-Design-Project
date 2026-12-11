#include <Arduino.h>
#define R_BITS 12
#define MAX_VOLTS 3.3
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define DEFAULT_LED_MS 10
#define DEFAULT_SAMPLE 25
#define NUM_SENSORS 2
#define NUM_COLORS 3
#define THRESHOLD 2

// PCB pins. Order: Left, Middle, Right (sensor 1, 2, 3 on PCB)
const uint8_t COLOR_PINS[2] = {7, 9}; // COLOR_SENSE_1, _2, _3 (ADC1 pins: still work with WiFi on)
const uint8_t LED_PINS[2][3] = { // each sensor's own RGB LED: {red, green, blue}
    {14, 15, 16},// LED1 (RGB1)
    {1, 2, 38} // LED3 (RGB3)


};

typedef enum {
        RED_t,
        BLUE_t,
        YELLOW_t, 
        BLACK_t,
        NONE_t
} Colors;

float average_color_read(uint8_t pin, uint8_t sample_size);
void init_color_sensor();
void calibrate_color_sensor(uint8_t pin, uint8_t sensor_num);
void read_color();
void debug_color_print();
const char* colorName(Colors c);
