/*
 * SmallOLED-PCMonitor - Network Module
 *
 * WiFi connection management, UDP packet handling, and NTP sync.
 */

#include "network.h"
#include "../display/display.h"
#include "../utils/utils.h"
#include "../timezones.h"
#include "../viz/visualizer.h"
#include "improv_setup.h"
#include <Preferences.h>

#if QR_SETUP_ENABLED
#include "qrcode.h"
#endif

#if TOUCH_BUTTON_ENABLED
extern bool manualClockMode;  // Defined in main.cpp
#endif

// Global network objects
WiFiUDP udp;
WiFiManager wifiManager;
extern Preferences preferences;

// ========== WiFi Callbacks ==========
void configModeCallback(WiFiManager *myWiFiManager) {
  Serial.println("Config mode entered");
  Serial.println(WiFi.softAPIP());

  // Cap the setup AP's TX power. On mis-tuned ESP32-C3 clones full power makes
  // the AP beacons undecodable (invisible SSID) and can brownout the board;
  // the portal is close-range anyway, so this only helps (see user_config.h).
  WiFi.setTxPower(WIFI_AP_TX_POWER);

  if (displayAvailable) {
    // The setup screen has to be readable even if a dim schedule (or the boot
    // hold that assumes night while there is no clock) has the panel dark.
    ensureDisplayVisible();
#if QR_SETUP_ENABLED
    displayQRCodeSetup();
#else
    displaySetupInstructions();
#endif
  }
}

void saveConfigCallback() {
  if (displayAvailable) {
    displayConnecting();
  }
}

// ========== Static IP Application ==========
void applyStaticIP() {
  if (settings.useStaticIP) {
    IPAddress local_IP, gateway_IP, subnet_IP, dns1_IP;

    if (local_IP.fromString(settings.staticIP) &&
        gateway_IP.fromString(settings.gateway) &&
        subnet_IP.fromString(settings.subnet) &&
        dns1_IP.fromString(settings.dns1)) {

      Serial.println("Configuring Static IP...");
      Serial.print("IP: "); Serial.println(local_IP);
      Serial.print("Gateway: "); Serial.println(gateway_IP);
      Serial.print("Subnet: "); Serial.println(subnet_IP);
      Serial.print("DNS1: "); Serial.println(dns1_IP);

      wifiManager.setSTAStaticIPConfig(local_IP, gateway_IP, subnet_IP, dns1_IP);
    } else {
      Serial.println("Invalid static IP configuration, using DHCP");
    }
  }
}

// ========== Manual WiFi Connection ==========
bool connectManualWiFi(const char* ssid, const char* password) {
  if (displayAvailable) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(10, 20);
    display.println("Connecting to");
    display.setCursor(10, 35);
    display.println(ssid);
    display.display();
  }

  WiFi.mode(WIFI_STA);

  // Apply static IP configuration if enabled
  if (settings.useStaticIP) {
    IPAddress local_IP, gateway_IP, subnet_IP, dns1_IP, dns2_IP;

    if (local_IP.fromString(settings.staticIP) &&
        gateway_IP.fromString(settings.gateway) &&
        subnet_IP.fromString(settings.subnet) &&
        dns1_IP.fromString(settings.dns1)) {

      dns2_IP.fromString(settings.dns2);

      Serial.println("Configuring Static IP for manual WiFi...");
      if (!WiFi.config(local_IP, gateway_IP, subnet_IP, dns1_IP, dns2_IP)) {
        Serial.println("Static IP configuration failed!");
      }
    } else {
      Serial.println("Invalid static IP configuration, using DHCP");
    }
  }

  WiFi.begin(ssid, password);

  int attempts = 0;
  int maxAttempts = 30;

  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts) {
    delay(1000);
    attempts++;

    if (displayAvailable && attempts % 5 == 0) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(10, 20);
      display.println("Connecting...");
      display.setCursor(10, 35);
      display.print("Attempt: ");
      display.print(String(attempts).c_str());
      display.print("/");
      display.println(String(maxAttempts).c_str());
      display.display();
    }
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("WiFi Connection Failed!");
    return false;
  }
}

