// Arithmetic and rules of the pond oxygen sensor. It uses no Arduino code, so it can also be tested on
// a computer: tests/run.sh
#pragma once
#include <math.h>
#include <stdint.h>

#include "oxygen_probe.h"

namespace pond {

// ---------- How much oxygen water can hold ----------

// Air pressure at a height above the sea, in kPa (standard atmosphere)
inline double pressureKpa(int32_t heightM) { return 101.325 * pow(1 - 2.25577e-5 * heightM, 5.25588); }

// Milligrams of oxygen in a litre of water that is in balance with the air: Benson and Krause, as
// used in the Standard Methods for water. saltGl is taken as parts per thousand.
inline double fullMgl(double celsius, double saltGl, double kpa) {
  const double t = celsius + 273.15;
  const double fresh = -139.34411 + 1.575701e5 / t - 6.642308e7 / (t * t) + 1.243800e10 / (t * t * t) -
                       8.621949e11 / (t * t * t * t);
  const double salt = saltGl * (1.7674e-2 - 10.754 / t + 2140.7 / (t * t));
  const double atm = kpa / 101.325;
  const double vapour = exp(11.8571 - 3840.70 / t - 216961.0 / (t * t));
  const double theta = 0.000975 - 1.426e-5 * celsius + 6.436e-8 * celsius * celsius;
  return exp(fresh - salt) * atm * (1 - vapour / atm) * (1 - theta * atm) / ((1 - vapour) * (1 - theta));
}

// ---------- Can the reading be true? ----------

struct Water {
  bool good = false;
  int32_t mgl100 = 0;      // hundredths of a milligram per litre
  int32_t percent10 = 0;   // tenths of a percent
  int32_t celsius10 = 0;
};

// The probe tells the oxygen twice, as mg/litre and as a share of what the water can hold. Together
// with the temperature, one follows from the other, so a probe with damaged numbers gives itself away.
// Its manual calls the share a percentage, but shows 0.918 for 91.8 %, so both are understood.
inline Water judge(const oxygenprobe::Reading& r, int32_t saltGl, int32_t heightM) {
  Water w;
  // Written so that "not a number" fails too
  if (!(r.celsius > -2 && r.celsius < 50)) return w;
  if (!(r.mgl > -0.2f && r.mgl < 25)) return w;
  if (!(r.saturation > -3 && r.saturation < 260)) return w;
  const double share = r.mgl / fullMgl(r.celsius, saltGl, pressureKpa(heightM));
  const double asShare = r.saturation, asPercent = r.saturation / 100.0;
  const double told = fabs(asShare - share) <= fabs(asPercent - share) ? asShare : asPercent;
  if (fabs(told - share) > 0.05 + 0.12 * fabs(share)) return w;
  w.good = true;
  w.mgl100 = r.mgl < 0 ? 0 : static_cast<int32_t>(lround(r.mgl * 100.0));
  w.percent10 = told < 0 ? 0 : static_cast<int32_t>(lround(told * 1000));
  w.celsius10 = static_cast<int32_t>(lround(r.celsius * 10.0));
  return w;
}

// The probe is believed once it agrees with what it said ten seconds before.
class Settling {
 public:
  void add(int32_t mgl100, int32_t percent10) {
    for (uint8_t i = KEPT - 1; i > 0; i--) {
      mgl_[i] = mgl_[i - 1];
      percent_[i] = percent_[i - 1];
    }
    mgl_[0] = mgl100;
    percent_[0] = percent10;
    if (count_ < KEPT) count_++;
  }
  void restart() { count_ = 0; }
  bool still() const {
    if (count_ < KEPT) return false;
    for (uint8_t i = 1; i < KEPT; i++) {
      if (apart(mgl_[0], mgl_[i]) > 20 || apart(percent_[0], percent_[i]) > 25) return false;
    }
    return true;
  }

