// moving_average.h - moving average for the battery measurement.
#pragma once

#include <cstddef>
#include <cstdint>

#include "config.h"

namespace estop {

// Rounded mean of the last N values (or fewer while not yet filled).
template <size_t N>
class MovingAverage {
 public:
  void add(uint32_t v) {
    sum_ = sum_ - buf_[idx_] + v;
    buf_[idx_] = v;
    idx_ = (idx_ + 1) % N;
    if (count_ < N) ++count_;
  }

  uint32_t mean() const { return count_ == 0 ? 0 : static_cast<uint32_t>((sum_ + count_ / 2) / count_); }

 private:
  uint32_t buf_[N] = {};
  uint64_t sum_ = 0;
  size_t idx_ = 0;
  size_t count_ = 0;
};

using BatteryAverage = MovingAverage<cfg::ADC_AVG_SAMPLES>;

}  // namespace estop
