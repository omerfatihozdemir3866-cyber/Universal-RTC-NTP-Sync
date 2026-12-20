#define UTC_OFFSET_MINUTES 180                // Display only: Türkiye UTC+3 = 180, UTC = 0
// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
// Writes UTC on startup and every 24 hours. Only writes after a fresh NTP response.
#include <UniversalRtcNtp.h>
#include <WiFi.h>
#include "LocalTime.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"
#endif

bool getNetworkTime() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    const uint32_t started = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) delay(100);
  }
  return WiFi.status() == WL_CONNECTED && rtcntp::syncNetwork();
}

// Select exactly one driver. Never guess the chip at address 0x68.
// Alternatives: rtcntp::Ds1307, rtcntp::Pcf8563, rtcntp::Pcf8523.
// For DS1302 use rtcntp::Ds1302 rtc(10, 9, 8); and omit Wire.begin().
rtcntp::Ds3231 rtc;
rtcntp::Sync clockSync(rtc);

#include "BackupCheck.h"
void setup() {
  Serial.begin(115200);
  Wire.begin();
  checkBackup(rtc);
}

void loop() {
  static bool synced = false;
  static uint32_t lastSync = 0;
  if (!synced || millis() - lastSync >= 86400000UL) {
    if (!rtc.begin() || !getNetworkTime() || !clockSync.sync()) {
      Serial.println("Check module, Wi-Fi and NTP. Retrying in 30 s.");
      delay(30000);
      return;
    }
    synced = true;
    lastSync = millis();
  }
  rtcntp::DateTime t;
  if (rtc.read(t)) {
    printLocalAndUtc(t.epoch());
    Serial.println();
  } else Serial.println("RTC read failed");
  delay(1000);
}