 private:
  static constexpr uint8_t KEPT = 6;  // two seconds apart
  static int32_t apart(int32_t a, int32_t b) { return a > b ? a - b : b - a; }
  int32_t mgl_[KEPT] = {}, percent_[KEPT] = {};
  uint8_t count_ = 0;
};

// ---------- Warnings ----------

// Two low looks in a row make a warning, so that one bubble or stray reading does not. Two looks well
// above the limit end it. A look that failed changes nothing: silence is not good water.
class LowWatch {
 public:
  bool update(int32_t mgl100, int32_t limit10) {
    const int32_t limit = limit10 * 10;
    if (alarm_ ? mgl100 >= limit + kBack : mgl100 < limit) {
      if (++count_ >= 2) {
        alarm_ = !alarm_;
        count_ = 0;
      }
    } else {
      count_ = 0;
    }
    return alarm_;
  }
  bool alarm() const { return alarm_; }
  bool unsure() const { return count_ > 0; }  // look again soon

 private:
  static constexpr int32_t kBack = 50;  // 0.5 mg/litre above the limit
  bool alarm_ = false;
  uint8_t count_ = 0;
};

// Two bad looks in a row make a fault, and one good look ends it.
class FaultWatch {
 public:
  void update(bool good) { bad_ = good ? 0 : bad_ < 2 ? bad_ + 1 : 2; }
  bool fault() const { return bad_ >= 2; }
  bool unsure() const { return bad_ == 1; }

 private:
  uint8_t bad_ = 0;
};

// Says yes when the saturation has not moved by `least` for a whole day.
class FlatWatch {
 public:
  bool update(int32_t percent10, int32_t least, uint32_t now) {
    if (least <= 0) return flat_ = false;
    if (any_) {
      if (percent10 < low_) low_ = percent10;
      if (percent10 > high_) high_ = percent10;
    }
    if (!any_ || high_ - low_ >= least) {
      any_ = true;
      flat_ = false;
      low_ = high_ = percent10;
      since_ = now;
    } else if (now - since_ >= DAY_MS) {
      flat_ = true;  // stays until the reading moves
    }
    return flat_;
  }
  void restart() { any_ = flat_ = false; }
  bool flat() const { return flat_; }

 private:
  static constexpr uint32_t DAY_MS = 86400000;
  bool any_ = false, flat_ = false;
  int32_t low_ = 0, high_ = 0;
  uint32_t since_ = 0;
};

// Close to the limit, or falling so fast that it would be there within an hour
inline bool closeToLimit(int32_t mgl100, int32_t before100, uint32_t betweenMs, int32_t limit10, int32_t close100) {
  const int32_t above = mgl100 - limit10 * 10;
  if (above < close100) return true;
  if (before100 < 0 || betweenMs < 300000 || betweenMs > 2 * 3600000UL) return false;
  const int64_t fallPerHour = static_cast<int64_t>(before100 - mgl100) * 3600000 / betweenMs;
  return fallPerHour >= above;
}

// ---------- Calibration ----------

enum class Point : uint8_t { kNone, kZero, kFull };

// The setting `calibrate` is the true saturation x 100: 10000 for 100 %. Water without oxygen would be
// 0, but 0 means "nothing to do", so 1 stands for it. The probe knows no other points.
inline Point pointOf(int32_t setting) {
  return setting == 10000 ? Point::kFull : setting == 1 ? Point::kZero : Point::kNone;
}

// Refuses a calibration that can only be a mistake, such as a probe that is still in the pond at dawn.
inline bool mayCalibrate(Point p, int32_t percent10) {
  if (p == Point::kFull) return percent10 >= 700 && percent10 <= 1300;
  if (p == Point::kZero) return percent10 <= 150;
  return false;
}

inline bool calibrated(Point p, int32_t percent10) {
  return p == Point::kFull ? percent10 >= 970 && percent10 <= 1030 : percent10 <= 20;
}

}  // namespace pond
