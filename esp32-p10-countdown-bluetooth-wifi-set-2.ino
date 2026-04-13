#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <Preferences.h>
#include "DMD32.h"
#include "fonts/Arial_black_16.h"

// Panel Configuration
#define PANELS_X 2
#define PANELS_Y 1
#define COUNTDOWN_SECONDS (36 * 60 * 60)  // 36 hours

// Default WiFi Credentials
const char *defaultSSID = "YOUR_WIFI_SSID";
const char *defaultPassword = "YOUR_WIFI_PASSWORD";

// DMD Setup
DMD dmd(PANELS_X, PANELS_Y);

// Preferences
Preferences preferences;

// Countdown State
time_t startTime = 0;
bool isRunning = false;
bool showZero = true;
unsigned long lastBlink = 0;
bool shouldReset = false;

// Timer for refreshing DMD display
hw_timer_t *timer = NULL;

// HC-05 Bluetooth using Serial2
#define BT_RX 16
#define BT_TX 17
#define BT_BAUD 9600

bool btCommandPending = false;
String btCommand = "";

// Custom WiFi credentials
String wifiSSID = "";
String wifiPassword = "";
bool customWiFiConfigured = false;

// Display refresh interrupt
void IRAM_ATTR triggerScan() {
  dmd.scanDisplayBySPI();
}

void setupWiFi() {
  preferences.begin("wifi", false);
  wifiSSID = preferences.getString("ssid", "");
  wifiPassword = preferences.getString("password", "");
  preferences.end();

  if (wifiSSID != "" && wifiPassword != "") {
    customWiFiConfigured = true;
  } else {
    wifiSSID = defaultSSID;
    wifiPassword = defaultPassword;
  }

  Serial.print("Connecting to WiFi: ");
  Serial.println(wifiSSID);
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
  } else {
    Serial.println("\nWiFi Connection Failed!");
  }
}

void syncTime() {
  configTime(0, 0, "pool.ntp.org");
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    delay(1000);
  }
  Serial.println("Time synchronized");
}

void loadStoredTime() {
  preferences.begin("timer", false);
  startTime = preferences.getULong("startTime", 0);
  preferences.end();
  if (startTime > 0) isRunning = true;
}

void storeStartTime(time_t timeVal) {
  timerAlarmDisable(timer);
  preferences.begin("timer", false);
  preferences.putULong("startTime", timeVal);
  preferences.end();
  timerAlarmEnable(timer);
}

void safeClearStoredTime() {
  timerAlarmDisable(timer);
  preferences.begin("timer", false);
  preferences.remove("startTime");
  preferences.end();
  timerAlarmEnable(timer);
}

void dmdTime(time_t remaining) {
  int hours = remaining / 3600;
  int minutes = (remaining % 3600) / 60;
  int seconds = remaining % 60;

  char timeStr[10];
  snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", hours, minutes, seconds);

  dmd.clearScreen(true);
  dmd.selectFont(Arial_Black_16);
  dmd.drawString(1, 0, timeStr, strlen(timeStr), GRAPHICS_NORMAL);
}

void blinkZero() {
  if (millis() - lastBlink >= 500) {
    lastBlink = millis();
    showZero = !showZero;
    dmd.clearScreen(true);
    if (showZero) {
      dmd.selectFont(Arial_Black_16);
      dmd.drawString(1, 0, "00:00:00", 8, GRAPHICS_NORMAL);
    }
  }
}

void sendBTMessage(const String &msg) {
  Serial2.println(msg);
}

void processCommand(String command) {
  command.trim();

  if (command.equalsIgnoreCase("START")) {
    if (!isRunning) {
      startTime = time(nullptr);
      storeStartTime(startTime);
      isRunning = true;
      Serial.println("Countdown Started!");
      sendBTMessage("Countdown Started!");
    } else {
      Serial.println("Countdown already running.");
      sendBTMessage("Countdown already running.");
    }

  } else if (command.equalsIgnoreCase("STOP")) {
    isRunning = false;
    Serial.println("Countdown Stopped!");
    sendBTMessage("Countdown Stopped!");

  } else if (command.equalsIgnoreCase("RESET")) {
    isRunning = false;
    startTime = 0;
    shouldReset = true;
    Serial.println("Countdown Reset!");
    sendBTMessage("Countdown Reset!");

  } else if (command.startsWith("WIFI ")) {
    String creds = command.substring(5);
    int sep = creds.indexOf(',');
    if (sep > 0) {
      String newSSID = creds.substring(0, sep);
      String newPassword = creds.substring(sep + 1);

      newSSID.trim();
      newPassword.trim();

      preferences.begin("wifi", false);
      preferences.putString("ssid", newSSID);
      preferences.putString("password", newPassword);
      preferences.end();

      wifiSSID = newSSID;
      wifiPassword = newPassword;
      customWiFiConfigured = true;

      sendBTMessage("WiFi credentials updated. Reboot ESP to apply.");
      Serial.println("WiFi credentials updated.");
    } else {
      sendBTMessage("Invalid format. Use: WIFI ssid,password");
    }

  } else if (command.equalsIgnoreCase("CLEARWIFI")) {
    preferences.begin("wifi", false);
    preferences.remove("ssid");
    preferences.remove("password");
    preferences.end();

    wifiSSID = defaultSSID;
    wifiPassword = defaultPassword;
    customWiFiConfigured = false;

    Serial.println("WiFi credentials cleared.");
    sendBTMessage("WiFi credentials cleared. Reboot to use defaults.");

  } else if (command.equalsIgnoreCase("SSID VIEW")) {
    String activeSSID = customWiFiConfigured ? wifiSSID : String(defaultSSID);
    sendBTMessage("Current SSID: " + activeSSID);
    Serial.println("Current SSID: " + activeSSID);

  } else {
    Serial.println("Unknown Command.");
    sendBTMessage("Unknown Command.");
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(BT_BAUD, SERIAL_8N1, BT_RX, BT_TX);

  setupWiFi();
  syncTime();
  loadStoredTime();

  uint8_t cpuClock = ESP.getCpuFreqMHz();
  timer = timerBegin(0, cpuClock, true);
  timerAttachInterrupt(timer, &triggerScan, true);
  timerAlarmWrite(timer, 300, true);
  timerAlarmEnable(timer);

  dmd.clearScreen(true);
  Serial.println("ESP32 Countdown Timer Ready!");
}

void loop() {
  if (isRunning) {
    time_t currentTime = time(nullptr);
    time_t elapsed = currentTime - startTime;
    if (elapsed >= COUNTDOWN_SECONDS) {
      blinkZero();
    } else {
      dmdTime(COUNTDOWN_SECONDS - elapsed);
    }
  } else {
    if (startTime == 0) {
      dmdTime(COUNTDOWN_SECONDS);
    }
  }

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    processCommand(cmd);
  }

  if (Serial2.available()) {
    btCommand = Serial2.readStringUntil('\n');
    btCommandPending = true;
  }

  if (btCommandPending) {
    processCommand(btCommand);
    btCommandPending = false;
    btCommand = "";
  }

  if (shouldReset) {
    safeClearStoredTime();
    dmdTime(COUNTDOWN_SECONDS);
    shouldReset = false;
  }

  delay(100);
}