// ========== Known WiFi Networks (multi-SSID) ==========
// WiFiManager only remembers one network. To let the stick move between
// locations, keep up to WIFI_NET_MAX networks (most recently used first) in the
// same "pcmonitor" NVS namespace and try them all at boot. Stored in the same
// namespace on purpose: the web UI factory reset already wipes it.
#define WIFI_NET_MAX 4
static String wifiNetSsid[WIFI_NET_MAX];
static String wifiNetPass[WIFI_NET_MAX];
static int wifiNetCount = 0;
static int wifiNextAttempt = 0;

static void loadKnownWiFiNetworks() {
  wifiNetCount = 0;
  preferences.begin("pcmonitor", true);
  uint8_t stored = preferences.getUChar("wfN", 0);
  if (stored > WIFI_NET_MAX) stored = WIFI_NET_MAX;
  for (uint8_t i = 0; i < stored; i++) {
    String ssid = preferences.getString(("wfS" + String(i)).c_str(), "");
    String pass = preferences.getString(("wfP" + String(i)).c_str(), "");
    if (ssid.isEmpty()) continue;
    wifiNetSsid[wifiNetCount] = ssid;
    wifiNetPass[wifiNetCount] = pass;
    wifiNetCount++;
  }
  preferences.end();
  Serial.printf("Known WiFi networks: %d\n", wifiNetCount);
}

static void rememberWiFiNetwork(const String &ssid, const String &pass) {
  if (ssid.isEmpty()) return;

  int known = -1;
  for (int i = 0; i < wifiNetCount; i++) {
    if (wifiNetSsid[i] == ssid) {
      known = i;
      break;
    }
  }
  // psk() is empty for an open network; keep what was stored for this SSID.
  String keepPass = (known >= 0) ? wifiNetPass[known] : pass;

  // Rebuild with the network that just worked at the front: newest first is
  // the one most likely to be used again at the next boot.
  String ssids[WIFI_NET_MAX];
  String passes[WIFI_NET_MAX];
  int n = 0;
  ssids[n] = ssid;
  passes[n] = keepPass;
  n++;
  for (int i = 0; i < wifiNetCount && n < WIFI_NET_MAX; i++) {
    if (i == known) continue;
    ssids[n] = wifiNetSsid[i];
    passes[n] = wifiNetPass[i];
    n++;
  }

  wifiNetCount = n;
  for (int i = 0; i < n; i++) {
    wifiNetSsid[i] = ssids[i];
    wifiNetPass[i] = passes[i];
  }

  preferences.begin("pcmonitor", false);
  preferences.putUChar("wfN", n);
  for (int i = 0; i < n; i++) {
    preferences.putString(("wfS" + String(i)).c_str(), ssids[i]);
    preferences.putString(("wfP" + String(i)).c_str(), passes[i]);
  }
  preferences.end();
  Serial.printf("Saved WiFi network '%s' (%d known)\n", ssid.c_str(), n);
}

// WiFiManager applies a configured static IP inside its own connect path. The
// multi-network path bypasses it, so apply the same config here.
static void applyStaticIPToWiFi() {
  if (!settings.useStaticIP) return;
  IPAddress ip, gw, sn, dns1, dns2;
  if (ip.fromString(settings.staticIP) && gw.fromString(settings.gateway) &&
      sn.fromString(settings.subnet) && dns1.fromString(settings.dns1)) {
    if (!dns2.fromString(settings.dns2)) dns2 = dns1;
    WiFi.config(ip, gw, sn, dns1, dns2);
  }
}

