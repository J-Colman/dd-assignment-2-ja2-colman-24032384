#include "Config.h"

// MPR121 Capacitive Touch

// Establishes "at rest" baseline capacitance by averaging 8 samples
void calibrate() {
  Serial.println("Settling...");
  delay(2000);
  Serial.println("Calibrating touch — don't touch the lamp...");
  delay(500);

  const int NUM_SAMPLES = 8;
  for (int i = 0; i < NUM_ELECTRODES; i++) baseline[i] = 0;

  for (int s = 0; s < NUM_SAMPLES; s++) {
    for (int i = 0; i < NUM_ELECTRODES; i++) {
      baseline[i] += cap.filteredData(i);
    }
    delay(20);
  }

  for (int i = 0; i < NUM_ELECTRODES; i++) {
    baseline[i] /= NUM_SAMPLES;
  }

  Serial.println("Touch calibration complete");
}

// Returns electrode with max capacitance drop below DROP_THRESHOLD
int getActiveSegment() {
  int bestPin = -1;
  int bestDrop = 0;

  for (int i = 0; i < NUM_ELECTRODES; i++) {
    int drop = baseline[i] - cap.filteredData(i);
    if (drop >= DROP_THRESHOLD && drop > bestDrop) {
      bestDrop = drop;
      bestPin = i;
    }
  }

  return bestPin;
}

// Determines shortest circular path: +1 (CW), -1 (CCW), 0 (None)
int getScrollDirection(int from, int to) {
  if (from == -1 || to == -1 || from == to) return 0;
  int diff = (to - from + NUM_ELECTRODES) % NUM_ELECTRODES;
  return (diff <= NUM_ELECTRODES / 2) ? 1 : -1;
}

// Maps time delta inversely to step size (fast scroll -> large step)
int getHueStep(unsigned long msSinceLastSegment) {
  msSinceLastSegment = constrain(msSinceLastSegment, SCROLL_FAST_MS, SCROLL_SLOW_MS);
  return map(msSinceLastSegment, SCROLL_FAST_MS, SCROLL_SLOW_MS, HUE_STEP_MAX, HUE_STEP_MIN);
}

// VL53L0X Time-of-Flight Sensor

// Averages 10 valid ToF readings to establish resting ceiling/lamp-head distance
void calibrateToF() {
  Serial.println("Calibrating ToF — keep hands clear...");
  delay(500);

  const int NUM_SAMPLES = 10;
  float sum = 0;
  int   validCount = 0;

  for (int i = 0; i < NUM_SAMPLES; i++) {
    VL53L0X_RangingMeasurementData_t measure;
    lox.rangingTest(&measure, false);

    // RangeStatus 4 = out of range / phase failure
    if (measure.RangeStatus != 4 && measure.RangeMilliMeter > 0) {
      sum += measure.RangeMilliMeter;
      validCount++;
    }
    delay(50);
  }

  if (validCount > 0) {
    restingDist = sum / validCount;
    Serial.print("Resting distance: ");
    Serial.print(restingDist);
    Serial.println(" mm");
  } else {
    restingDist = MAX_DIST; // Fallback
    Serial.println("WARNING: ToF calibration failed, using default");
  }
}

// Reads ToF and applies an adaptive Exponential Moving Average (EMA)
void readToFBrightness() {
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  if (measure.RangeStatus == 4) return;  // Phase failure

  int dist = measure.RangeMilliMeter;

  // Filter out resting structure and out-of-bounds readings
  if (dist > (restingDist - LAMP_HEAD_MARGIN)) return;
  if (dist > MAX_DIST || dist < MIN_DIST) return;

  // Adaptive EMA: alpha scales with gap size for fast response + stable resting state
  float gap   = fabs(dist - smoothedDist);
  float alpha = constrain(gap / SMOOTHING_RANGE, 0.05, 1.0);
  smoothedDist = (alpha * dist) + ((1.0 - alpha) * smoothedDist);
}