#include "UniversalRtcNtp.h"
#include <assert.h>
#include <stdio.h>

// Model the DS1302 serial transaction, including a failed RAM readback.
namespace {
constexpr int CLK = 1, DAT = 2, RST = 3;
uint8_t regs[256], data, cmd, value;
int bits, reads;
bool selected, corrupt;
}
void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == RST) {
    selected = level;
    bits = reads = cmd = value = 0;
  } else if (pin == DAT) {
    data = level;
  } else if (selected && level) {
    if (bits < 8) cmd |= data << bits;
    else if (!(cmd & 1) && bits < 16) {
      value |= data << (bits - 8);
      if (bits == 15 && (cmd == 0x8E || !regs[0x8E])) regs[cmd] = value;
    }
    ++bits;
  }
}
int digitalRead(uint8_t) {
  const int addr = cmd == 0xBF ? 0x80 + 2 * (reads / 8) : cmd & 0xFE;
  const int bit = reads++ % 8;
  if (corrupt && addr == 0xC0 && regs[addr] == 0x5A && bit == 0) return 1;
  return (regs[addr] >> bit) & 1;
}

void testPins() {
  rtcntp::Ds1302 rtc(CLK, DAT, RST);
  regs[0xC0] = 42;
  regs[0x8E] = 0x80;
  assert(rtc.begin());
  assert(regs[0xC0] == 42 && regs[0x8E] == 0x80);
  corrupt = true;
  assert(!rtc.begin());
  assert(regs[0xC0] == 42 && regs[0x8E] == 0x80);
  corrupt = false;
  rtcntp::DateTime t = {2024, 2, 29, 23, 59, 58}, out;
  assert(rtc.write(t));
  assert(regs[0x80] == 0x58 && regs[0x84] == 0x23 && regs[0x8A] == 4);
  assert(regs[0x86] == 0x29 && regs[0x88] == 2 && regs[0x8C] == 0x24);
  assert(regs[0x8E] == 0x80 && regs[0x90] == 0);
  assert(rtc.read(out) && out.epoch() == t.epoch());
  regs[0x8C] = 0x25;
  assert(!rtc.read(out));
  regs[0x80] = 0x80;
  regs[0x8C] = 0x24;
  assert(!rtc.read(out));
  assert(!rtc.write({2025, 2, 29, 0, 0, 0}));
  assert(rtc.write({2026, 12, 20, 1, 2, 3}) && regs[0x8A] == 7);
}
