// SPDX-License-Identifier: MIT
#include "Registers.h"

namespace rtcntp {
using detail::bcd;
uint8_t I2cClock::address() const { return model_ == Model::PCF_8563 ? 0x51 : 0x68; }
uint8_t I2cClock::base() const {
  if (model_ == Model::PCF_8563) return 2;
  if (model_ == Model::PCF_8523) return 3;
  return 0;
}

bool I2cClock::begin() {
  bus_.beginTransmission(address());
  return bus_.endTransmission() == 0;
}

bool I2cClock::fetch(uint8_t reg, uint8_t *bytes, size_t n) {
  bus_.beginTransmission(address());
  const bool queued = bus_.write(reg) == 1;
  if (bus_.endTransmission(!queued) != 0 || !queued) return false;
  if (bus_.requestFrom(address(), n, true) != n) return false;
  for (size_t i = 0; i < n; ++i) {
    int b = bus_.read();
    if (b < 0) return false;
    bytes[i] = uint8_t(b);
  }
  return true;
}

bool I2cClock::store(uint8_t reg, const uint8_t *bytes, size_t n) {
  bus_.beginTransmission(address());
  const bool queued = bus_.write(reg) == 1 && bus_.write(bytes, n) == n;
  return bus_.endTransmission() == 0 && queued;
}

bool I2cClock::update(uint8_t reg, uint8_t clearBits, uint8_t setBits) {
  uint8_t prev;
  if (!fetch(reg, &prev, 1)) return false;
  const uint8_t next = (prev & ~clearBits) | setBits;
  return next == prev || store(reg, &next, 1);
}

bool I2cClock::read(DateTime &utc) {
  uint8_t r[7], control = 0;
  const bool nxp = base() != 0;
  if (nxp && (!fetch(0, &control, 1) || (control & 0x20))) return false;
  if (!fetch(base(), r, sizeof r) || (r[0] & 0x80)) return false;
  if (model_ == Model::DS_3231 && (!fetch(0x0F, &control, 1) || (control & 0x80))) return false;
  if (model_ == Model::DS_3231 || model_ == Model::PCF_8563) {
    if (r[5] & 0x80) return false; // library convention: century bit 0 = 2000s
  }
  const bool twelve = nxp ? (model_ == Model::PCF_8523 && (control & 8)) : (r[2] & 0x40);
  uint8_t hour = r[2] & 0x3f;
  if (twelve) {
    const uint8_t h = detail::decimal(hour & 0x1f);
    if (!h || h > 12) return false;
    hour = bcd((h % 12) + ((hour & 0x20) ? 12 : 0));
  }
  const uint8_t weekday = r[nxp ? 4 : 3] & 7;
  if (nxp ? weekday > 6 : !weekday) return false;
  return detail::decode(utc, r[6], r[5] & 0x1f, r[nxp ? 3 : 4] & 0x3f,
                        hour, r[1] & 0x7f, r[0]);
}

bool I2cClock::write(const DateTime &utc) {
  if (!utc.valid()) return false;
  const uint8_t wd = utc.weekday();
  uint8_t r[] = {bcd(utc.second), bcd(utc.minute), bcd(utc.hour), 0, 0,
                 bcd(utc.month), bcd(utc.year - 2000)};
  if (base()) {
    r[3] = bcd(utc.day);
    r[4] = wd;
    if (model_ == Model::PCF_8523) {
      // Run in 24-hour mode. Preserve crystal load and interrupt settings.
      if (!update(0, 0x78)) return false;
    } else {
      const uint8_t normal = 0;
      if (!store(0, &normal, 1)) return false;
    }
  } else {
    r[3] = wd + 1;
    r[4] = bcd(utc.day);
  }
  if (!store(base(), r, sizeof r)) return false;
  if (model_ == Model::DS_3231) {
    // Clear OSF after setting. Writing ones to A1F/A2F leaves pending alarms unchanged.
    if (!update(0x0E, 0x80) || !update(0x0F, 0x80, 3)) return false;
  }
  DateTime check;
  return read(check) && check.epoch() == utc.epoch();
}
} // namespace rtcntp
