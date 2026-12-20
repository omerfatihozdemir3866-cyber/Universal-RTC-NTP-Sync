// SPDX-License-Identifier: MIT
#include "UniversalRtcNtp.h"
#include <math.h>

namespace rtcntp {
namespace {
constexpr int64_t start = 946684800LL; // 2000-01-01 UTC
constexpr int64_t end = 4102444800LL;  // 2100-01-01 UTC
int daysInMonth(int y, int m) {
  static const uint8_t lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  return lengths[m - 1] + (m == 2 && y % 4 == 0);
}
}
bool DateTime::valid() const {
  return year >= 2000 && year < 2100 && month >= 1 && month <= 12 &&
         day >= 1 && day <= daysInMonth(year, month) &&
         hour < 24 && minute < 60 && second < 60;
}
int64_t DateTime::epoch() const {
  if (!valid()) return -1;
  int y = year - 2000;
  int days = y * 365 + (y + 3) / 4 + day - 1;
  for (int m = 1; m < month; ++m) days += daysInMonth(year, m);
  return start + days * 86400LL + hour * 3600 + minute * 60 + second;
}
uint8_t DateTime::weekday() const { return (epoch() / 86400 + 4) % 7; }
bool DateTime::fromEpoch(int64_t seconds, DateTime &out) {
  if (seconds < start || seconds >= end) return false;
  int days = (seconds - start) / 86400;
  uint16_t year = 2000;
  while (days >= 365 + (year % 4 == 0)) {
    days -= 365 + (year % 4 == 0);
    ++year;
  }
  uint8_t month = 1;
  while (days >= daysInMonth(year, month)) {
    days -= daysInMonth(year, month);
    ++month;
  }
  out = {year, month, uint8_t(days + 1), uint8_t(seconds / 3600 % 24),
         uint8_t(seconds / 60 % 60), uint8_t(seconds % 60)};
  return true;
}

Sample Tracker::observe(int64_t offset, int64_t now) {
  if (!started_ || now < firstUs_) {
    firstOffset_ = offset;
    firstUs_ = now;
    started_ = true;
  }
  const int64_t elapsed = now - firstUs_;
  Sample s = {offset, elapsed / 3.6e9, elapsed >= 900000000LL, 0, 0};
  if (s.hasDrift) {
    s.ppm = (double(offset) - firstOffset_) * 1e9 / elapsed;
    s.secondsPerDay = s.ppm * 0.0864;
  }
  return s;
}
double Sample::projectedSeconds(double days) const {
  return hasDrift && days >= 0 ? days * secondsPerDay : NAN;
}
double Sample::resyncHours(double tolerance) const {
  if (!hasDrift || tolerance <= 0 || secondsPerDay == 0) return NAN;
  return 24.0 * tolerance / fabs(secondsPerDay);
}
} // namespace rtcntp
