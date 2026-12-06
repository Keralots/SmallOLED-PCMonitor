/*
 * SmallOLED-PCMonitor - User Configuration
 *
 * ============================================
 *   THIS IS THE ONLY FILE YOU NEED TO EDIT
 *   TO CONFIGURE YOUR HARDWARE!
 * ============================================
 *
 * Modify these values to match your hardware setup.
 */

#ifndef USER_CONFIG_H
#define USER_CONFIG_H

// ========== Display Configuration ==========
// Display type:
//   0 = SSD1306 (0.96" OLED, common small displays)
//   1 = SH1106  (1.3" OLED, larger displays - has 132x64 RAM with 2-col offset)
//   2 = CH1116  (1.54" OLED, SH1106-compatible but uses no column offset)
//   3 = M5StickC Plus2 (ST7789 135x240 color TFT; selected by the
//       m5stickc-plus2 PlatformIO env via -DDISPLAY_TYPE=3)
//
// Note: 2.42" SSD1309 panels use the SSD1306 driver, so leave this at 0 for
// those as well - there is no separate display type for them.
//
// CHANGE THIS VALUE to match your OLED display type!
#define DEFAULT_DISPLAY_TYPE 0

// I2C pins for ESP32-C3
#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

// Screen dimensions
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// I2C Address (typically 0x3C, some displays use 0x3D)
#define DISPLAY_I2C_ADDRESS 0x3C

// I2C bus speed used while pushing the framebuffer, in Hz.
//
// The whole 1024-byte framebuffer crosses the bus every frame, so this is what
// caps the refresh rate. Measured on the reference panels at the 400 kHz
// default: 37 fps on a 0.96" SSD1306, 33 fps on a 1.3" SH1106 (the SH1106
// driver spends more transactions per frame). 800 kHz roughly halves the
// transfer time.
//
// 400000 is the value both controllers are specified for and the safe default.
// Most SSD1306 modules also run at 800 kHz or 1 MHz; SH1106 usually tolerates
// it but is not specified for it. Long or unshielded wiring fails first, and
// the failure looks like a torn or speckled panel rather than an error, so
// raise this only if you can watch the panel while you test it.
#ifndef DISPLAY_I2C_CLOCK
#define DISPLAY_I2C_CLOCK 400000
#endif

// ========== Display Interface ==========
// Interface type:
//   0 = I2C (default, uses SDA/SCL pins above)
//   1 = SPI (uses SPI pins below, faster refresh for animations)
//
// CHANGE THIS VALUE to use SPI instead of I2C
#define DISPLAY_INTERFACE 0

// SPI pins for ESP32-C3 (only used when DISPLAY_INTERFACE = 1)
#define SPI_MOSI_PIN 6 //SDA
#define SPI_SCK_PIN  4 //SCK SPI Clock
#define SPI_CS_PIN   5 //CS (Chip Select)
#define SPI_DC_PIN   3 //DC (Data/Command)
#define SPI_RST_PIN  10   //RES Set to -1 if RST is not connected

// ========== WiFi Configuration ==========
// Access Point name for initial setup.
// AP_PASSWORD: leave as "" for an open (passwordless) AP — easiest for users.
//              Set a password string to require one (e.g. "monitor123").
#define AP_NAME "PCMonitor-Setup"
#define AP_PASSWORD ""

// ========== Optional Hardcoded WiFi Credentials ==========
// Use this if your ESP32 module has a faulty WiFi AP mode
// Set SSID and password to your home network, then upload
// Leave as empty strings "" to use normal WiFiManager portal
#define HARDCODED_WIFI_SSID ""
#define HARDCODED_WIFI_PASSWORD ""

// WiFi reconnection timeout (ms) - restart if WiFi lost for this long
#define WIFI_RECONNECT_TIMEOUT 60000

// ========== Network Configuration ==========
// UDP port for receiving PC stats
#define UDP_PORT 4210

// NTP servers
#define NTP_SERVER_PRIMARY "pool.ntp.org"
#define NTP_SERVER_SECONDARY "time.nist.gov"

// NTP resync interval (1 hour in ms)
#define NTP_RESYNC_INTERVAL 3600000

// ========== Timing Configuration ==========
// Timeout for PC stats (ms) - show clock if no data received
#define STATS_TIMEOUT 10000

// Maximum time (ms) that animated clocks can override NTP time
// After this, force resync even if animation is still running
// Prevents clock drift when packets are dropped during animations
#define TIME_OVERRIDE_MAX_MS 60000

// ========== Watchdog Configuration ==========
// Watchdog timeout in seconds
#define WATCHDOG_TIMEOUT_SECONDS 30

// ========== Touch Button Configuration ==========
// TTP223 capacitive touch sensor support
// - Quick tap (< 500ms): Toggle metrics/clock mode or cycle clock styles
// - Medium press (500ms-1s, release): Toggle LED night light on/off
// - Long hold (> 1s): Ramp LED brightness up/down (gamma-corrected)
// Note: If TTP223 is not connected, GPIO 7 just floats harmlessly
#define TOUCH_BUTTON_ENABLED 1           // 1 = enabled, 0 = disabled (always enabled now)
#define TOUCH_BUTTON_PIN 7               // GPIO pin for TTP223 signal (default: GPIO 7)
#define TOUCH_DEBOUNCE_MS 50            // Debounce delay in milliseconds (default: 100ms)
#define TOUCH_ACTIVE_LEVEL HIGH          // HIGH = active HIGH, LOW = active LOW (TTP223 default: HIGH)

