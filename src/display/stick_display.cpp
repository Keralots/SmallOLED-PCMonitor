/*
 * SmallOLED-PCMonitor - M5StickC Plus2 display backend (DISPLAY_TYPE 3)
 *
 * Blits the shared 128x64 monochrome canvas onto the ST7789 panel with a
 * non-uniform nearest-neighbor stretch (128x64 -> panel W x H), so the whole
 * 240x135 landscape screen is used and no content is cropped. One output
 * scanline is expanded in a scratch buffer and pushed per row; the mapping
 * tables are built once per panel width.
 */

#include "stick_display.h"
#include "../config/user_config.h"
#include <string.h>

#ifndef STICK_DISPLAY_MAX_W
#define STICK_DISPLAY_MAX_W 240
#endif

// One stretched output row of RGB565 pixels.
static uint16_t s_line[STICK_DISPLAY_MAX_W];
// Output column -> source byte/bit (built once per width).
static uint16_t s_mapW = 0;
static uint8_t s_colByte[STICK_DISPLAY_MAX_W];
static uint8_t s_colMask[STICK_DISPLAY_MAX_W];

static void buildColumnMap(uint16_t w) {
  if (s_mapW == w) return;
  s_mapW = w;
  for (uint16_t x = 0; x < w; x++) {
    uint32_t sx = (uint32_t)x * SCREEN_WIDTH / w;
    if (sx >= SCREEN_WIDTH) sx = SCREEN_WIDTH - 1;
    s_colByte[x] = (uint8_t)(sx >> 3);
    s_colMask[x] = (uint8_t)(0x80u >> (sx & 7));
  }
}

void StickDisplay::clearDisplay() {
  uint8_t* buf = getBuffer();
  if (buf) memset(buf, 0, ((uint32_t)WIDTH * HEIGHT + 7) >> 3);
}

void StickDisplay::display() {
  uint16_t w = M5.Display.width();
  uint16_t h = M5.Display.height();
  if (!w || !h || w > STICK_DISPLAY_MAX_W) return;
  const uint8_t* buf = getBuffer();
  if (!buf) return;

  buildColumnMap(w);
  const uint32_t stride = ((uint32_t)WIDTH + 7) >> 3;
  const uint32_t rowBytes = (uint32_t)w * 2;

  M5.Display.startWrite();
  for (uint16_t y = 0; y < h; y++) {
    uint16_t sy = (uint16_t)((uint32_t)y * HEIGHT / h);
    const uint8_t* row = buf + (uint32_t)sy * stride;
    for (uint16_t x = 0; x < w; x++) {
      s_line[x] = (row[s_colByte[x]] & s_colMask[x]) ? (uint16_t)STICK_FG_COLOR : 0x0000;
    }
    M5.Display.setAddrWindow(0, y, w, 1);
    M5.Display.writePixels(s_line, w);
  }
  M5.Display.endWrite();
  (void)rowBytes;
}

void StickDisplay::setPower(bool on) {
  M5.Display.setBrightness(on ? lastContrast_ : 0);
}

void StickDisplay::setContrast(uint8_t v) {
  lastContrast_ = v;
  M5.Display.setBrightness(v);
}
