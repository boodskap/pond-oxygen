// Pond oxygen sensor: Seeed XIAO nRF52840 + Wio-SX1262 + an optical oxygen probe on RS485.
// The probe gets 15 V from a step-up converter for about half a minute, tells the oxygen and the
// temperature of the water, and is switched off again. Sleeping, radio, LoRaWAN and settings are in
// sensor_node.h, which every sensor product shares.
#include "sensor_node.h"

#include "oxygen_probe.h"
#include "pond_math.h"

constexpr uint8_t PIN_PROBE_POWER = D6;  // HIGH switches the 15 V and the RS485 chip on
constexpr uint8_t PIN_BUS_TX = D7;       // the RS485 chip changes direction by itself
constexpr uint8_t PIN_BUS_RX = D0;       // cut the XIAO's D0 pin: the radio board pulls it to 3V3

pond::LowWatch lowWatch;
pond::FaultWatch faultWatch;
pond::FlatWatch flatWatch;

pond::Water water;  // the last look
bool haveLook = false;
uint32_t lookedAt = 0, lookAgainMs = 0;
int32_t goodBefore = -1;  // oxygen at the last good look before, for the speed of its fall
uint32_t goodAt = 0;

bool settingsRefused = false;    // the probe did not take the salt or the air pressure
bool calibrationFailed = false;  // until the setting is changed again
int32_t calibrateSeen = 0;
bool calibrateKnown = false;

bool alarmTold = false, faultTold = false;  // as the receiver knows them
bool alarmSent = false, faultSent = false;  // as in the report on its way

// ---------- The probe ----------

void probeOn() {
  digitalWrite(PIN_PROBE_POWER, HIGH);
  Serial1.setPins(PIN_BUS_RX, PIN_BUS_TX);  // it would take D7 and D6 otherwise
  Serial1.begin(PROBE_BAUD);
}

void probeOff() {
  digitalWrite(PIN_PROBE_POWER, LOW);
  Serial1.end();
  // Both pins low, so that no current creeps into the RS485 chip while it is off
  pinMode(PIN_BUS_TX, OUTPUT);
  digitalWrite(PIN_BUS_TX, LOW);
  pinMode(PIN_BUS_RX, INPUT_PULLDOWN);
}

// Sends a request and collects what comes back until done() is satisfied.
template <typename Done>
bool ask(const uint8_t (&request)[oxygenprobe::REQUEST_BYTES], Done done) {
  delay(20);  // a pause ends the message before
  while (Serial1.available()) Serial1.read();
  Serial1.write(request, sizeof request);
  uint8_t got[48];
  size_t length = 0;
  const uint32_t start = millis();
  while (millis() - start < ANSWER_TIMEOUT_MS) {
    bool more = false;
    while (Serial1.available()) {
      if (length == sizeof got) {  // only noise so far: keep the newer half
        memmove(got, got + sizeof got / 2, sizeof got / 2);
        length = sizeof got / 2;
      }
      got[length++] = Serial1.read();
      more = true;
    }
    if (more && done(got, length)) return true;
    delay(5);
  }
  return false;
}

template <uint8_t WORDS>
bool readProbe(uint16_t address, oxygenprobe::Words<WORDS>& words) {
  uint8_t request[oxygenprobe::REQUEST_BYTES];
  if (!oxygenprobe::buildRead(PROBE_ADDRESS, address, WORDS, request)) return false;
  return ask(request, [&](const uint8_t* got, size_t n) { return oxygenprobe::findRead(got, n, PROBE_ADDRESS, WORDS, words); });
}

bool writeProbe(uint16_t address, uint16_t value) {
  uint8_t request[oxygenprobe::REQUEST_BYTES];
  if (!oxygenprobe::buildWrite(PROBE_ADDRESS, address, value, request)) return false;
  return ask(request, [&](const uint8_t* got, size_t n) { return oxygenprobe::findWrite(got, n, request); });
}

// Writes only what differs, because the probe keeps it in a memory that wears.
bool keepInProbe(uint16_t address, uint16_t value) {
  uint16_t has[1];
  if (readProbe(address, has) && has[0] == value) return true;
  return writeProbe(address, value) && readProbe(address, has) && has[0] == value;
}

// Waits until the probe holds still. The result is good only if it did, and if it can be true.
pond::Water settledWater(uint32_t warmUpMs) {
  pond::Settling settling;
  pond::Water now;
  bool answered = false, prepared = false;
  const uint32_t start = millis();
  while (millis() - start < LONGEST_LOOK_MS) {
    delay(ASK_EVERY_MS);
    stillRunning();
    uint16_t words[6];
    now = pond::Water();
    if (!readProbe(oxygenprobe::kReadings, words)) {
      settling.restart();
      if (!answered && millis() - start >= SILENT_MS) break;
      continue;
    }
    answered = true;
    if (!prepared) {
      // The probe works out mg/litre itself, and needs to know the salt and the air pressure for it
      const uint16_t pressure = lround(pond::pressureKpa(setting(sensorlink::kHeightM)) * 100);
      const bool salt = keepInProbe(oxygenprobe::kSalinity, setting(sensorlink::kSalinityPpt));
      settingsRefused = !(keepInProbe(oxygenprobe::kPressure, pressure) && salt);
      prepared = true;
      continue;
    }
    now = pond::judge(oxygenprobe::toReading(words), setting(sensorlink::kSalinityPpt), setting(sensorlink::kHeightM));
    if (!now.good) {
      settling.restart();
      continue;
    }
    settling.add(now.mgl100, now.percent10);
    if (millis() - start >= warmUpMs && settling.still()) return now;
  }
  now.good = false;
  return now;
}

