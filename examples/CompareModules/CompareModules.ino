// Non-destructive 24 h benchmark. Pre-set each module to UTC first.
// DS1302 on GPIO 10/9/8, DS3231 at 0x68 and PCF8563 at 0x51.
// Use only one 0x68 chip per bus. Edit the list for your hardware.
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
#include <math.h>

rtcntp::Ds1302 threeWire(10, 9, 8);
rtcntp::Ds3231 precisionClock;
rtcntp::Pcf8563 calendarClock;

struct Entry {
  const char *name;
  rtcntp::Clock &clock;
  rtcntp::Sync sync;
  Entry(const char *n, rtcntp::Clock &c) : name(n), clock(c), sync(c) {}
};
Entry list[] = {{"DS1302", threeWire}, {"DS3231", precisionClock}, {"PCF8563", calendarClock}};

void setup() {
  Serial.begin(115200);
  Wire.begin();
  while (!getNetworkTime()) {
    Serial.println("Waiting for Wi-Fi/NTP");
    delay(30000);
  }
  Serial.println("module,hours,offset_ms,ppm,seconds_per_day");
  for (Entry &e : list) {
    if (!e.clock.begin()) Serial.printf("# %s missing\n", e.name);
  }
}

void loop() {
  double best = INFINITY;
  const char *winner = nullptr;
  int eligible = 0;
  for (Entry &e : list) {
    rtcntp::Sample s;
    if (!e.sync.measure(s)) {
      Serial.printf("# %s unavailable\n", e.name);
      continue;
    }
    Serial.printf("%s,%.5f,%lld,", e.name, s.hours, (long long)s.offsetMs);
    if (s.hasDrift) Serial.printf("%.3f,%.4f\n", s.ppm, s.secondsPerDay);
    else Serial.println(",");
    if (s.hours >= 24) {
      ++eligible;
      if (fabs(s.ppm) < best) {
        winner = e.name;
        best = fabs(s.ppm);
      }
    }
  }
  if (eligible >= 2) Serial.printf("# Lowest observed absolute drift: %s (%.3f ppm)\n", winner, best);
  delay(60000);
}
