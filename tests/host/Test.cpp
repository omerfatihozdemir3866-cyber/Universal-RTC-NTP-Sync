#include "UniversalRtcNtp.h"
#include "Platform.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

using namespace rtcntp;
TwoWire Wire;
void testPins();

static void calendar() {
  DateTime t;
  assert(!DateTime::fromEpoch(946684799, t));
  assert(!DateTime::fromEpoch(4102444800LL, t));
  for (int64_t d = 0; d < 36525; ++d) {
    int64_t sec = 946684800LL + d * 86400;
    assert(DateTime::fromEpoch(sec, t) && t.valid() && t.epoch() == sec);
    assert(t.weekday() == (6 + d) % 7);
    assert(DateTime::fromEpoch(sec + 86399, t) && t.epoch() == sec + 86399);
    assert(t.hour == 23 && t.minute == 59 && t.second == 59);
  }
  assert(DateTime::fromEpoch(1709164800, t) && t.year == 2024 && t.month == 2 && t.day == 29);
  const DateTime invalid[] = {{2100,1,1,0,0,0}, {2023,2,29,1,2,3}, {2026,4,31,1,2,3},
                              {2024,0,1,0,0,0}, {2024,1,1,24,0,0}, {2024,1,1,0,60,0}};
  for (auto d : invalid) assert(!d.valid() && d.epoch() == -1);
}

static void i2c(Clock &rtc, TwoWire &bus, int base, bool ds3231) {
  auto r = bus.regs + base;
  const DateTime t = {2024,2,29,23,59,58};
  DateTime out;
  bus.nack = true;
  assert(!rtc.begin() && !rtc.write(t) && !rtc.read(out));
  bus.nack = false;
  assert(rtc.begin());
  if (ds3231) { bus.regs[14] = 0x9D; bus.regs[15] = 0x8B; }
  if (base == 3) { bus.regs[0] = 0xAB; bus.regs[2] = 0xE3; }
  if (base == 2) bus.regs[0] = 0x20;
  assert(rtc.write(t));
  assert(r[0] == 0x58 && r[1] == 0x59 && r[2] == 0x23);
  assert(r[3] == (base ? 0x29 : 5) && r[4] == (base ? 4 : 0x29));
  assert(r[5] == 2 && r[6] == 0x24);
  assert(rtc.read(out) && out.epoch() == t.epoch());
  assert(!rtc.write({2025,2,29,1,1,1}));
  if (ds3231) {
    assert(bus.regs[14] == 0x1D && bus.regs[15] == 0x0B);
    bus.regs[15] |= 128;
    assert(!rtc.read(out));
    bus.regs[15] &= 127;
  }
  if (base == 3) assert(bus.regs[0] == 0x83 && bus.regs[2] == 0xE3);
  if (base) {
    bus.regs[0] |= 0x20;
    assert(!rtc.read(out));
    bus.regs[0] &= ~0x20;
  }
  if (base != 2) {
    if (base) bus.regs[0] |= 8;
    r[2] = base ? 0x12 : 0x52;
    assert(rtc.read(out) && out.hour == 0);
    r[2] |= 0x20;
    assert(rtc.read(out) && out.hour == 12);
  }
  assert(rtc.write(t));
  r[6] = 0x25;
  assert(!rtc.read(out));
  r[6] = 0x24;
  r[0] = 0x1A;
  assert(!rtc.read(out));
  r[0] = 0x80;
  assert(!rtc.read(out));
  assert(rtc.write(t));
  bus.shortRead = true;
  assert(!rtc.read(out));
  bus.shortRead = false;
  bus.failWrite = true;
  assert(!rtc.write(t));
  bus.failWrite = false;
  assert(rtc.write({2099,12,31,23,59,59}) && rtc.read(out) && out.epoch() == 4102444799LL);
}

static int64_t mono, origin = 1709164800000000LL;
static bool jump = false;
namespace rtcntp {
namespace platform {
int64_t uptimeUs() { return mono; }
int64_t wallUs() { mono += 10; return origin + mono; }
void pauseMs(uint32_t ms) {
  mono += ms * 1000;
  if (jump) { origin -= 5000000; jump = false; }
}
bool setWall(int64_t us) { origin = us - mono; return true; }
}
}

class SimClock : public Clock {
 public:
  int64_t zero = 0;
  bool stopped = false, missing = false;
  bool begin() override { return true; }
  bool read(DateTime &out) override {
    return !missing && DateTime::fromEpoch((zero + (stopped ? 0 : mono)) / 1000000, out);
  }
  bool write(const DateTime &utc) override {
    zero = utc.epoch() * 1000000 - mono;
    return true;
  }
};

static void timing() {
  Tracker a, b;
  const int64_t day = 86400000000LL;
  assert(!a.observe(100,0).hasDrift);
  assert(!a.observe(109,899999999).hasDrift);
  assert(a.observe(109,900000000).hasDrift);
  b.observe(-10,0);
  Sample s = a.observe(964,day), slow = b.observe(-442,day);
  assert(fabs(s.ppm - 10) < 1e-9 && fabs(slow.ppm + 5) < 1e-9);
  assert(fabs(s.projectedSeconds(30) - 25.92) < 1e-8);
  assert(fabs(s.projectedSeconds(365) - 315.36) < 1e-8);
  assert(fabs(s.resyncHours(.864) - 24) < 1e-8);
  assert(isnan(a.observe(100,day*2).resyncHours(1)));
  assert(fabs(a.observe(100 + 864 * 60,day * 60).ppm - 10) < 1e-8);
  a.reset();
  assert(!a.observe(0,day * 61).hasDrift);
  SimClock c;
  Sync sync(c);
  assert(sync.sync() && sync.measure(s) && !s.hasDrift);
  mono += day;
  c.zero += 864000;
  assert(sync.measure(s) && s.hasDrift && fabs(s.ppm - 10) < .04);
  origin = 0;
  assert(sync.restoreSystemTime() && fabs(double(origin - c.zero)) < 2000);
  assert(sync.measure(s) && !s.hasDrift);
  c.stopped = true;
  assert(!sync.measure(s) && !sync.restoreSystemTime());
  c.stopped = false;
  c.missing = true;
  assert(!sync.measure(s));
  c.missing = false;
  jump = true;
  assert(!sync.sync());
  origin = 0;
  assert(!sync.sync());
}

int main() {
  calendar();
  puts("Calendar: 36525 days and boundaries passed");
  testPins();
  puts("DS1302: GPIO transactions passed");
  TwoWire a, b, c, d;
  c.address = 0x51;
  Ds3231 x(a); Ds1307 y(b); Pcf8563 z(c); Pcf8523 w(d);
  i2c(x,a,0,true); i2c(y,b,0,false); i2c(z,c,2,false); i2c(w,d,3,false);
  assert(w.enableStandardBackup() && d.regs[2] == 3);
  uint8_t mode = 0;
  d.regs[2] = 0xEB;
  assert(w.readPowerMode(mode) && mode == 7);
  d.failWrite = true;
  assert(!w.enableStandardBackup());
  d.failWrite = false;
  assert(w.enableStandardBackup() && d.regs[2] == 0x0B);
  assert(w.readPowerMode(mode) && mode == 0);
  d.shortRead = true;
  assert(!w.readPowerMode(mode));
  d.shortRead = false;
  puts("DS3231, DS1307, PCF8563, PCF8523: bus tests passed");
  timing();
  puts("Sync, recovery, timeouts, independent drift and projections passed");
}