// Connect and wait for DHCP, not just association: WiFi.status() reports
// WL_CONNECTED before the lease arrives, which used to let boot continue with
// 0.0.0.0 and an mDNS that could never start.
static bool connectToKnownWiFi(const String &ssid, const String &pass,
                               uint32_t timeoutMs) {
  Serial.printf("Trying WiFi '%s'...\n", ssid.c_str());
  WiFi.disconnect(false, false);
  delay(50);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  while (millis() - start < timeoutMs) {
    wl_status_t st = WiFi.status();
    if (st == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
      return true;
    }
    if (st == WL_NO_SSID_AVAIL || st == WL_CONNECT_FAILED) break;
    delay(100);
  }
  WiFi.disconnect(false, false);
  delay(50);
  return false;
}

// Scan once, then try saved networks that are actually in range. maxTries=1 is
// used by the periodic reconnect so one loop iteration stays short enough for
// the 15 s task watchdog; boot tries every present network.
static bool connectKnownWiFiNetworks(uint32_t timeoutMs, int maxTries) {
  if (wifiNetCount == 0) return false;
  WiFi.mode(WIFI_STA);
  applyStaticIPToWiFi();

  Serial.println("Scanning for known WiFi networks...");
  int found = WiFi.scanNetworks();
  bool present[WIFI_NET_MAX] = {false};
  int presentCount = 0;
  for (int i = 0; i < wifiNetCount; i++) {
    for (int j = 0; j < found; j++) {
      if (WiFi.SSID(j) == wifiNetSsid[i]) {
        present[i] = true;
        presentCount++;
        break;
      }
    }
  }
  WiFi.scanDelete();

  if (presentCount == 0) {
    Serial.println("No known WiFi network in range");
    return false;
  }

  if (wifiNextAttempt >= wifiNetCount) wifiNextAttempt = 0;
  int tries = 0;
  for (int k = 0; k < wifiNetCount && tries < maxTries; k++) {
    int i = (wifiNextAttempt + k) % wifiNetCount;
    if (!present[i]) continue;
    tries++;
    wifiNextAttempt = (i + 1) % wifiNetCount;
    if (connectToKnownWiFi(wifiNetSsid[i], wifiNetPass[i], timeoutMs)) {
      Serial.printf("Connected to known network: %s\n", wifiNetSsid[i].c_str());
      return true;
    }
  }
  Serial.println("Could not connect to any known WiFi network");
  return false;
}

// Block until DHCP hands out an address (max 5 s). No-op when already set.
static void waitForIPAddress() {
  if (!(WiFi.getMode() & WIFI_STA)) return;
  unsigned long start = millis();
  while (WiFi.status() == WL_CONNECTED &&
         WiFi.localIP() == IPAddress(0, 0, 0, 0) &&
         millis() - start < 5000) {
    delay(100);
  }
}

