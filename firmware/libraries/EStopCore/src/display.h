// display.h - LED and buzzer patterns. All timings are in config.h.
//
// Both devices show the same:
//   LED "ON" (green)      on = powered, battery ok; slow blink (1 Hz) = battery low (sender only)
//   LED "STATUS" (red)    slow blink (1 Hz) = RUN (sender: the receiver reports RUN)
//                         on                = STOP
//                         fast blink        = no link (takes precedence)
//
// Buzzer (sender only):
//   power-on                  1 x short (3 x if the sender starts in STOP)
//   RUN ends                  3 x short - button, receiver locked or link lost
//   battery < BATT_WARN_MV    1 x short, once (again only after charging above threshold + hysteresis)
//   battery < BATT_ALARM_MV   1 x short every 5 min
//   weak signal               2 x short every 3 s (only in RUN)
//   no receiver for 10 min    1 x long (5 s), then deep sleep (EStopSender.ino)
#pragma once

#include <cstdint>

#include "config.h"

namespace estop {

struct Indication {
  bool led_on = false;
  bool led_status = false;
  bool buzzer = false;
};

inline bool blink(uint32_t now_ms, uint32_t half_period_ms) { return (now_ms / half_period_ms) % 2 == 0; }

// LED "STATUS", same rule on both devices.
inline bool statusLed(uint32_t now_ms, bool run, bool link_up) {
  if (!link_up) return blink(now_ms, cfg::BLINK_FAST_HALF_MS);
  if (run) return blink(now_ms, cfg::BLINK_SLOW_HALF_MS);
  return true;  // STOP
}

inline Indication receiverIndication(uint32_t now_ms, bool run, bool link_up) {
  Indication i;
  i.led_on = true;  // powered by the robot, no battery
  i.led_status = statusLed(now_ms, run, link_up);
  return i;  // the receiver has no buzzer
}

// What the sender knows about itself and the receiver.
struct SenderView {
  bool stopped = false;       // sender has latched STOP
  bool receiver_run = false;  // last status from the receiver: RUN
  bool link_up = false;       // status received within STATUS_TIMEOUT_MS
  bool batt_low = false;      // below BATT_WARN_MV
  bool batt_alarm = false;    // below BATT_ALARM_MV
  bool weak_signal = false;   // mean RSSI below RSSI_WARN_DBM
};

class SenderDisplay {
 public:
  Indication update(uint32_t now_ms, const SenderView& v) {
    const bool run = !v.stopped && v.receiver_run && v.link_up;

    if (!started_) {
      started_ = true;
      beep(now_ms, v.stopped ? 3 : 1);
    } else if ((v.stopped && !was_stopped_) || (was_run_ && !run)) {
      beep(now_ms, 3);
    }
    was_stopped_ = v.stopped;
    was_run_ = run;

    // Warnings wait until the current beep sequence has finished.
    if (!v.batt_low) warn_beeped_ = false;
    if (v.batt_low && !warn_beeped_ && !busy(now_ms)) {
      if (!v.batt_alarm) beep(now_ms, 1);  // already in alarm: the alarm beep is enough
      warn_beeped_ = true;
    }
    if (!v.batt_alarm) alarm_beeped_ = false;
    if (v.batt_alarm && !busy(now_ms) &&
        (!alarm_beeped_ || now_ms - last_alarm_beep_ms_ >= cfg::BATT_ALARM_BEEP_INTERVAL_MS)) {
      beep(now_ms, 1);
      last_alarm_beep_ms_ = now_ms;
      alarm_beeped_ = true;
    }
    if (v.weak_signal && run && !busy(now_ms) && now_ms - last_weak_beep_ms_ >= cfg::WEAK_LINK_BEEP_INTERVAL_MS) {
      beep(now_ms, 2);
      last_weak_beep_ms_ = now_ms;
    }

    Indication i;
    i.led_on = !v.batt_low || blink(now_ms, cfg::BLINK_SLOW_HALF_MS);
    i.led_status = statusLed(now_ms, run, v.link_up);
    i.buzzer = busy(now_ms) && ((now_ms - beep_start_ms_) / cfg::BEEP_MS) % 2 == 0;
    return i;
  }

 private:
  // A sequence is `count` x (BEEP_MS on, BEEP_MS off).
  void beep(uint32_t now_ms, uint32_t count) {
    beep_start_ms_ = now_ms;
    beep_count_ = count;
  }
  bool busy(uint32_t now_ms) const { return now_ms - beep_start_ms_ < beep_count_ * 2 * cfg::BEEP_MS; }

  bool started_ = false;
  bool was_stopped_ = false;
  bool was_run_ = false;
  bool warn_beeped_ = false;
  bool alarm_beeped_ = false;
  uint32_t last_alarm_beep_ms_ = 0;
  uint32_t last_weak_beep_ms_ = 0;
  uint32_t beep_start_ms_ = 0;
  uint32_t beep_count_ = 0;
};

}  // namespace estop
