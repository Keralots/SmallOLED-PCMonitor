# M5StickC Plus2 port

A community port of SmallOLED-PCMonitor to the **M5StickC Plus2**
(ESP32-PICO-V3-02, 135x240 ST7789 colour TFT, AXP2101 PMIC, three buttons).
It is a normal PlatformIO environment next to the existing OLED ones - the
original ESP32-C3/S3 builds are untouched.

> **AI disclosure:** this port was written by an AI coding agent (OpenCode /
> Big Pickle) from natural-language instructions. A human tested it on real
> hardware and directed the work. Treat it as AI-generated code: read it before
> depending on it, and expect rough edges.

## What works

- All existing clock styles and metric layouts, including weather and the sound
  visualizer, on the colour panel.
- Buttons A/B/C (see mapping below).
- Multiple saved WiFi networks with automatic selection at boot.
- WiFiManager captive portal as the fallback when no known network is around.
- A dedicated **IP Address clock style (20)** that shows the DHCP address, the
  network name and the time.
- Companion App v4 works unchanged: same UDP port 4210, same HTTP endpoints,
  same mDNS name, no protocol changes.

## What is not supported (yet)

- **Game Mode is disabled in this build.** It needs a BLE gamepad, which was not
  available for testing, so `GAMEPAD_ENABLED=0` in the M5 environment. The games
  are not exposed and the triple-tap entry point is inactive.
- The GPIO1 filament-LED night light does not exist on this board, so
  `LED_PWM_ENABLED=0`.
- The UI is still the original one-bit black-and-white canvas. It is stretched
  to the colour panel; there is no colour-specific layout.
- Flash usage is tight (~92.6% of the `min_spiffs` partition). Large additions
  will need a repartition first.

## Build and flash

```bash
pio run -e m5stickc-plus2
pio run -e m5stickc-plus2 -t upload --upload-port COM10
```

The environment uses `espressif32@6.12.0` (Arduino-ESP32 2.x), board
`m5-stick-c`, `min_spiffs.csv`, and adds `m5stack/M5Unified` (M5GFX) on top of
the shared library list.

## How the display works

The firmware keeps rendering into its original 128x64 monochrome `GFXcanvas1`.
`src/display/stick_display.cpp` (display type 3) implements the same drawing API
and stretch-blits that canvas onto the 240x135 panel with fractional
nearest-neighbour scaling. No clock or metrics layout was rewritten. Rotation is
landscape (`STICK_DISPLAY_ROTATION`, default 1).

`M5.begin(M5.config())` in `setup()` brings up the AXP2101, the panel and the
buttons. GPIO4 (HOLD) is driven high before anything else so the board stays
powered on battery.

## Buttons

The TTP223 touch input is replaced by the built-in buttons. A short press is
turned into the existing tap event with a button id:

| Button | Action |
| --- | --- |
| A | cycle screens: metrics -> clock -> visualizer |
| B | show the clock if another screen owns it, then step clock styles |
| C | same as A |
| A x3 | game mode (compiled out in this build) |

## WiFi

`network.cpp` remembers up to four networks in the existing `pcmonitor` NVS
namespace (`wfN`, `wfS0..3`, `wfP0..3`), most recently used first.

- At boot it scans once and tries the saved networks that are actually in range.
- A successful network is moved to the front of the list.
- If none connects, the old WiFiManager portal starts (`PCMonitor-Setup`), and
  credentials entered there are added to the multi-network list.
- A periodic reconnect in `loop()` rotates through one saved network at a time
  so it stays below the 15 s task watchdog.
- Boot waits for DHCP to hand out a real address before starting UDP and mDNS;
  previously it could continue with `0.0.0.0`.

`WiFiMulti` was tried first but on this core/board `run()` returned status 0 and
never connected, so the port uses an explicit scan + `WiFi.begin()` instead.

## IP Address clock style

Style id **20** (`displayIPClock()` in `clock_common.cpp`) draws:

- current time on top,
- the DHCP address in the middle (size 2 when it fits, otherwise size 1),
- the WiFi SSID at the bottom.

Select it by pressing **B** until it appears, or in the web UI under
**Idle clock -> IP Address**. It is also available in the custom rotation list
as "IP Address".

## Files changed

- `platformio.ini` - new `m5stickc-plus2` environment.
- `src/display/stick_display.{h,cpp}` - new M5GFX backend.
- `src/display/display.{h,cpp}` - display type 3 branches.
- `src/main.cpp` - M5 bring-up, button routing, style 20.
- `src/utils/utils.{h,cpp}` - per-button tap events.
- `src/config/user_config.h` - overridable `LED_PWM_ENABLED`, display type docs.
- `src/network/network.cpp` - multi-network storage and fallback.
- `src/clocks/clock_common.cpp`, `src/clocks/clocks.h` - IP clock style.
- `src/web/*` - style 20 in the dropdown and rotation editor.