// ========== Network Initialization ==========
void initNetwork() {
  // Apply static IP if configured
  applyStaticIP();

  // Configure WiFiManager
  wifiManager.setConnectTimeout(30);
  wifiManager.setConfigPortalTimeout(180);
  wifiManager.setAPCallback(configModeCallback);
  wifiManager.setSaveConfigCallback(saveConfigCallback);
  wifiManager.setDebugOutput(false);

#if IMPROV_SETUP_ENABLED
  // Run the config portal non-blocking so we can pump the Improv-Serial
  // listener in parallel (the web-flasher "Configure WiFi" path). setup() still
  // blocks here until WiFi connects or the portal times out - see the loop
  // below - so the rest of boot behaves exactly as before.
  wifiManager.setConfigPortalBlocking(false);
#endif

  bool connected = false;

  // Try every network remembered from earlier sessions (newest first). This is
  // what makes moving the stick between home/office work without re-entering
  // credentials. WiFiManager's single saved network is the fallback below.
  loadKnownWiFiNetworks();
  if (wifiNetCount > 0) {
    if (displayAvailable) displayConnecting();
    connected = connectKnownWiFiNetworks(6000, WIFI_NET_MAX);
  }

  if (!connected) {
    connected = (strlen(AP_PASSWORD) > 0)
      ? wifiManager.autoConnect(AP_NAME, AP_PASSWORD)
      : wifiManager.autoConnect(AP_NAME);
  }

#if IMPROV_SETUP_ENABLED
  if (!connected) {
    // autoConnect() started the captive portal (non-blocking). On genuinely
    // fresh devices (no stored SSID) also open an Improv-Serial window so a
    // browser that just flashed via the web flasher can push credentials over
    // USB. Returning users who only mistyped a password get the AP portal
    // alone - they need to fix what they typed, not a serial dialog over a
    // port that may not even be connected anymore.
    bool freshDevice = !wifiManager.getWiFiIsSaved();
    if (freshDevice) {
      improvSetupBegin(IMPROV_SETUP_WINDOW_MS);
    }

    while (!connected && wifiManager.getConfigPortalActive()) {
      // Service the captive portal (DNS + web server).
      if (wifiManager.process()) {
        connected = true;
        break;
      }
      // Service Improv-Serial. On success the library has already saved the
      // credentials and connected STA, so restart for a clean STA-only boot.
      if (freshDevice && improvSetupTick()) {
        Serial.println("Improv: credentials received, restarting");
        Serial.flush();
        delay(200);  // let the response reach the browser before reset
        ESP.restart();
      }
      delay(5);
    }
    improvSetupEnd();
  }
#endif

  if (!connected) {
    Serial.println("Failed to connect and hit timeout");
    if (displayAvailable) {
      display.clearDisplay();
      display.setCursor(10, 20);
      display.println("WiFi Timeout!");
      display.setCursor(10, 35);
      display.println("Restarting...");
      display.display();
    }
    delay(3000);
    ESP.restart();
  }

  Serial.println("WiFi Connected!");
  waitForIPAddress();
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Keep the network that worked (also covers credentials just typed into the
  // config portal) so the next boot can skip the portal.
  rememberWiFiNetwork(WiFi.SSID(), WiFi.psk());

  // Set WiFi TX power for connected operation (full range by default; lower via
  // WIFI_STA_TX_POWER in user_config.h if a clone board brownouts/drops STA).
  WiFi.setTxPower(WIFI_STA_TX_POWER);

  // Start UDP listener
  beginStatsUdp();

  // Start mDNS for app discovery
  initMDNS();
}

// ========== mDNS Service Discovery ==========
void initMDNS() {
  MDNS.end();  // Stop any previous mDNS instance
  if (MDNS.begin(settings.deviceName)) {
    MDNS.addService("http", "tcp", 80);
    MDNS.addServiceTxt("http", "tcp", "version", FIRMWARE_VERSION);
    MDNS.addServiceTxt("http", "tcp", "model", "SmallOLED");
    MDNS.addServiceTxt("http", "tcp", "mac", WiFi.macAddress().c_str());
    Serial.printf("mDNS started: %s.local\n", settings.deviceName);
  } else {
    Serial.println("mDNS failed to start");
  }
}

// ========== NTP Functions ==========
void applyTimezone() {
  // NTP servers: use configured values, falling back to compiled defaults when
  // empty. Secondary is optional - pass nullptr so SNTP skips a blank slot.
  const char* ntp1 = strlen(settings.ntpServer1) > 0 ? settings.ntpServer1
                                                      : NTP_SERVER_PRIMARY;
  const char* ntp2 = strlen(settings.ntpServer2) > 0 ? settings.ntpServer2
                                                      : nullptr;

  // If timezone string is set, use automatic DST with configTzTime()
  if (strlen(settings.timezoneString) > 0) {
    configTzTime(settings.timezoneString, ntp1, ntp2);
    Serial.printf("Timezone set (automatic DST): %s\n", settings.timezoneString);
  }
  else {
    // Fallback: Try to map old GMT offset to default timezone
    const char* defaultTz = getDefaultTimezoneForOffset(settings.gmtOffset);
    if (defaultTz != nullptr) {
      configTzTime(defaultTz, ntp1, ntp2);
      Serial.printf("Auto-detected timezone: %s\n", defaultTz);
    }
    else {
      // Ultimate fallback: Manual offset without DST
      int gmtOffset_sec = settings.gmtOffset * 60;
      configTime(gmtOffset_sec, 0, ntp1, ntp2);
      Serial.printf("Manual offset (no DST): GMT%+d\n", settings.gmtOffset / 60);
    }
  }
  Serial.printf("NTP servers: %s, %s\n", ntp1, ntp2 ? ntp2 : "(none)");
}

void initNTP() {
  applyTimezone();
  ntpSynced = false;

  if (displayAvailable) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(10, 20);
    display.println("Syncing time...");
    display.display();
  }

  struct tm timeinfo;
  for (int i = 0; i < 30; i++) {
    if (getLocalTime(&timeinfo, 100)) {
      if (timeinfo.tm_year > 120) {
        ntpSynced = true;
        lastNtpSyncTime = millis();
        Serial.println("NTP time synchronized successfully");
        break;
      }
    }
    delay(100);
  }

  if (!ntpSynced) {
    Serial.println("NTP sync pending, will retry in background");
  }
}

