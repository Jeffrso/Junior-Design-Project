#include <Arduino.h>
#define R_BITS 12
#define MAX_VOLTS 3.3
#define min(a,b) (((a) < (b)) ? (a) : (b))
#define DEFAULT_LED_MS 10
#define DEFAULT_SAMPLE 10
#define NUM_SENSORS 2
#define NUM_COLORS 3
#define THRESHOLD 2


// PCB pins. Order: Left, Middle, Right (sensor 1, 2, 3 on PCB)

typedef enum {
        RED_t,
        BLUE_t,
        YELLOW_t, 
        BLACK_t,
        NONE_t
} Colors;

extern const uint8_t COLOR_PINS[2];
extern const uint8_t LED_PINS[2][3];
extern Colors detected_colors[NUM_SENSORS];

float average_color_read(uint8_t pin, uint8_t sample_size);
void init_color_sensor();
void calibrate_color_sensor(uint8_t pin, uint8_t sensor_num);
void read_color();
void debug_color_print();
const char* colorName(Colors c);
