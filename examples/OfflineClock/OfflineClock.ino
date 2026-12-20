#define UTC_OFFSET_MINUTES 180                // Display only: Türkiye UTC+3 = 180, UTC = 0
// Set true only on a PCF8523 board wired for standard battery switchover.
// false preserves the current mode. It does not disable an existing backup.
constexpr bool ENABLE_PCF8523_BACKUP = false;
// Run BasicSync first. This example does not start Wi-Fi or write the RTC calendar.
#include <UniversalRtcNtp.h>
#include <time.h>
#include "LocalTime.h"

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
    ready = rtc.begin() && clockSync.restoreSystemTime();
    if (!ready) {
      Serial.println("No valid ticking UTC clock. Check wiring or run BasicSync.");
      delay(5000);
      return;
    }
  }
  printLocalAndUtc(time(nullptr));
  Serial.println();
  delay(1000);
}
