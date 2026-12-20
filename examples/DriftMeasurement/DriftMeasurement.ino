// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
// Keep Wi-Fi on for a stable reference. No periodic RTC rewrites during the run.
#include <UniversalRtcNtp.h>
#include <WiFi.h>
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
  static bool ready = false;
  if (!ready) {
    if (!rtc.begin() || !getNetworkTime() || !clockSync.sync()) {
      Serial.println("Setup failed. Retrying in 30 s.");
      delay(30000);
      return;
    }
    Serial.println("hours,offset_ms,ppm,seconds_per_day,seconds_30d,seconds_365d,hours_to_1s");
    ready = true;
  }
  rtcntp::Sample s;
  if (clockSync.measure(s)) {
    Serial.printf("%.5f,%lld,", s.hours, (long long)s.offsetMs);
    if (s.hasDrift) {
      Serial.printf("%.3f,%.4f,%.3f,%.3f,%.2f\n", s.ppm, s.secondsPerDay,
                    s.projectedSeconds(30), s.projectedSeconds(365), s.resyncHours(1));
    } else Serial.println(",,,,");
  } else Serial.println("# No usable tick");
  delay(60000);
}
