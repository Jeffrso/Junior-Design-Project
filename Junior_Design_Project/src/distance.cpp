
#include "distance.h"

const int THRESHOLD_MV = 10; // threshold to surpass (once we have change exceeding this, stop)
//const int PAIRS = 8; // on/off pairs per reading (16 ms, averages out light flicker)
const int SETTLE_US = 1000; // let photodiode settle after switching LEDs

static int baselineMv = 0;
//static int signalMv = 0;
//static int roomMv = 0; // LEDs off = room light (printed)
static bool obstacle = false;
static int currentPeakMv = 0; //collect avg of reading when leds are high
static int Avg_Samples = 15; //amount of samples to avg

static void setLeds(uint8_t level) {
  digitalWrite(IR_LED_PIN, level);
  digitalWrite(IR_LED_PIN_2, level);
}

// One reading: average of (LEDs on - LEDs off)
// static int readReflection() {
//   long diffSum = 0, offSum = 0;
//   for (int i = 0; i < PAIRS; i++) {
//     setLeds(HIGH);
//     delayMicroseconds(SETTLE_US);
//     int on = analogReadMilliVolts(IR_SENSE_PIN);
//     setLeds(LOW);
//     delayMicroseconds(SETTLE_US);
//     int off = analogReadMilliVolts(IR_SENSE_PIN);
//     diffSum += on - off;
//     offSum += off;
//   }
//   roomMv = offSum / PAIRS;
//   return diffSum / PAIRS;
// }

static int maxVoltage() {
  setLeds(HIGH);
  delayMicroseconds(SETTLE_US);
  int max = analogReadMilliVolts(IR_SENSE_PIN);
  setLeds(LOW);
  delayMicroseconds(SETTLE_US);
  return max;

}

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

bool collisionUpdate() {
  currentPeakMv = getAveragedPeak();
  if (currentPeakMv < (baselineMv - THRESHOLD_MV)) {
    obstacle = true;
  } else if (currentPeakMv < (baselineMv + (THRESHOLD_MV / 2))) {
    // prevent flickering at the edge??
    obstacle = false; 
  }
  return obstacle;
}

void irSensorSetup() {
  pinMode(IR_LED_PIN, OUTPUT);
  pinMode(IR_LED_PIN_2, OUTPUT);
  setLeds(LOW);

  long sum = 0; // baseline
  long currV = 0;

  for (int i = 0; i < 10; i++) {
    currV = maxVoltage();
    sum += maxVoltage();
    Serial.printf("Sample %d: %4d mV\n", i + 1, currV);
  }
  baselineMv = sum / 10;
    
  delay(50); 
  
}


// bool collisionUpdate() {
//   signalMv = readReflection() - baselineMv;
//   if (signalMv > THRESHOLD_MV + baselineMv) {
//     obstacle = true;
//   } else if (signalMv < THRESHOLD_MV / 2) {
//     obstacle = false; // clears a bit farther out, so it doesn't flicker at the edge
//   }
//   return obstacle;
// }

bool obstacleAhead() {
  return obstacle;
}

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