// ========== WiFi Reconnection Handling ==========
// Reconnection interval in milliseconds (try every 30 seconds)
#define WIFI_RECONNECT_INTERVAL 30000

void handleWiFiReconnection() {
  static unsigned long lastReconnectAttempt = 0;

  if (WiFi.status() != WL_CONNECTED) {
    // Update global flag for icon display
    wifiConnected = false;
    metricData.online = false;

    if (wifiDisconnectTime == 0) {
      wifiDisconnectTime = millis();
      Serial.println("WiFi disconnected");
    }

    // Periodic reconnection attempt every 30 seconds
    unsigned long currentMillis = millis();
    if (currentMillis - lastReconnectAttempt > WIFI_RECONNECT_INTERVAL) {
      Serial.println("Attempting WiFi reconnection...");
      // Try every remembered network, not just the last one: after moving the
      // stick the previous AP may be gone while another saved one is in range.
      if (wifiNetCount > 0) {
        connectKnownWiFiNetworks(5000, 1);
      } else {
        WiFi.reconnect();
      }
      lastReconnectAttempt = currentMillis;
    }

    // NOTE: Auto-reboot removed - device continues as clock-only
    // NOTE: Display drawing removed - clock functions show small icon instead
  } else {
    // WiFi is connected
    wifiConnected = true;

    if (wifiDisconnectTime != 0) {
      Serial.println("WiFi reconnected successfully!");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      wifiDisconnectTime = 0;
      ntpSynced = false;  // Force NTP resync after reconnection
      applyTimezone();    // Restart SNTP client and reapply timezone
      beginStatsUdp();    // Re-initialize UDP socket (old fd is stale)
      initMDNS();         // Re-register mDNS after reconnection
    }
  }
}

// ========== UDP Packet Handling ==========
void beginStatsUdp() {
  udp.stop();
  udp.begin(settings.udpPort);
  Serial.print("UDP listening on port ");
  Serial.println(settings.udpPort);
}

