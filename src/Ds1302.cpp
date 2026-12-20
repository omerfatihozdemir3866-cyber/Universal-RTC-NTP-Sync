// DS1302 NTP Sync - DS1302 driver (3-wire interface)
// Copyright (c) 2026 omerfatihozdemir3866-cyber. MIT License, see LICENSE.
#include "Registers.h"

namespace rtcntp {
using detail::bcd;
namespace {

constexpr uint8_t REG_SECONDS = 0x80;
constexpr uint8_t REG_MINUTES = 0x82;
constexpr uint8_t REG_HOURS = 0x84;
constexpr uint8_t REG_DATE = 0x86;
constexpr uint8_t REG_MONTH = 0x88;
constexpr uint8_t REG_DAY = 0x8A;
constexpr uint8_t REG_YEAR = 0x8C;
constexpr uint8_t REG_WRITE_PROTECT = 0x8E;
constexpr uint8_t REG_TRICKLE = 0x90;
constexpr uint8_t REG_RAM0 = 0xC0;
constexpr uint8_t CMD_CLOCK_BURST_READ = 0xBF;

}

bool Ds1302::begin() {
  pinMode(rst_, OUTPUT);
  digitalWrite(rst_, LOW);
  pinMode(clk_, OUTPUT);
  digitalWrite(clk_, LOW);
  pinMode(dat_, INPUT_PULLDOWN);
  const uint8_t protect = readReg(REG_WRITE_PROTECT) & 0x80;
  writeReg(REG_WRITE_PROTECT, 0x00);
  const uint8_t original = readReg(REG_RAM0);
  const uint8_t patterns[] = {0xA5, 0x5A, 0xFF, 0x00};
  bool ok = true;
  for (uint8_t p : patterns) {
    writeReg(REG_RAM0, p);
    if (readReg(REG_RAM0) != p) {
      ok = false;
      break;
    }
  }
  writeReg(REG_RAM0, original);
  const bool restored = readReg(REG_RAM0) == original;
  writeReg(REG_WRITE_PROTECT, protect);
  return ok && restored;
}

bool Ds1302::read(DateTime &utc) {
  uint8_t r[7];
  select();
  writeByte(CMD_CLOCK_BURST_READ);
  for (auto &v : r) v = readByte();
  deselect();
  if (r[5] < 1 || r[5] > 7) return false;
  // CH and 12-hour mode produce out-of-range values and are rejected.
  return detail::decode(utc, r[6], r[4], r[3], r[2], r[1], r[0]);
}

bool Ds1302::write(const DateTime &utc) {
  if (!utc.valid()) return false;
  const uint8_t protect = readReg(REG_WRITE_PROTECT) & 0x80;
  writeReg(REG_WRITE_PROTECT, 0);
  writeReg(REG_TRICKLE, 0);
  writeReg(REG_SECONDS, 0x80);
  writeReg(REG_YEAR, bcd(utc.year - 2000));
  writeReg(REG_MONTH, bcd(utc.month));
  writeReg(REG_DATE, bcd(utc.day));
  const uint8_t wd = utc.weekday();
  writeReg(REG_DAY, wd ? wd : 7);
  writeReg(REG_HOURS, bcd(utc.hour));
  writeReg(REG_MINUTES, bcd(utc.minute));
  writeReg(REG_SECONDS, bcd(utc.second));
  writeReg(REG_WRITE_PROTECT, protect);
  DateTime check;
  return read(check) && check.epoch() == utc.epoch();
}

void Ds1302::select() {
  digitalWrite(clk_, LOW);
  digitalWrite(rst_, HIGH);
  delayMicroseconds(4);
}

void Ds1302::deselect() {
  digitalWrite(rst_, LOW);
  delayMicroseconds(4);
}

void Ds1302::writeByte(uint8_t value) {             // LSB first, sampled on the rising edge
  pinMode(dat_, OUTPUT);
  for (int i = 0; i < 8; i++) {
    digitalWrite(dat_, value & 1);
    value >>= 1;
    delayMicroseconds(2);
    digitalWrite(clk_, HIGH);
    delayMicroseconds(2);
    digitalWrite(clk_, LOW);
    delayMicroseconds(2);
  }
}

uint8_t Ds1302::readByte() {                        // data is valid after the falling edge
  pinMode(dat_, INPUT_PULLDOWN);
  uint8_t value = 0;
  for (int i = 0; i < 8; i++) {
    if (digitalRead(dat_)) value |= (1 << i);
    digitalWrite(clk_, HIGH);
    delayMicroseconds(2);
    digitalWrite(clk_, LOW);
    delayMicroseconds(2);
  }
  return value;
}

void Ds1302::writeReg(uint8_t reg, uint8_t value) {
  select();
  writeByte(reg);
  writeByte(value);
  deselect();
}

uint8_t Ds1302::readReg(uint8_t reg) {
  select();
  writeByte(reg | 1);
  const uint8_t value = readByte();
  deselect();
  return value;
}
} // namespace rtcntp
