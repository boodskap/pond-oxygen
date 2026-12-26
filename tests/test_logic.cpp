// Tests oxygen_probe.h and pond_math.h on a computer: tests/run.sh
#include "../firmware/pond_oxygen/pond_math.h"

#include <cstdio>

using namespace pond;
using namespace oxygenprobe;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static bool near(double a, double b, double by) { return fabs(a - b) <= by; }
static Reading r(float s, float m, float c) { Reading x; x.saturation = s; x.mgl = m; x.celsius = c; return x; }

int main() {
  // The examples in the manual of the RS-LDO-N01, byte for byte
  uint8_t q[8];
  const uint8_t ask[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x06, 0xC5, 0xC8};
  CHECK(buildRead(1, kReadings, 6, q) && memcmp(q, ask, 8) == 0);
  const uint8_t zero[] = {0x01, 0x06, 0x10, 0x10, 0x00, 0x01, 0x4D, 0x0F};
  CHECK(buildWrite(1, kCalibration, 1, q) && memcmp(q, zero, 8) == 0);
  const uint8_t kpa[] = {0x01, 0x06, 0x10, 0x22, 0x27, 0x97, 0x77, 0x5E};
  CHECK(buildWrite(1, kPressure, 10135, q) && memcmp(q, kpa, 8) == 0);
  const uint8_t answer[] = {0x00, 0xFF, 0x01, 0x03,  // noise before it
                            0x01, 0x03, 0x0C, 0x3F, 0x6A, 0xEB, 0x52, 0x40, 0xE2, 0x48, 0xB0, 0x41, 0xE5, 0x85, 0xC5, 0xA7, 0x49};
  uint16_t w[6];
  CHECK(findRead(answer, sizeof answer, 1, 6, w));
  CHECK(!findRead(answer, sizeof answer - 1, 1, 6, w) && !findRead(answer, sizeof answer, 2, 6, w));
  const Reading example = toReading(w);
  CHECK(near(example.saturation, 0.918, 0.001) && near(example.mgl, 7.07, 0.01) && near(example.celsius, 28.69, 0.01));
  for (size_t i = 4; i < sizeof answer; i++) {  // any damaged byte is noticed
    uint8_t bad[sizeof answer];
    memcpy(bad, answer, sizeof bad);
    bad[i] ^= 0x04;
    CHECK(!findRead(bad, sizeof bad, 1, 6, w));
  }

  // Nothing but calibration, salt and pressure can be written, least of all address and speed
  for (long a = 0; a < 65536; a++) {
    const bool may = buildWrite(1, static_cast<uint16_t>(a), 1, q);
    CHECK(may == (a == kCalibration || a == kSalinity));
  }
  CHECK(!buildWrite(1, kCalibration, 3, q) && !buildWrite(1, kCalibration, 0, q) && !buildWrite(1, kSalinity, 46, q));
  CHECK(!buildWrite(1, kPressure, 0, q) && !buildRead(1, 0, 7, q));

  // What water can hold: the table in the manual, at 101.32 kPa
  const double table[][2] = {{0, 14.63}, {10, 11.30}, {20, 9.10}, {25, 8.26}, {28, 7.83}, {30, 7.55}, {40, 6.41}};
  for (const auto& t : table) CHECK(near(fullMgl(t[0], 0, 101.325), t[1], 0.04));
  CHECK(near(fullMgl(25, 35, 101.325), 6.75, 0.05));  // sea water
  CHECK(near(pressureKpa(0), 101.325, 0.001) && near(pressureKpa(1000), 89.87, 0.1) && near(pressureKpa(2000), 79.5, 0.1));
  CHECK(near(fullMgl(25, 0, pressureKpa(1000)), 7.31, 0.06));

  // Believable readings, told as a share or as a percentage
  Water x = judge(example, 0, 0);
  CHECK(x.good && x.mgl100 == 707 && x.percent10 == 918 && x.celsius10 == 287);
  x = judge(r(91.8f, 7.07f, 28.69f), 0, 0);
  CHECK(x.good && x.percent10 == 918);
  x = judge(r(0.005f, 0.04f, 28), 0, 0);  // no oxygen at all: true in a bad night, and not a fault
  CHECK(x.good && x.mgl100 == 4 && x.percent10 == 5);
  x = judge(r(0.5f, 0.04f, 28), 0, 0);
  CHECK(x.good && x.percent10 == 5);
  x = judge(r(1.9f, 14.5f, 30), 0, 0);  // green water in the afternoon
  CHECK(x.good && x.percent10 == 1900);
  x = judge(r(-0.01f, -0.05f, 20), 0, 0);
  CHECK(x.good && x.mgl100 == 0 && x.percent10 == 0);
  CHECK(judge(r(1, static_cast<float>(fullMgl(28, 20, pressureKpa(900))), 28), 20, 900).good);
  // Every true pair is believed in both forms, over the probe's whole range of 20 mg/litre and 200 %
  for (int c = 0; c <= 40; c += 2) for (int p = 0; p <= 200; p += 2) {
    const float mgl = static_cast<float>(fullMgl(c, 0, 101.325) * p / 100);
    if (mgl > 20) continue;
    const Water a = judge(r(p / 100.0f, mgl, c), 0, 0), b = judge(r(p, mgl, c), 0, 0);
    CHECK(a.good && b.good && abs(a.percent10 - 10 * p) <= 1 && abs(b.percent10 - 10 * p) <= 1);
  }
  // Damaged ones
  CHECK(judge(r(0, 0, 0), 0, 0).mgl100 == 0);  // only zeros: no oxygen, which warns too
  CHECK(!judge(r(0, 7.07f, 28.7f), 0, 0).good && !judge(r(91.8f, 0, 28.7f), 0, 0).good);
  // This one could also mean 0.9 %. It is then taken for water without oxygen, which warns: the safe side
  x = judge(r(0.918f, 0, 28.7f), 0, 0);
  CHECK(!x.good || x.mgl100 == 0);
  CHECK(!judge(r(0.918f, 7.07f, 5), 0, 0).good);     // the temperature sensor has failed
  CHECK(!judge(r(0.918f, 7.07f, -50), 0, 0).good && !judge(r(0.918f, 7.07f, 85), 0, 0).good);
  CHECK(!judge(r(NAN, 7, 28), 0, 0).good && !judge(r(0.9f, NAN, 28), 0, 0).good && !judge(r(0.9f, 7, NAN), 0, 0).good);
  CHECK(!judge(r(INFINITY, 7, 28), 0, 0).good && !judge(r(0.9f, 1e30f, 28), 0, 0).good);

  // Holding still
  Settling s;
  for (int i = 0; i < 5; i++) { s.add(500 + i, 650); CHECK(!s.still()); }
  s.add(505, 651);
  CHECK(s.still());
  s.add(540, 700);
  CHECK(!s.still());
  for (int i = 0; i < 20; i++) { s.add(540 + 10 * i, 700 + 13 * i); CHECK(!s.still()); }  // creeping up is not still
  s.restart();
  CHECK(!s.still());

  // Warnings
  LowWatch low;
  CHECK(!low.update(390, 40) && low.unsure() && !low.update(410, 40) && !low.unsure());  // one stray low look
  CHECK(!low.update(390, 40) && low.update(380, 40));
  CHECK(low.update(410, 40) && low.update(449, 40) && low.update(449, 40));  // not well above yet
  CHECK(low.update(450, 40) && low.unsure() && low.update(440, 40) && low.update(460, 40) && !low.update(470, 40));

  FaultWatch bad;
  bad.update(false);
  CHECK(!bad.fault() && bad.unsure());
  bad.update(false); bad.update(false);
  CHECK(bad.fault() && !bad.unsure());
  bad.update(true);
  CHECK(!bad.fault());

  // The same saturation for a whole day
  const uint32_t H = 3600000;
  FlatWatch flat;
  uint32_t t = 0xFFFFFFFF - 5 * H;  // millis() starts again on the way
  for (int h = 0; h < 24; h++, t += H) CHECK(!flat.update(1000 + h % 3, 30, t));
  CHECK(flat.update(1001, 30, t));
  t += 30 * H;
  CHECK(flat.update(1001, 30, t));
  CHECK(!flat.update(940, 30, t));  // back in the water
  FlatWatch day;
  for (int h = 0; h < 200; h++) CHECK(!day.update(700 + lround(100 * sin(h * 0.2618)), 30, h * H));
  CHECK(!day.update(700, 0, 900 * H) && !day.update(700, 0, 990 * H));  // switched off

  // When to look more often
  CHECK(closeToLimit(500, -1, 0, 40, 150) && !closeToLimit(600, -1, 0, 40, 150));
  CHECK(closeToLimit(600, 720, H / 2, 40, 150) && !closeToLimit(600, 660, H / 2, 40, 150) && !closeToLimit(600, 500, H / 2, 40, 150));

  // Calibration
  CHECK(pointOf(10000) == Point::kFull && pointOf(1) == Point::kZero && pointOf(0) == Point::kNone && pointOf(5000) == Point::kNone);
  CHECK(mayCalibrate(Point::kFull, 880) && !mayCalibrate(Point::kFull, 400) && !mayCalibrate(Point::kFull, 1600));
  CHECK(mayCalibrate(Point::kZero, 60) && !mayCalibrate(Point::kZero, 500) && !mayCalibrate(Point::kNone, 1000));
  CHECK(calibrated(Point::kFull, 1002) && !calibrated(Point::kFull, 900) && calibrated(Point::kZero, 5) && !calibrated(Point::kZero, 60));

  std::printf(failures ? "%d checks failed\n" : "oxygen_probe.h and pond_math.h: all checks passed\n", failures);
  return failures != 0;
}