void handleUDP() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    static char buffer[2048];

    // Check size BEFORE reading to avoid processing truncated data
    if (packetSize > (int)sizeof(buffer) - 1) {
      Serial.printf("ERROR: Packet %d bytes exceeds buffer %d bytes, discarding.\n",
                    packetSize, (int)sizeof(buffer));
      udp.flush();
      return;  // Don't update lastReceived for bad packets
    }

    int len = udp.read(buffer, sizeof(buffer) - 1);
    if (len > 0) {
      buffer[len] = '\0';

      // Binary spectrum packets ("FFT1" + 32 bands, optionally + 128 waveform
      // samples) arrive at ~25 Hz - take the fast path with no JSON parse and
      // no serial logging. Returning here is not an optimisation: lastReceived
      // below is stamped unconditionally, so falling through would keep
      // metricData.online true for as long as music is playing, and the device
      // would show stale stats long after the PC went away.
      if (vizIngest((const uint8_t *)buffer, len)) {
        return;
      }

      Serial.print("UDP packet: ");
      Serial.print(packetSize);
      Serial.print(" bytes, read: ");
      Serial.print(len);
      Serial.println(" bytes");

      parseStats(buffer);
      lastReceived = millis();
    }
  }
}

// ========== Stats Parsing ==========
void parseStatsV2(JsonDocument& doc) {
  // Parse status code (1=OK, 2=API error, 3=LHM not running, etc.)
  uint8_t newStatus = doc["status"] | STATUS_OK;

  if (newStatus != metricData.status) {
    // Status changed - log it
    switch (newStatus) {
      case STATUS_OK:
        Serial.println("Status: LHM OK");
        break;
      case STATUS_API_ERROR:
        Serial.println("Status: LHM API error - check REST API");
        break;
      case STATUS_LHM_NOT_RUNNING:
        Serial.println("Status: LHM not running!");
        break;
      case STATUS_LHM_STARTING:
        Serial.println("Status: LHM starting up...");
        break;
      default:
        Serial.printf("Status: Unknown error (%d)\n", newStatus);
        break;
    }
  }
  metricData.status = newStatus;

  const char* ts = doc["timestamp"];
  if (newStatus == STATUS_OK && ts && strlen(ts) > 0) {
    // Only stamp "Last OK" when status is healthy. Otherwise psutil metrics
    // (CPU/RAM/Disk) still send a fresh timestamp while LHM is down, which
    // would make the error screen's "Last OK" track the current time.
    strncpy(metricData.timestamp, ts, 5);
    metricData.timestamp[5] = '\0';
  } else if (!(ts && strlen(ts) > 0)) {
    // Empty timestamp signals stale data from Python script (LHM may be down)
    // Keep the previous timestamp - don't overwrite with empty
    Serial.println("Warning: Empty timestamp received (LHM may be recovering)");
  }

  JsonArray metricsArray = doc["metrics"];
  metricData.count = 0;

  for (JsonObject metricObj : metricsArray) {
    if (metricData.count >= MAX_METRICS) break;

    Metric& m = metricData.metrics[metricData.count];

    m.id = metricObj["id"] | 0;

    const char* name = metricObj["name"];
    if (name) {
      strncpy(m.name, name, METRIC_NAME_LEN - 1);
      m.name[METRIC_NAME_LEN - 1] = '\0';
      trimTrailingSpaces(m.name);
    }

    const char* unit = metricObj["unit"];
    if (unit) {
      strncpy(m.unit, unit, METRIC_UNIT_LEN - 1);
      m.unit[METRIC_UNIT_LEN - 1] = '\0';
    }

    m.value = metricObj["value"] | 0;

    if (m.id > 0 && m.id <= MAX_METRICS) {
      bool nameMatches = (settings.metricNames[m.id - 1][0] == '\0' ||
                          strcmp(settings.metricNames[m.id - 1], m.name) == 0);

      if (nameMatches) {
        if (settings.metricLabels[m.id - 1][0] != '\0') {
          strncpy(m.label, settings.metricLabels[m.id - 1], METRIC_NAME_LEN - 1);
          m.label[METRIC_NAME_LEN - 1] = '\0';
        } else {
          strncpy(m.label, m.name, METRIC_NAME_LEN - 1);
          m.label[METRIC_NAME_LEN - 1] = '\0';
        }

        m.displayOrder = settings.metricOrder[m.id - 1];
        m.companionId = settings.metricCompanions[m.id - 1];
        m.position = settings.metricPositions[m.id - 1];
        m.barPosition = settings.metricBarPositions[m.id - 1];
        m.barMin = settings.metricBarMin[m.id - 1];
        m.barMax = settings.metricBarMax[m.id - 1];
        m.barWidth = settings.metricBarWidths[m.id - 1];
        m.barOffsetX = settings.metricBarOffsets[m.id - 1];

        strncpy(settings.metricNames[m.id - 1], m.name, METRIC_NAME_LEN - 1);
        settings.metricNames[m.id - 1][METRIC_NAME_LEN - 1] = '\0';
      } else {
        Serial.printf("Metric ID %d name changed: '%s' -> '%s', using defaults\n",
                      m.id, settings.metricNames[m.id - 1], m.name);

        strncpy(m.label, m.name, METRIC_NAME_LEN - 1);
        m.label[METRIC_NAME_LEN - 1] = '\0';
        m.displayOrder = metricData.count;
        m.companionId = 0;
        m.position = 255;
        m.barPosition = 255;
        m.barMin = 0;
        m.barMax = 100;
        m.barWidth = 60;
        m.barOffsetX = 0;

        strncpy(settings.metricNames[m.id - 1], m.name, METRIC_NAME_LEN - 1);
        settings.metricNames[m.id - 1][METRIC_NAME_LEN - 1] = '\0';
        settings.metricLabels[m.id - 1][0] = '\0';
      }
    } else {
      strncpy(m.label, m.name, METRIC_NAME_LEN - 1);
      m.label[METRIC_NAME_LEN - 1] = '\0';
      m.displayOrder = metricData.count;
      m.companionId = 0;
      m.position = 255;
      m.barPosition = 255;
      m.barMin = 0;
      m.barMax = 100;
      m.barWidth = 60;
      m.barOffsetX = 0;
    }

    metricData.count++;
  }

  metricData.online = true;

  Serial.print("Received ");
  Serial.print(metricData.count);
  Serial.print(" metrics, ");
  int visibleCount = 0;
  for (int i = 0; i < metricData.count; i++) {
    if (metricData.metrics[i].position != 255) visibleCount++;
  }
  Serial.print(visibleCount);
  Serial.println(" visible (position assigned)");
}

