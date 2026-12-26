// Just enough of Arduino to run the sketch on a computer, with a serial port that leads to a pretend
// probe. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <deque>
#include <vector>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN, D0 = 0, D6 = 6, D7 = 7 };
extern uint32_t fakeMs;
extern uint8_t fakeLevel[8], fakeMode[8];
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) { fakeMs += ms; }
inline void pinMode(uint8_t pin, uint8_t mode) { fakeMode[pin] = mode; }
inline void digitalWrite(uint8_t pin, uint8_t level) { fakeLevel[pin] = level; }

struct FakeSerial {
  struct Byte { uint32_t at; uint8_t value; };
  std::deque<Byte> coming;
  std::vector<std::vector<uint8_t>> sent;
  uint32_t baud = 0;
  bool open = false;
  uint8_t rx = D7, tx = D6;
  void setPins(uint8_t r, uint8_t t) { rx = r; tx = t; }
  void begin(uint32_t b) { baud = b; open = true; }
  void end() { open = false; coming.clear(); }
  int available() const { return open && !coming.empty() && coming.front().at <= fakeMs; }
  int read() {
    if (!available()) return -1;
    const uint8_t v = coming.front().value;
    coming.pop_front();
    return v;
  }
  void write(const uint8_t* data, size_t n);  // the pretend probe: test_sketch.cpp
};
extern FakeSerial Serial1;
