#include "Config.h"

// Hardware Interfaces
Adafruit_VL53L0X   lox = Adafruit_VL53L0X();
Adafruit_NeoPixel  ring(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_MPR121    cap = Adafruit_MPR121();

// State Variables
int       baseline[NUM_ELECTRODES];
float     restingDist           = MAX_DIST;
int       currentHue            = 0;
int       colourTemp            = 128;
bool      lampOn                = true;
bool      whiteMode             = false;
float     smoothedDist          = 150;

// Gesture Tracking
int       lastActiveSegment     = -1;
unsigned long lastSegmentChangeTime = 0;
unsigned long touchStartTime        = 0;
bool      isHolding             = false;
int       tapCount              = 0;
unsigned long lastTapTime           = 0;
float     hueVelocity           = 0;

void setup() {
  Serial.begin(115200);

  // Timeout allows headless operation
  unsigned long serialTimeout = millis();
  while (!Serial && millis() - serialTimeout < 2000) delay(10);

  // Init I2C0 (VL53L0X)
  Wire.setSDA(I2C0_SDA);
  Wire.setSCL(I2C0_SCL);
  Wire.begin();

  // Init I2C1 (MPR121)
  Wire1.setSDA(I2C1_SDA);
  Wire1.setSCL(I2C1_SCL);
  Wire1.begin();
  delay(100);

  // Soft-reset MPR121 via SRST register (0x80)
  Wire1.beginTransmission(MPR121_ADDR);
  Wire1.write(0x80);
  Wire1.write(0x63);
  Wire1.endTransmission();
  delay(100);

  ring.begin();
  ring.show();

  if (!lox.begin()) {
    Serial.println("ERROR: VL53L0X init failed.");
    while (1);
  }

  if (!cap.begin(MPR121_ADDR, &Wire1)) {
    Serial.println("ERROR: MPR121 init failed.");
    while (1);
  }

  // Establish sensor baselines
  calibrate();
  calibrateToF();

  // Ready signal
  ring.fill(ring.Color(60, 60, 60));
  ring.show();
  delay(200);
  ring.clear();
  ring.show();

  Serial.println("SmartLamp ready");
}

void loop() {
  int seg = getActiveSegment();
  unsigned long now = millis();

  if (seg != -1) {
    handleTouch(seg, now);
  } else {
    handleRelease(now);
    applyMomentum();
  }

  readToFBrightness();
  updateLamp();

  delay(LOOP_INTERVAL_MS);
}

// Touch Event Handler: tracks multi-taps, long presses, and wheel scrolling
void handleTouch(int seg, unsigned long now) {
  if (lastActiveSegment == -1) {
    touchStartTime = now;
    lastSegmentChangeTime = now;
    hueVelocity = 0;

    tapCount = (now - lastTapTime < DOUBLE_TAP_MS) ? tapCount + 1 : 1;
    lastTapTime = now;
  }

  // Detect long press for mode toggle
  if (now - touchStartTime > LONG_PRESS_MS && !isHolding) {
    isHolding = true;
    whiteMode = !whiteMode;
    tapCount = 0;
    hueVelocity = 0;
    Serial.println(whiteMode ? "White mode" : "Colour mode");
  }

  // Calculate delta for scroll acceleration
  int dir = getScrollDirection(lastActiveSegment, seg);
  if (dir != 0) {
    unsigned long elapsed = now - lastSegmentChangeTime;
    int step = getHueStep(elapsed);

    hueVelocity = dir * step;

    if (whiteMode) {
      colourTemp = constrain(colourTemp + dir * (step / TEMP_SCALE_DIVISOR), 0, 255);
    } else {
      currentHue = (currentHue + (int)hueVelocity + HUE_RANGE) % HUE_RANGE;
    }

    lastSegmentChangeTime = now;
  }

  lastActiveSegment = seg;
}

// Release Event Handler: evaluates multi-tap completion
void handleRelease(unsigned long now) {
  if (lastActiveSegment == -1) return;

  // Triple tap triggers power toggle
  if (tapCount >= 3 && !isHolding) {
    lampOn = !lampOn;
    tapCount = 0;
    hueVelocity = 0;
    Serial.println(lampOn ? "Lamp ON" : "Lamp OFF");
  }

  isHolding = false;
  lastActiveSegment = -1;
}

// Applies exponential decay to scrolling velocity for UI inertia
void applyMomentum() {
  if (abs(hueVelocity) > MOMENTUM_CUTOFF) {
    hueVelocity *= MOMENTUM_DECAY;
    if (!whiteMode) {
      currentHue = (currentHue + (int)hueVelocity + HUE_RANGE) % HUE_RANGE;
    }
  } else {
    hueVelocity = 0;
  }
}