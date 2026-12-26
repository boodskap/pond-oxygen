// The language of the oxygen probe: Modbus RTU, as in the manual of Renke's RS-LDO-N01 (V2.0). DFRobot's
// SEN0680 lists the same registers. Nothing here needs the board, so it is tested on a computer.
//
// Only three registers can be written: calibration, salt and air pressure. There is no code here that
// could change the probe's address or speed, which would make it hard to find again.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace oxygenprobe {

constexpr uint16_t kReadings = 0x0000;     // three floating point numbers: saturation, mg/litre, °C
constexpr uint16_t kCalibration = 0x1010;  // write 1 in water without oxygen, 2 at 100 %
constexpr uint16_t kSalinity = 0x1020;     // grams per litre
constexpr uint16_t kPressure = 0x1022;     // kPa x 100

constexpr size_t REQUEST_BYTES = 8;

// The words of an answer. The Arduino IDE can't list a function that has an array between its brackets,
// so the array has a name here.
template <uint8_t WORDS>
using Words = uint16_t[WORDS];

inline uint16_t crc16(const uint8_t* data, size_t length) {
  uint16_t crc = 0xFFFF;
  while (length--) {
    crc ^= *data++;
    for (int i = 0; i < 8; i++) crc = crc & 1 ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

inline void build(uint8_t device, uint8_t function, uint16_t address, uint16_t value, uint8_t (&out)[REQUEST_BYTES]) {
  out[0] = device;
  out[1] = function;
  out[2] = address >> 8;
  out[3] = address & 0xFF;
  out[4] = value >> 8;
  out[5] = value & 0xFF;
  const uint16_t crc = crc16(out, 6);
  out[6] = crc & 0xFF;  // the check sum travels low byte first
  out[7] = crc >> 8;
}

inline bool buildRead(uint8_t device, uint16_t address, uint8_t words, uint8_t (&out)[REQUEST_BYTES]) {
  if (words < 1 || words > 6) return false;
  build(device, 3, address, words, out);
  return true;
}

inline bool buildWrite(uint8_t device, uint16_t address, uint16_t value, uint8_t (&out)[REQUEST_BYTES]) {
  const bool allowed = (address == kCalibration && (value == 1 || value == 2)) ||
                       (address == kSalinity && value <= 45) ||
                       (address == kPressure && value >= 5000 && value <= 11000);
  if (!allowed) return false;
  build(device, 6, address, value, out);
  return true;
}

// Looks for the whole answer in everything received so far. Noise before it does no harm: only a run of
// bytes with the right device, function, length and check sum counts.
inline bool findRead(const uint8_t* got, size_t length, uint8_t device, uint8_t words, uint16_t* out) {
  const size_t whole = 5u + 2u * words;
  for (size_t at = 0; at + whole <= length; at++) {
    const uint8_t* p = got + at;
    if (p[0] != device || p[1] != 3 || p[2] != 2 * words) continue;
    if (crc16(p, whole - 2) != (p[whole - 2] | p[whole - 1] << 8)) continue;
    for (uint8_t w = 0; w < words; w++) out[w] = static_cast<uint16_t>(p[3 + 2 * w] << 8 | p[4 + 2 * w]);
    return true;
  }
  return false;
}

// A write is answered with the same eight bytes.
inline bool findWrite(const uint8_t* got, size_t length, const uint8_t (&request)[REQUEST_BYTES]) {
  for (size_t at = 0; at + REQUEST_BYTES <= length; at++) {
    if (memcmp(got + at, request, REQUEST_BYTES) == 0) return true;
  }
  return false;
}

inline float toFloat(uint16_t high, uint16_t low) {
  const uint32_t bits = static_cast<uint32_t>(high) << 16 | low;
  float f;
  memcpy(&f, &bits, sizeof f);
  return f;
}

struct Reading {
  float saturation = 0;  // as the probe gives it: 0.918 or 91.8, see pond::judge()
  float mgl = 0;
  float celsius = 0;
};

inline Reading toReading(const uint16_t (&w)[6]) {
  Reading r;
  r.saturation = toFloat(w[0], w[1]);
  r.mgl = toFloat(w[2], w[3]);
  r.celsius = toFloat(w[4], w[5]);
  return r;
}

}  // namespace oxygenprobe
