// SPDX-License-Identifier: MIT
#pragma once
#include "UniversalRtcNtp.h"
namespace rtcntp {
namespace detail {
inline uint8_t bcd(uint8_t v) { return (v / 10) * 16 + v % 10; }
inline uint8_t decimal(uint8_t v) {
  return (v & 15) > 9 || (v >> 4) > 9 ? 255 : (v >> 4) * 10 + (v & 15);
}
inline bool decode(DateTime &out, uint8_t yr, uint8_t mo, uint8_t day,
                   uint8_t h, uint8_t m, uint8_t s) {
  DateTime value = {uint16_t(2000 + decimal(yr)), decimal(mo), decimal(day),
                    decimal(h), decimal(m), decimal(s)};
  if (!value.valid()) return false;
  out = value;
  return true;
}
}
}
