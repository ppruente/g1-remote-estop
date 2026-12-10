// sender_fsm.h - state machine of the hand-held sender.
//
// RUN allowed -> STOP latched is a one-way street until the sender is switched off.
// The class does not touch hardware: reset reason, button and battery voltage come
// in as parameters, packets go out as return values.
#pragma once

#include <cstdint>

#include "protocol.h"

namespace estop {

// First reason that latched STOP (later reasons do not overwrite it).
enum class StopReason : uint8_t {
  None,                // RUN allowed
  NotStarted,          // start() not called yet
  NotPowerOnReset,     // started after watchdog, brown-out, crash, software reset or flashing
  ButtonAtStart,       // button pressed (or cable broken) at power-on
  Button,              // button pressed (or cable broken) during operation
  BatteryLow,          // below BATT_STOP_MV
  BatteryImplausible,  // above BATT_PLAUSIBLE_MAX_MV
  HardwareError,       // ESP-NOW or the watchdog could not be started
};
const char* toString(StopReason r);

class SenderFsm {
 public:
  // Call once at power-up, before the first packet.
  //   session_id:     new random value != 0 on every power-up
  //   power_on_reset: esp_reset_reason() == ESP_RST_POWERON
  //   button_stop:    D5 HIGH (pressed or cable broken)
  //   vdc_mv:         averaged battery voltage
  void start(uint32_t session_id, bool power_on_reset, bool button_stop, uint32_t vdc_mv);

  // Call cyclically. A pressed button latches STOP immediately.
  void update(bool button_stop, uint32_t vdc_mv);

  // Hardware error -> STOP latched.
  void fault() { latch(StopReason::HardwareError); }

  // Next heartbeat; seq increases by one afterwards. Only STOP once latched.
  proto::Heartbeat nextPacket();

  bool runAllowed() const { return reason_ == StopReason::None; }
  StopReason stopReason() const { return reason_; }
  bool batteryLow() const { return batt_low_; }      // below BATT_WARN_MV
  bool batteryAlarm() const { return batt_alarm_; }  // below BATT_ALARM_MV
  uint32_t sessionId() const { return session_id_; }
  uint32_t nextSeq() const { return seq_; }
  uint32_t vdcMv() const { return vdc_mv_; }

 private:
  void latch(StopReason r);
  void updateBattery(uint32_t vdc_mv);

  StopReason reason_ = StopReason::NotStarted;  // anything but None = STOP
  uint32_t session_id_ = 0;
  uint32_t seq_ = 0;
  uint32_t vdc_mv_ = 0;
  bool batt_low_ = false;
  bool batt_alarm_ = false;
};

}  // namespace estop
