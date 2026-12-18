#include "distance_sensor.h"

const int THRESHOLD_MV = 25; // threshold to surpass
//const int PAIRS = 8; // on/off pairs per reading (16 ms, averages out light flicker)
const int SETTLE_US = 1000; // let photodiode settle after switching LEDs

static int baselineMv = 0;
//static int signalMv = 0;
//static int roomMv = 0; // LEDs off = room light (printed)
static bool obstacle = false;
static int currentPeakMv = 0; //collect avg of reading when leds are high
static int Avg_Samples = 15; //amount of samples to avg


/*
 * name: setLeds
 * purpose: Turn on or off both ir LEDs in sequence
 * arguments: HIGH(1) to turn the LEDS on and LOW(0) to turn it off
 * returns: None
 */
static void setLeds(uint8_t level) {
  digitalWrite(IR_LED_PIN, level);
  digitalWrite(IR_LED_PIN_2, level);
}


/*
 * name: maxVoltage
 * purpose: Read in the sensor voltage
 * arguments: None
 * returns: The voltage read from the sensor in milivolts
 */
static int maxVoltage() {
  setLeds(HIGH);
  delayMicroseconds(SETTLE_US);
  int max = analogReadMilliVolts(IR_SENSE_PIN);
  setLeds(LOW);
  delayMicroseconds(SETTLE_US);
  return max;
}

/*
 * name: getAveragedPeak  
 * purpose: 
 * arguments:
 * returns: 
 */
static int getAveragedPeak(){
  long sum = 0;
  for (int i = 0; i < Avg_Samples; i++) {
    setLeds(HIGH);
    delayMicroseconds(SETTLE_US);
    sum += analogReadMilliVolts(IR_SENSE_PIN);
    setLeds(LOW);
    delayMicroseconds(SETTLE_US);
  }
  return sum / Avg_Samples;
}

// if the voltage starts rising again, swap out the if statment with:
//  currentPeakMv > (baselineMv + THRESHOLD_MV)
// else statment should be fine, we might want to change the 2 to a larger number at some point
// also can try dropping the settle amount so that our reads dont update so slowely

/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
bool collisionUpdate() {
  currentPeakMv = getAveragedPeak();
  if (currentPeakMv > (baselineMv + THRESHOLD_MV)) {
    obstacle = true;
  } else if (currentPeakMv < (baselineMv + (THRESHOLD_MV / 2))) {
    // prevent flickering at the edge??
    obstacle = false;
  }
  return obstacle;
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void irSensorSetup() {
  pinMode(IR_LED_PIN, OUTPUT);
  pinMode(IR_LED_PIN_2, OUTPUT);
  setLeds(LOW);

  long sum = 0; // baseline
  long currV = 0;

  //calibrate sensors to ambient light
  for (int i = 0; i < 10; i++) {
    currV = maxVoltage();
    sum += currV;
    Serial.printf("Sample %d: %4d mV\n", i + 1, currV);
  }
  baselineMv = sum / 10;
    
  delay(50);
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
bool obstacleAhead() {
  return obstacle;
}


/*
 * name:   
 * purpose: 
 * arguments:
 * returns: 
 */
void collisionTestLoop() {
  collisionUpdate();

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < 100) return;
  lastPrint = millis();

  int livePeak = maxVoltage(); 
  int avgPeak = currentPeakMv;

  Serial.printf("Curr Peak: %4d mV | baseline %4d mV | avg %4d mV | %s\n",
                livePeak, baselineMv, avgPeak, obstacle ? "OBSTACLE: STOP" : "clear");
}
