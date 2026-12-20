// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
// Optional example. Install WiFiManager by tzapu (2.0.17).
// Use a trusted serial console at 115200 to see the temporary setup key.
#include <WiFi.h>
#include <WiFiManager.h>
#include <esp_system.h>
#include "ClockPortal.h"
#include "Retry.h"

#include <UniversalRtcNtp.h>
// Match the actual chip before uploading. For I2C choose Ds3231,
// Ds1307, Pcf8563 or Pcf8523. For DS1302 replace the declaration
// with rtcntp::Ds1302 rtc(10, 9, 8); and remove Wire.begin().
rtcntp::Ds3231 rtc;
rtcntp::Sync clockSync(rtc);

#include "BackupCheck.h"
void startClock() {
  Wire.begin();
  checkBackup(rtc);
  if (rtc.begin() && clockSync.restoreSystemTime()) Serial.println("Restored UTC from RTC");
}

bool updateClock() {
  return rtc.begin() && rtcntp::syncNetwork(8000) && clockSync.sync();
}

void printClock() {
  rtcntp::DateTime t;
  if (rtc.read(t))
    Serial.printf("%04u-%02u-%02u %02u:%02u:%02u UTC\n", unsigned(t.year),
                  unsigned(t.month), unsigned(t.day), unsigned(t.hour),
                  unsigned(t.minute), unsigned(t.second));
  else Serial.println("RTC unavailable");
}

void handleTime(bool online) {
  static uint32_t last = 0, interval = 0;
  if (!online || millis() - last < interval) return;
  const bool ok = updateClock();
  Serial.println(ok ? "NTP synchronized" : "Check NTP and RTC");
  last = millis();
  interval = ok ? 21600000UL : 300000UL;
}

WiFiManager manager;
char setupName[24];
char setupKey[17];

void announcePortal() {
  Serial.printf("Setup Wi-Fi: %s  Temporary key: %s\n", setupName, setupKey);
  Serial.println("Open http://192.168.4.1/ if the setup page does not appear.");
}

void setup() {
  Serial.begin(115200);
  startClock();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  snprintf(setupName, sizeof setupName, "RTC-Clock-Setup-%06X",
           unsigned(ESP.getEfuseMac() & 0xffffffULL));
  snprintf(setupKey, sizeof setupKey, "%08X%08X",
           unsigned(esp_random()), unsigned(esp_random()));
  manager.setDebugOutput(false);
  manager.setConnectTimeout(12);
  manager.setConfigPortalBlocking(false);
  manager.setConfigPortalTimeout(180);
  installClockPortal(manager, setupName);
  manager.autoConnect(setupName, setupKey);
  if (manager.getConfigPortalActive()) announcePortal();
}

void loop() {
  manager.process();
  static uint32_t report = 0;
  if (millis() - report >= 1000UL) {
    report = millis();
    static SavedNetworkRetry retry;
    const bool portal = manager.getConfigPortalActive();
    const bool online = WiFi.status() == WL_CONNECTED;
    if (retry.due(report, portal, online) && manager.getWiFiIsSaved()) {
      WiFi.begin();  // saved station credentials, no new portal or blocking wait
    }
    if (portal) {
      static uint32_t reminder = 0;
      if (millis() - reminder >= 15000UL) {
        reminder = millis();
        announcePortal();
      }
    } else {
      handleTime(online);
    }
    printClock();
  }
  delay(5);
}
