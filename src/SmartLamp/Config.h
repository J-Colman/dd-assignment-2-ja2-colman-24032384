#ifndef CONFIG_H
#define CONFIG_H

#include <Wire.h>
#include <math.h>
#include "Adafruit_VL53L0X.h"
#include <Adafruit_NeoPixel.h>
#include "Adafruit_MPR121.h"

// Hardware Interface
#define LED_PIN           28
#define LED_COUNT         24

// I2C0: VL53L0X (ToF)
#define I2C0_SDA          4
#define I2C0_SCL          5

// I2C1: MPR121 (Capacitive Touch)
#define I2C1_SDA          2
#define I2C1_SCL          3
#define MPR121_ADDR       0x5A

// Touch Tuning
#define NUM_ELECTRODES    12
#define DROP_THRESHOLD    2       // Capacitance delta for touch trigger

// ToF / Brightness Mapping
const int   MIN_DIST          = 50;     // mm
const int   MAX_DIST          = 300;    // mm
const int   LAMP_HEAD_MARGIN  = 30;     // mm (deadzone near resting dist)
const float SMOOTHING_RANGE   = 150.0;  // EMA dynamic alpha scaling window

// Input Timing
const int DOUBLE_TAP_MS       = 400;
const int LONG_PRESS_MS       = 800;

// Scroll & Hue Tuning
const int HUE_STEP_MIN        = 100;
const int HUE_STEP_MAX        = 3000;
const int SCROLL_FAST_MS      = 60;
const int SCROLL_SLOW_MS      = 500;
const int HUE_RANGE           = 65536;

// Kinematics / Momentum
const float MOMENTUM_DECAY    = 0.75;
const float MOMENTUM_CUTOFF   = 50.0;

const int TEMP_SCALE_DIVISOR  = 200;    // CCT step scaling
const int LOOP_INTERVAL_MS    = 30;     // ~33Hz loop execution

// External Objects (defined in SmartLamp.ino)
extern Adafruit_VL53L0X   lox;
extern Adafruit_NeoPixel  ring;
extern Adafruit_MPR121    cap;

// Shared Application State
extern int       baseline[NUM_ELECTRODES];
extern float     restingDist;

extern int       currentHue;
extern int       colourTemp;
extern bool      lampOn;
extern bool      whiteMode;
extern float     smoothedDist;

// Gesture State
extern int       lastActiveSegment;
extern unsigned long lastSegmentChangeTime;
extern unsigned long touchStartTime;
extern bool      isHolding;
extern int       tapCount;
extern unsigned long lastTapTime;
extern float     hueVelocity;

// Prototypes - Sensors.ino
void calibrate();
void calibrateToF();
int  getActiveSegment();
int  getScrollDirection(int from, int to);
int  getHueStep(unsigned long msSinceLastSegment);
void readToFBrightness();

// Prototypes - Lighting.ino
void updateLamp();

// Prototypes - SmartLamp.ino
void handleTouch(int seg, unsigned long now);
void handleRelease(unsigned long now);
void applyMomentum();

#endif // CONFIG_H