// ========== LED PWM Night Light Configuration ==========
// Filament LED night light control via GPIO 1 and 2N2222 transistor
// Gesture-based control using TTP223 touch button
// Overridable per environment (the m5stickc-plus2 env builds with
// -DLED_PWM_ENABLED=0: the GPIO1 transistor mod does not exist there).
#ifndef LED_PWM_ENABLED
#define LED_PWM_ENABLED 1                // 1 = enabled, 0 = disabled (default: 0)
#endif
#define LED_PWM_PIN 1                    // GPIO pin for PWM LED control (GPIO 1)
#define LED_PWM_CHANNEL 0                // PWM channel (0-15)
#define LED_PWM_FREQ 5000                // PWM frequency in Hz
#define LED_PWM_RESOLUTION 8             // 8-bit resolution (0-255 brightness levels)

// ========== QR Code Setup Configuration ==========
// Display QR code during WiFi AP setup for easy mobile connection
// When enabled: OLED shows scannable QR code instead of text instructions
// When disabled: Traditional text instructions (original behavior)
#define QR_SETUP_ENABLED 0               // 1 = QR code, 0 = text instructions

// ========== BLE WiFi Setup Configuration ==========
// Bluetooth Low Energy provisioning for the SmallOLED Android app.
// When enabled: on first boot (no saved WiFi), the device advertises as a BLE
//   GATT server. The Android app connects, sends home WiFi SSID + password,
//   device connects and saves credentials. Subsequent boots connect silently.
//   If BLE times out (2 min) or fails, falls back to AP mode automatically.
// When disabled: original WiFiManager AP portal (PCMonitor-Setup) is used.
//
// IMPORTANT: Requires min_spiffs.csv partition table (set in platformio.ini).
#define BLE_SETUP_ENABLED 0              // 1 = BLE provisioning, 0 = AP mode (default)
#define BLE_DEVICE_NAME "SmallOLED"      // BLE advertised name (shown in Android app scan)

// ========== Game Mode (BLE gamepad) ==========
// Pairs an Xbox Wireless Controller over BLE (model 1708 or 1914+ on pad
// firmware 5.x - the C3 has no Bluetooth Classic) and runs Falling Blocks on the OLED.
// Started from the web UI or /api/game/start; BLE is idle until then.
// Pulls in NimBLE (~200KB flash), needs the min_spiffs.csv partition table.
#define GAMEPAD_ENABLED 1                // 1 = game mode available, 0 = compiled out

// ========== Improv-Serial WiFi Setup (Web Flasher) ==========
// In-browser WiFi provisioning over USB serial, used by the web flasher at
// docs/. After flashing, ESP Web Tools probes the device for
// Improv-Serial and shows a "Configure WiFi" dialog right in the browser tab:
// the user picks their home network and the credentials are pushed over USB.
// Active only on first boot (no saved WiFi); the WiFiManager AP portal
// (PCMonitor-Setup) keeps running in parallel as a fallback. Once WiFi is
// saved, subsequent boots skip Improv entirely.
//
// Keep this ENABLED for the released web-flasher binaries so they are
// WiFi-push capable. Costs nothing if no browser is listening.
#define IMPROV_SETUP_ENABLED 1           // 1 = Improv-Serial WiFi push, 0 = AP portal only
#define IMPROV_SETUP_WINDOW_MS 180000    // 3-min Improv listen window on first boot

// ========== WiFi TX Power ==========
// Many cheap ESP32-C3 "SuperMini" clone boards ship with a mis-tuned ceramic
// antenna (too little clearance, crystal shielding RF) and/or a weak 3.3V
// regulator that cannot supply the ~500mA current peaks the radio draws at full
// TX power. At the default 19.5 dBm this causes brownout resets, dropped
// connections, and - most visibly - a config-portal AP whose beacons never
// decode, so the "PCMonitor-Setup" network is invisible even at arm's length
// (github issue #61). Capping TX power to 8.5 dBm is the community-established
// software fix (see the ESP32-C3 SuperMini WiFi-fix write-ups).
//
// Policy: the setup AP is close-range by definition, so it is ALWAYS capped -
// zero range downside, and it un-strands users on affected boards. Normal STA
// operation keeps full power for range on healthy boards (the DevKitM this
// project targets is fine). If your board still drops its STA connection or
// brownouts during normal use, lower WIFI_STA_TX_POWER to WIFI_POWER_8_5dBm too
// and reflash.
//
// Valid values: WIFI_POWER_19_5dBm, WIFI_POWER_18_5dBm, WIFI_POWER_17dBm,
// WIFI_POWER_15dBm, WIFI_POWER_13dBm, WIFI_POWER_11dBm, WIFI_POWER_8_5dBm,
// WIFI_POWER_7dBm, WIFI_POWER_5dBm, WIFI_POWER_2dBm, WIFI_POWER_MINUS_1dBm.
#define WIFI_AP_TX_POWER  WIFI_POWER_8_5dBm    // Setup/config-portal AP power (capped)
#define WIFI_STA_TX_POWER WIFI_POWER_19_5dBm   // Normal connected-station power (full range)

#endif // USER_CONFIG_H