// ---------- Looking and judging ----------

bool fault() { return faultWatch.fault() || flatWatch.flat() || settingsRefused || calibrationFailed; }

void look() {
  probeOn();
  water = settledWater(WARM_UP_MS);
  probeOff();
  stillRunning();
  lookedAt = millis();
  haveLook = true;
  const int32_t limit = setting(sensorlink::kLowWaterOxygen);
  bool close = lowWatch.alarm();
  faultWatch.update(water.good);
  if (water.good) {
    lowWatch.update(water.mgl100, limit);
    flatWatch.update(water.percent10, FLAT_PERCENT_10, lookedAt);
    close |= pond::closeToLimit(water.mgl100, goodBefore, lookedAt - goodAt, limit, CLOSE_MGL_100);
    goodBefore = water.mgl100;
    goodAt = lookedAt;
  }
  lookAgainMs = close ? LOOK_CLOSE_MS : LOOK_MS;
  if (readBatteryMv() < BATTERY_SAVE_MV) lookAgainMs = LOOK_LOW_BATTERY_MS;
  if (faultWatch.unsure() || lowWatch.unsure()) lookAgainMs = LOOK_TWICE_MS;
}

void calibrate(pond::Point point) {
  probeOn();
  const pond::Water before = settledWater(CALIBRATE_WARM_UP_MS);
  bool done = before.good && pond::mayCalibrate(point, before.percent10) &&
              writeProbe(oxygenprobe::kCalibration, point == pond::Point::kFull ? 2 : 1);
  if (done) {
    const pond::Water after = settledWater(WARM_UP_MS);
    done = after.good && pond::calibrated(point, after.percent10);
  }
  probeOff();
  stillRunning();
  calibrationFailed = !done;
  flatWatch.restart();
  goodBefore = -1;
  haveLook = false;  // look again before the next report
}

// Acts once when the setting changes, because the receiver may repeat a message. What stands there
// after a restart is an old wish.
bool calibrateIfAsked() {
  const int32_t wish = setting(sensorlink::kCalibrate);
  if (!calibrateKnown) {
    calibrateKnown = true;
    calibrateSeen = wish;
  }
  if (wish == calibrateSeen) return false;
  calibrateSeen = wish;
  calibrationFailed = false;
  if (wish == 0) return false;
  const pond::Point point = pond::pointOf(wish);
  if (point == pond::Point::kNone) calibrationFailed = true;
  else calibrate(point);
  return true;
}

// ---------- What every sensor product has to give ----------

void prepareSensor() {
  digitalWrite(PIN_PROBE_POWER, LOW);
  pinMode(PIN_PROBE_POWER, OUTPUT);
  digitalWrite(PIN_PROBE_POWER, LOW);
  pinMode(PIN_BUS_TX, OUTPUT);
  digitalWrite(PIN_BUS_TX, LOW);
  pinMode(PIN_BUS_RX, INPUT_PULLDOWN);
}

void measure(sensorlink::Report& report, float) {
  calibrateIfAsked();
  // A report soon after a look sends that one, to spare the battery
  if (!haveLook || millis() - lookedAt >= lookAgainMs / 2) look();
  alarmSent = lowWatch.alarm();
  faultSent = fault();
  // A probe that shows the same all day may hang in the air, and must not look like good water. While
  // the warning is on, its number is sent all the same.
  if (water.good && (!flatWatch.flat() || alarmSent)) {
    report.values.add(sensorlink::kDissolvedOxygen, water.mgl100);
    report.values.add(sensorlink::kOxygenSaturation, water.percent10);
    report.values.add(sensorlink::kTemperature, water.celsius10);
  }
  report.values.add(sensorlink::kAlarm, alarmSent);
  report.values.add(sensorlink::kSensorFault, faultSent);
}

// Asked every two seconds during sleep.
bool reportNow() {
  static bool tooEmpty = false;
  if (tooEmpty && millis() - lookedAt < lookAgainMs) return false;
  if (!tooEmpty && calibrateIfAsked()) return true;
  if (millis() - lookedAt >= lookAgainMs) {
    // Leave the probe alone when the battery is nearly empty.
    tooEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (tooEmpty) lookedAt = millis();
    else look();
  }
  if (tooEmpty) return false;
  return lowWatch.alarm() != alarmTold || fault() != faultTold;
}

void reported(bool delivered) {
  if (!delivered) return;
  alarmTold = alarmSent;
  faultTold = faultSent;
}

void setup() { beginNode(); }
void loop() { runNode(); }
