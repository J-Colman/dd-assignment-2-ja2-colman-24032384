#include "Config.h"

// Renders current state to NeoPixel ring
void updateLamp() {
  if (!lampOn) {
    ring.clear();
    ring.show();
    return;
  }

  // Map ToF distance to brightness
  int brightness = map((int)smoothedDist, MIN_DIST, MAX_DIST, 0, 255);
  brightness = constrain(brightness, 0, 255);

  uint32_t colour;

  if (whiteMode) {
    // Linear interpolation for CCT (approx 2700K - 6500K)
    int r = map(colourTemp, 0, 255, 255, 200);
    int g = map(colourTemp, 0, 255, 180, 220);
    int b = map(colourTemp, 0, 255,  80, 255);

    // Scale RGB channels by brightness
    r = (r * brightness) / 255;
    g = (g * brightness) / 255;
    b = (b * brightness) / 255;

    colour = ring.Color(r, g, b);
  } else {
    // Full HSV spectrum (max saturation)
    colour = ring.ColorHSV(currentHue, 255, brightness);
  }

  ring.fill(colour);
  ring.show();
}