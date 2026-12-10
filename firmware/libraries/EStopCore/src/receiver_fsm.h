// receiver_fsm.h - state machine of the receiver on the robot.
//
//   WAITING --(first session that sends RUN)--> RUN (bound to that session)
//                                                 |
//            STOP packet / timeout / other session / error
//                                                 v
//                               LOCKED (STOP until the receiver restarts)
//
// - The order of switching on does not matter: the receiver follows the first
//   session that sends RUN, even if the sender was switched on first.
// - While WAITING, sessions that send STOP (e.g. a sender whose button was
//   pressed before the robot restarted) are ignored; the output is STOP anyway.
// - Once LOCKED, only a restart of the receiver (= robot restart) helps. The G1
//   stays in emergency stop until it is restarted anyway.
// - After a reset other than power-on (watchdog, crash) the receiver starts LOCKED.
//
// The class does not touch hardware: time and raw packets come in as parameters,
// the hardware layer drives D4 from runAllowed() only.
#pragma once

#include <cstddef>
#include <cstdint>

#include "protocol.h"

namespace estop {

enum class ReceiverState : uint8_t { Waiting, Run, Locked };

enum class LockReason : uint8_t {
  None,
  StopPacket,       // sender sent STOP
  Timeout,          // no valid packet for LINK_TIMEOUT_MS
  OtherSession,     // a different session appeared (sender restarted)
  NotPowerOnReset,  // receiver started after watchdog, brown-out, crash or flashing
  HardwareError,    // ESP-NOW or the watchdog could not be started
};

const char* toString(ReceiverState s);
const char* toString(LockReason r);

class ReceiverFsm {
 public:
  // Call once at start-up. power_on_reset: esp_reset_reason() == ESP_RST_POWERON.
  void begin(uint32_t now_ms, bool power_on_reset);

  // Raw frame from the paired sender MAC. Returns true if it was a valid,
  // new heartbeat; only those count for the timeout.
  bool onFrame(const uint8_t* data, size_t len, uint32_t now_ms);

  // Call cyclically, independent of packet reception: timeout check.
  void tick(uint32_t now_ms);

  // Hardware error -> LOCKED.
  void fault() { lock(LockReason::HardwareError); }

  // The only source for D4 = HIGH.
  bool runAllowed() const { return state_ == ReceiverState::Run; }

  ReceiverState state() const { return state_; }
  LockReason lockReason() const { return reason_; }
  bool linkUp() const { return link_up_; }       // valid packet within LINK_TIMEOUT_MS
  uint32_t session() const { return session_; }  // last session seen, 0 = none yet
  uint32_t lostPackets() const { return lost_; }  // gaps in seq since start
  uint16_t senderBatteryMv() const { return battery_mv_; }
  uint8_t senderFlags() const { return flags_; }

 private:
  void lock(LockReason r);
  void checkTimeout(uint32_t now_ms);

  ReceiverState state_ = ReceiverState::Waiting;
  LockReason reason_ = LockReason::None;
  uint32_t session_ = 0;
  uint32_t last_seq_ = 0;
  uint32_t last_rx_ms_ = 0;
  bool link_up_ = false;
  uint32_t lost_ = 0;
  uint16_t battery_mv_ = 0;
  uint8_t flags_ = 0;
};

}  // namespace estop
