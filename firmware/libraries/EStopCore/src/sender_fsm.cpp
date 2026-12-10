// sender_fsm.cpp - see sender_fsm.h.
#include "sender_fsm.h"

#include "config.h"

namespace estop {

const char* toString(StopReason r) {
  switch (r) {
    case StopReason::None: return "none";
    case StopReason::NotStarted: return "not_started";
    case StopReason::NotPowerOnReset: return "not_power_on_reset";
    case StopReason::ButtonAtStart: return "button_at_start";
    case StopReason::Button: return "button";
    case StopReason::BatteryLow: return "battery_low";
    case StopReason::BatteryImplausible: return "battery_implausible";
    case StopReason::HardwareError: return "hardware_error";
  }
  return "unknown";
}

namespace {

StopReason batteryStopReason(uint32_t vdc_mv) {
  if (vdc_mv > cfg::BATT_PLAUSIBLE_MAX_MV) return StopReason::BatteryImplausible;
  if (vdc_mv < cfg::BATT_STOP_MV) return StopReason::BatteryLow;
  return StopReason::None;
}

// Hysteresis: set below the threshold, cleared only at threshold + BATT_HYST_MV.
void hysteresis(bool& below, uint32_t vdc_mv, uint32_t threshold) {
  if (vdc_mv < threshold) {
    below = true;
  } else if (vdc_mv >= threshold + cfg::BATT_HYST_MV) {
    below = false;
  }
}

}  // namespace

void SenderFsm::latch(StopReason r) {
  if (reason_ == StopReason::None || reason_ == StopReason::NotStarted) reason_ = r;
}

void SenderFsm::updateBattery(uint32_t vdc_mv) {
  vdc_mv_ = vdc_mv;
  hysteresis(batt_low_, vdc_mv, cfg::BATT_WARN_MV);
  hysteresis(batt_alarm_, vdc_mv, cfg::BATT_ALARM_MV);
}

void SenderFsm::start(uint32_t session_id, bool power_on_reset, bool button_stop, uint32_t vdc_mv) {
  session_id_ = session_id;
  updateBattery(vdc_mv);
  const StopReason battery = batteryStopReason(vdc_mv);

  if (!power_on_reset) {
    latch(StopReason::NotPowerOnReset);
  } else if (button_stop) {
    latch(StopReason::ButtonAtStart);
  } else if (battery != StopReason::None) {
    latch(battery);
  } else if (reason_ == StopReason::NotStarted) {
    reason_ = StopReason::None;  // all start checks passed and no fault() before: RUN allowed
  }
}

void SenderFsm::update(bool button_stop, uint32_t vdc_mv) {
  updateBattery(vdc_mv);
  if (!runAllowed()) return;
  const StopReason battery = batteryStopReason(vdc_mv);
  if (button_stop) {
    latch(StopReason::Button);
  } else if (battery != StopReason::None) {
    latch(battery);
  }
}

proto::Heartbeat SenderFsm::nextPacket() {
  proto::Heartbeat p;
  p.state = runAllowed() ? proto::State::Run : proto::State::Stop;
  p.flags = batt_low_ ? proto::FLAG_LOW_BATT : uint8_t{0};
  p.session_id = session_id_;
  p.seq = seq_++;  // wraps after 2.7 years of operation; the receiver then rejects packets -> timeout -> STOP
  p.battery_mv = static_cast<uint16_t>(vdc_mv_ > 0xFFFF ? 0xFFFF : vdc_mv_);
  return p;
}

}  // namespace estop
