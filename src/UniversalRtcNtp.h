// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

namespace rtcntp {

// All register calendars represent UTC. Weekday is computed on write.
struct DateTime {
  uint16_t year;
  uint8_t month, day, hour, minute, second;
  bool valid() const;
  int64_t epoch() const; // Unix seconds, -1 on error
  static bool fromEpoch(int64_t seconds, DateTime &out);
  uint8_t weekday() const; // Sunday = 0
};

class Clock {
 public:
  virtual ~Clock() = default;
  virtual bool begin() = 0;
  virtual bool read(DateTime &utc) = 0;
  virtual bool write(const DateTime &utc) = 0;
};

class Ds1302 final : public Clock {
 public:
  Ds1302(uint8_t clk, uint8_t dat, uint8_t rst) : clk_(clk), dat_(dat), rst_(rst) {}
  bool begin() override;
  bool read(DateTime &utc) override;
  bool write(const DateTime &utc) override;
 private:
  uint8_t clk_, dat_, rst_;
  void select();
  void deselect();
  void writeByte(uint8_t value);
  uint8_t readByte();
  void writeReg(uint8_t reg, uint8_t value);
  uint8_t readReg(uint8_t reg);
};

class I2cClock : public Clock {
 public:
  bool begin() override; // Call Wire.begin() first. ACK cannot identify the chip.
  bool read(DateTime &utc) override;
  bool write(const DateTime &utc) override;
 protected:
  enum class Model { DS_3231, DS_1307, PCF_8563, PCF_8523 };
  I2cClock(TwoWire &bus, Model model) : bus_(bus), model_(model) {}
  bool fetch(uint8_t reg, uint8_t *bytes, size_t count);
  bool update(uint8_t reg, uint8_t clearBits, uint8_t setBits = 0);
 private:
  TwoWire &bus_;
  const Model model_;
  uint8_t address() const;
  uint8_t base() const;

  bool store(uint8_t reg, const uint8_t *bytes, size_t count);
};

class Ds3231 final : public I2cClock {
 public:
  explicit Ds3231(TwoWire &bus = Wire) : I2cClock(bus, Model::DS_3231) {}
};
class Ds1307 final : public I2cClock {
 public:
  explicit Ds1307(TwoWire &bus = Wire) : I2cClock(bus, Model::DS_1307) {}
};
class Pcf8563 final : public I2cClock {
 public:
  explicit Pcf8563(TwoWire &bus = Wire) : I2cClock(bus, Model::PCF_8563) {}
};
class Pcf8523 final : public I2cClock {
 public:
  explicit Pcf8523(TwoWire &bus = Wire) : I2cClock(bus, Model::PCF_8523) {}
  // Optional, for a module with a suitable backup supply. Preserve interrupts.
  // PM[2:0] in Control_3. A mode read cannot verify the battery itself.
  bool readPowerMode(uint8_t &mode) {
    uint8_t v;
    if (!fetch(2, &v, 1)) return false;
    mode = v >> 5;
    return true;
  }
  bool enableStandardBackup() {
    uint8_t mode;
    return update(2, 0xE0) && readPowerMode(mode) && mode == 0;
  }
};

struct Sample {
  int64_t offsetMs; // positive = RTC ahead of ESP32
  double hours;
  bool hasDrift;
  double ppm, secondsPerDay;
  double projectedSeconds(double days) const;
  double resyncHours(double toleranceSeconds) const;
};

// One independent baseline per module. Keep the reference clock stable.
class Tracker {
 public:
  void reset() { started_ = false; }
  Sample observe(int64_t offsetMs, int64_t monotonicUs);
 private:
  bool started_ = false;
  int64_t firstUs_ = 0, firstOffset_ = 0;
};

class Sync {
 public:
  explicit Sync(Clock &rtc) : rtc_(rtc) {}
  bool sync(); // write existing system UTC at the next second and check readback
  bool measure(Sample &out); // wait for a tick, up to 1.5 s plus bus latency
  bool restoreSystemTime(); // offline, no Wi-Fi needed
  void reset() { tracker_.reset(); }
 private:
  Clock &rtc_;
  Tracker tracker_;
  bool tick(int64_t &epochSeconds, int64_t &edgeUs);
};

// One shared ESP32 SNTP service, started after Wi-Fi connects.
bool syncNetwork(uint32_t timeoutMs = 30000, const char *server = "pool.ntp.org");
} // namespace rtcntp