void parseStats(const char* json) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, json);

  if (error) {
    Serial.print("JSON parse error: ");
    Serial.println(error.c_str());
    return;
  }

  parseStatsV2(doc);
}

// ========== Display Status Screens ==========
void displaySetupInstructions() {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(20, 0);
  display.println("WiFi Setup");
  display.drawLine(0, 10, 128, 10, DISPLAY_WHITE);

  display.setCursor(0, 14);
  display.println("1.Connect to WiFi:");

  display.setCursor(0, 26);
  display.print("  ");
  display.println(AP_NAME);

  display.setCursor(0, 38);
  if (strlen(AP_PASSWORD) > 0) {
    display.print("  Pass: ");
    display.println(AP_PASSWORD);
  } else {
    display.println("  (no password)");
  }

  display.setCursor(0, 50);
  display.println("2.Open 192.168.4.1");

  display.display();
}

#if QR_SETUP_ENABLED
void displayQRCodeSetup() {
  // WiFi QR format: open AP uses T:nopass, secured uses T:WPA
  char qrData[80];
  if (strlen(AP_PASSWORD) > 0) {
    snprintf(qrData, sizeof(qrData), "WIFI:T:WPA;S:%s;P:%s;;", AP_NAME, AP_PASSWORD);
  } else {
    snprintf(qrData, sizeof(qrData), "WIFI:T:nopass;S:%s;;", AP_NAME);
  }

  // QR Version 3 = 29x29 modules, fits 53 alphanumeric chars with ECC_LOW
  QRCode qrcode;
  uint8_t qrcodeBytes[qrcode_getBufferSize(3)];
  qrcode_initText(&qrcode, qrcodeBytes, 3, ECC_LOW, qrData);

  display.clearDisplay();

  // Layout: text on left, QR code on right
  // QR: 29x29 modules * 2px = 58x58 pixels, right-aligned, vertically centered
  const uint8_t qrSize = qrcode.size;       // 29 for Version 3
  const uint8_t pixelSize = 2;              // 2x2 pixels per module
  const uint8_t qrDisplaySize = qrSize * pixelSize;  // 58 pixels
  const uint8_t qrX = SCREEN_WIDTH - qrDisplaySize - 1;  // right side with 1px margin
  const uint8_t qrY = (SCREEN_HEIGHT - qrDisplaySize) / 2;  // vertically centered

  // Draw QR code
  for (uint8_t y = 0; y < qrSize; y++) {
    for (uint8_t x = 0; x < qrSize; x++) {
      if (qrcode_getModule(&qrcode, x, y)) {
        display.fillRect(qrX + (x * pixelSize), qrY + (y * pixelSize),
                         pixelSize, pixelSize, DISPLAY_WHITE);
      }
    }
  }

  // Text labels on the left side (68px available, ~11 chars at 6px each)
  display.setTextSize(1);
  display.setCursor(0, 4);
  display.println("Scan QR");
  display.setCursor(0, 14);
  display.println("to join");
  display.setCursor(0, 24);
  display.println("WiFi");

  display.setCursor(0, 42);
  display.println("Open:");
  display.setCursor(0, 52);
  display.println("192.168.4.1");

  display.display();
}
#endif

