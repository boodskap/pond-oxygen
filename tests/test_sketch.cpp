// Runs the sketch itself against a pretend probe. Runs on a computer: tests/run.sh
#include <cstdio>

#include "pond_oxygen.ino"

using namespace sensorlink;
uint32_t fakeMs = 0;
uint8_t fakeLevel[8], fakeMode[8];
uint16_t fakeBatteryMv = 3900;
FakeSerial Serial1;
std::map<uint8_t, int32_t> fakeSettings;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// ---------- The pretend probe ----------

static double truePercent = 80, celsius = 28, gain = 1;  // gain: how wrong an uncalibrated probe is
static bool dead = false, frozen = false, asPercent = false, wavy = false, refusesWrites = false;
static uint16_t salt = 0, pressure = 10133;
static uint32_t onSince = 0;
static int saltWrites = 0, pressureWrites = 0, calibrations = 0;

void FakeSerial::write(const uint8_t* q, size_t n) {
  CHECK(rx == PIN_BUS_RX && tx == PIN_BUS_TX && open && baud == 4800 && fakeLevel[PIN_PROBE_POWER] == HIGH);
  CHECK(n == 8 && oxygenprobe::crc16(q, 6) == (q[6] | q[7] << 8));
  sent.emplace_back(q, q + n);
  if (dead) return;
  uint32_t at = fakeMs + 60;
  auto come = [&](uint8_t b) { coming.push_back({at, b}); at += 2; };
  const uint16_t address = q[2] << 8 | q[3], value = q[4] << 8 | q[5];
  std::vector<uint8_t> a;
  if (q[1] == 6) {
    if (refusesWrites) return;
    if (address == 0x1020) { salt = value; saltWrites++; }
    else if (address == 0x1022) { pressure = value; pressureWrites++; }
    else if (address == 0x1010) { calibrations++; gain = value == 2 ? 100 / truePercent : 1; }
    else CHECK(false);
    for (size_t i = 0; i < n; i++) come(q[i]);
    return;
  }
  a = {q[0], 3, static_cast<uint8_t>(2 * value)};
  if (address == 0) {
    // It climbs to the true value within some 15 seconds of being switched on
    const double t = (fakeMs - onSince) / 1000.0;
    const double shown = frozen ? 0 : truePercent * gain * (1 - exp(-t / 3)) + (wavy ? 15 * sin(t) : 0);
    const float f[3] = {static_cast<float>(asPercent ? shown : shown / 100),
                        static_cast<float>(shown / 100 * pond::fullMgl(celsius, salt, pressure / 100.0)),
                        static_cast<float>(celsius)};
    for (float v : f) {
      uint32_t bits;
      memcpy(&bits, &v, 4);
      for (int s = 24; s >= 0; s -= 8) a.push_back(bits >> s);
    }
  } else {
    const uint16_t v = address == 0x1020 ? salt : address == 0x1022 ? pressure : 0xDEAD;
    a.push_back(v >> 8);
    a.push_back(v & 0xFF);
  }
  const uint16_t crc = oxygenprobe::crc16(a.data(), a.size());
  a.push_back(crc & 0xFF);
  a.push_back(crc >> 8);
  for (uint8_t b : a) come(b);
}

struct Got {
  Report r;
  bool has(uint8_t code) const { return r.values.get(code, -999) != -999; }
  int32_t get(uint8_t code) const { return r.values.get(code, -999); }
};
static void checkOff() {
  CHECK(!Serial1.open && fakeLevel[PIN_PROBE_POWER] == LOW);
  CHECK(fakeMode[PIN_BUS_TX] == OUTPUT && fakeLevel[PIN_BUS_TX] == LOW && fakeMode[PIN_BUS_RX] == INPUT_PULLDOWN);
}
static Got report(bool arrives = true) {
  Got g;
  onSince = fakeMs;
  measure(g.r, 25);
  checkOff();
  reported(arrives);
  return g;
}
// Sleeps like sensor_node.h, and gives back how long it took until the sensor had something to tell
static uint32_t sleepUntilNews(uint32_t most) {
  const uint32_t start = fakeMs;
  while (fakeMs - start < most) {
    if (!Serial1.open) onSince = fakeMs;
    if (reportNow()) return fakeMs - start;
    checkOff();
    delay(2000);
  }
  return most;
}
constexpr uint32_t MIN = 60000;

