#pragma once
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <string.h>

// Register-backed fake. Does not model electrical timing or clock crystals.
class TwoWire {
 public:
  uint8_t address = 0x68, regs[256] = {};
  bool nack = false, shortRead = false, failWrite = false;
  void beginTransmission(uint8_t a) { selected = a; length = 0; }
  size_t write(uint8_t b) { assert(length < sizeof buffer); buffer[length++] = b; return 1; }
  size_t write(const uint8_t *bytes, size_t n) {
    for (size_t i = 0; i < n; ++i) write(bytes[i]);
    return n;
  }
  uint8_t endTransmission(bool stop = true) {
    if (selected != address || nack) return 2;
    if (!length) return 0;
    index = buffer[0];
    if (length == 1) { assert(!stop); return 0; }
    if (failWrite) return 3;
    assert(stop);
    memcpy(regs + index, buffer + 1, length - 1);
    return 0;
  }
  size_t requestFrom(uint8_t a, size_t n, bool stop) {
    assert(a == address && stop);
    return shortRead ? n - 1 : n;
  }
  int read() { return regs[index++]; }
 private:
  uint8_t selected = 0, index = 0, buffer[16] = {};
  size_t length = 0;
};
extern TwoWire Wire;