void displayConnecting() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(20, 25);
  display.println("Connecting to");
  display.setCursor(30, 40);
  display.println("WiFi...");
  display.display();
}

void displayConnected() {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(25, 4);
  display.println("Connected!");

  display.setCursor(8, 18);
  display.println("IP (for Python):");

  String ip = WiFi.localIP().toString();
  int ip_width = ip.length() * 6;
  int ip_x = (SCREEN_WIDTH - ip_width) / 2;
  display.setCursor(ip_x, 30);
  display.println(ip.c_str());

  display.drawLine(0, 42, 128, 42, DISPLAY_WHITE);

  display.setCursor(4, 48);
  display.println("Open IP in browser");
  display.setCursor(12, 56);
  display.println("to change settings");

  display.display();
}

void displayErrorStatus(uint8_t status) {
  display.clearDisplay();
  display.setTextSize(1);

  // Header with warning
  display.setCursor(30, 0);
  display.println("PC MONITOR");
  display.drawLine(0, 10, 128, 10, DISPLAY_WHITE);

  // Status icon (exclamation mark in box)
  display.drawRect(4, 16, 20, 20, DISPLAY_WHITE);
  display.setTextSize(2);
  display.setCursor(10, 18);
  display.print("!");
  display.setTextSize(1);

  // Status message
  display.setCursor(30, 18);
  switch (status) {
    case STATUS_API_ERROR:
      display.println("LHM API Error");
      display.setCursor(30, 28);
      display.println("Check REST API");
      break;
    case STATUS_LHM_NOT_RUNNING:
      display.println("LHM Not Running");
      display.setCursor(30, 28);
      display.println("Start LHM app");
      break;
    case STATUS_LHM_STARTING:
      display.println("LHM Starting");
      display.setCursor(30, 28);
      display.println("Please wait...");
      break;
    default:
      display.println("Unknown Error");
      display.setCursor(30, 28);
      display.print("Code: ");
      display.println(status);
      break;
  }

  display.drawLine(0, 42, 128, 42, DISPLAY_WHITE);

  // Show timestamp if available
  if (metricData.timestamp[0] != '\0') {
    display.setCursor(4, 48);
    display.print("Last OK: ");
    display.println(metricData.timestamp);
  }

  // Show IP for reference
  display.setCursor(4, 56);
  display.print("IP: ");
  display.println(WiFi.localIP().toString().c_str());

  display.display();
}
