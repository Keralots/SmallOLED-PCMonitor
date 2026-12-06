/*
 * SmallOLED-PCMonitor - M5StickC Plus2 display backend (DISPLAY_TYPE 3)
 *
 * The firmware draws everything into the 128x64 monochrome canvas it was
 * designed for (Adafruit GFX GFXcanvas1), and display() blits that canvas
 * onto the 135x240 ST7789 color panel, stretched to fill the screen in
 * landscape. All clocks, metrics screens and provisioning text keep their
 * original layout - only the scale changes.
 *
 * Panel, backlight and buttons are owned by M5Unified: M5.begin(M5.config())
 * runs in setup() before initDisplay(), and main.cpp drives GPIO4 (HOLD)
 * high before that so the PMIC keeps the rail up on battery power.
 */

#ifndef STICK_DISPLAY_H
#define STICK_DISPLAY_H

#include <Adafruit_GFX.h>
#include <M5Unified.h>

// Panel orientation: 1 and 3 are landscape (differ by 180 degrees).
// Flip via -DSTICK_DISPLAY_ROTATION=3 if the image is upside down.
#ifndef STICK_DISPLAY_ROTATION
#define STICK_DISPLAY_ROTATION 1
#endif

// On-panel color for canvas pixel 1. White keeps the original OLED look.
#ifndef STICK_FG_COLOR
#define STICK_FG_COLOR 0xFFFF
#endif

class StickDisplay : public GFXcanvas1 {
public:
  StickDisplay(uint16_t w, uint16_t h) : GFXcanvas1(w, h) {}

  // Surface expected by the firmware (mirrors Adafruit_SSD1306):
  void clearDisplay();   // wipe the 128x64 canvas
  void display();        // stretch-blit the canvas to the ST7789 panel
  void setPower(bool on);      // backlight off / back to last contrast
  void setContrast(uint8_t v); // backlight brightness, 0-255

private:
  uint8_t lastContrast_ = 255;
};

#endif // STICK_DISPLAY_H
