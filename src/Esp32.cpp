// SPDX-License-Identifier: MIT
#include "UniversalRtcNtp.h"
#include "Platform.h"
#include <esp_sntp.h>
#include <esp_timer.h>
#include <sys/time.h>

namespace rtcntp {
namespace platform {
int64_t wallUs() {
  timeval tv = {};
  gettimeofday(&tv, nullptr);
  return int64_t(tv.tv_sec) * 1000000 + tv.tv_usec;
}
int64_t uptimeUs() { return esp_timer_get_time(); }
void pauseMs(uint32_t ms) { delay(ms); }
bool setWall(int64_t us) {
  timeval tv = {};
  tv.tv_sec = us / 1000000;
  tv.tv_usec = us % 1000000;
  return settimeofday(&tv, nullptr) == 0;
}
}
bool syncNetwork(uint32_t timeoutMs, const char *server) {
  if (!server || !*server) return false;
  // Clear a latched completion before starting our own request.
  sntp_get_sync_status();
  configTime(0, 0, server);
  const uint32_t start = millis();
  do {
    if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) return true;
    delay(25);
  } while (millis() - start < timeoutMs);
  return false;
}
} // namespace rtcntp