int main() {
  setup();
  checkOff();

  uint32_t before = fakeMs;
  Got g = report();
  CHECK(g.get(kDissolvedOxygen) > 610 && g.get(kDissolvedOxygen) < 635 && g.get(kTemperature) == 280);
  CHECK(abs(g.get(kOxygenSaturation) - 800) <= 12 && g.get(kAlarm) == 0 && g.get(kSensorFault) == 0);
  CHECK(fakeMs - before >= WARM_UP_MS && fakeMs - before < 40000);
  CHECK(saltWrites == 0 && pressureWrites == 0 && pressure == 10133);
  asPercent = true;
  sleepUntilNews(31 * MIN);
  g = report();
  CHECK(abs(g.get(kOxygenSaturation) - 800) <= 12 && g.get(kSensorFault) == 0);

  // Salt and height are told to the probe once
  fakeSettings = {{kSalinityPpt, 15}, {kHeightM, 900}};
  sleepUntilNews(31 * MIN);
  g = report();
  CHECK(salt == 15 && saltWrites == 1 && pressureWrites == 1 && pressure > 9080 && pressure < 9110);
  sleepUntilNews(31 * MIN);
  report();
  CHECK(saltWrites == 1 && pressureWrites == 1);  // not written again
  CHECK(g.get(kSensorFault) == 0 && g.get(kDissolvedOxygen) < 530);
  fakeSettings.clear();
  refusesWrites = true;  // the probe would work out the wrong mg/litre
  sleepUntilNews(31 * MIN);
  g = report();
  CHECK(g.get(kSensorFault) == 1);
  refusesWrites = false;
  CHECK(sleepUntilNews(60 * MIN) < 40 * MIN);
  CHECK(report().get(kSensorFault) == 0);

  // The night: a warning within two looks, and repeated until it has arrived
  truePercent = 40;
  before = sleepUntilNews(60 * MIN);
  CHECK(before < 35 * MIN);
  g = report(false);
  CHECK(g.get(kAlarm) == 1 && g.get(kDissolvedOxygen) < 400 && reportNow());
  g = report();
  CHECK(g.get(kAlarm) == 1 && !reportNow());
  // The probe dies during the warning. The warning stays, and the fault is told too
  dead = true;
  before = sleepUntilNews(60 * MIN);
  CHECK(before < 20 * MIN);
  g = report();
  CHECK(g.get(kAlarm) == 1 && g.get(kSensorFault) == 1 && !g.has(kDissolvedOxygen) && !g.has(kTemperature));
  dead = false;
  truePercent = 70;
  sleepUntilNews(60 * MIN);
  g = report();
  CHECK(g.get(kSensorFault) == 0 && g.has(kDissolvedOxygen));
  sleepUntilNews(60 * MIN);
  g = report();
  CHECK(g.get(kAlarm) == 0);

  // A dead probe never looks like good water: no numbers at once, and the fault after two looks
  dead = true;
  before = sleepUntilNews(60 * MIN);
  CHECK(before < 35 * MIN);
  g = report();
  CHECK(!g.has(kDissolvedOxygen) && !g.has(kOxygenSaturation) && g.get(kSensorFault) == 1 && g.get(kAlarm) == 0);
  dead = false;
  sleepUntilNews(60 * MIN);
  CHECK(report().get(kSensorFault) == 0);
  // One that never holds still
  wavy = true;
  before = sleepUntilNews(60 * MIN);
  CHECK(before < 38 * MIN);
  g = report();
  CHECK(!g.has(kDissolvedOxygen) && g.get(kSensorFault) == 1);
  wavy = false;
  // One that sends zeros is a low warning, not good water
  frozen = true;
  sleepUntilNews(60 * MIN);
  report();  // the fault from before is over
  sleepUntilNews(60 * MIN);
  g = report();
  CHECK(g.get(kAlarm) == 1);
  frozen = false;
  for (int i = 0; i < 4; i++) { sleepUntilNews(31 * MIN); g = report(); }
  CHECK(g.get(kAlarm) == 0 && g.get(kSensorFault) == 0);

  // Pulled out of the water: 100 % for a day and a night
  truePercent = 100;
  uint32_t gone = 0;
  g = report();
  while (gone < 40 * 60 * MIN && g.get(kSensorFault) != 1) { const uint32_t a = fakeMs; sleepUntilNews(30 * MIN); g = report(); gone += fakeMs - a; }
  CHECK(gone > 23 * 60 * MIN && gone < 26 * 60 * MIN && !g.has(kDissolvedOxygen));
  truePercent = 75;
  sleepUntilNews(60 * MIN);
  g = report();
  CHECK(g.get(kSensorFault) == 0 && g.has(kDissolvedOxygen));

  // Calibration: once when asked, and only when it makes sense
  truePercent = 100;
  gain = 0.9;
  fakeSettings[kCalibrate] = 10000;
  CHECK(sleepUntilNews(60 * MIN) < 5 * MIN && calibrations == 1);
  g = report();
  CHECK(abs(g.get(kOxygenSaturation) - 1000) < 15 && g.get(kSensorFault) == 0);
  for (int i = 0; i < 5; i++) { sleepUntilNews(31 * MIN); report(); }
  CHECK(calibrations == 1);
  fakeSettings[kCalibrate] = 0;
  sleepUntilNews(4000);
  truePercent = 45;  // still in the pond
  fakeSettings[kCalibrate] = 10000;
  sleepUntilNews(60 * MIN);
  g = report();
  CHECK(calibrations == 1 && g.get(kSensorFault) == 1);
  fakeSettings[kCalibrate] = 5000;  // no such point
  sleepUntilNews(10 * MIN);
  CHECK(calibrations == 1 && report().get(kSensorFault) == 1);
  fakeSettings[kCalibrate] = 1;
  truePercent = 1;
  sleepUntilNews(60 * MIN);
  g = report();
  CHECK(calibrations == 2 && g.get(kSensorFault) == 0);
  fakeSettings[kCalibrate] = 0;
  truePercent = 80;
  for (int i = 0; i < 4; i++) { sleepUntilNews(31 * MIN); g = report(); }
  CHECK(g.get(kAlarm) == 0 && g.get(kSensorFault) == 0);

  // A nearly empty battery leaves the probe alone
  fakeBatteryMv = 3250;
  Serial1.sent.clear();
  CHECK(sleepUntilNews(5 * 60 * MIN) == 5 * 60 * MIN && Serial1.sent.empty());
  fakeBatteryMv = 3900;
  sleepUntilNews(65 * MIN);
  CHECK(!Serial1.sent.empty());

  // millis() starts again
  fakeMs = 0xFFFFFFFF - 10000;
  haveLook = false;
  truePercent = 70;
  g = report();
  CHECK(g.has(kDissolvedOxygen) && g.get(kSensorFault) == 0);

  std::printf(failures ? "%d checks failed\n" : "pond_oxygen.ino with a pretend probe: all checks passed\n", failures);
  return failures != 0;
}
