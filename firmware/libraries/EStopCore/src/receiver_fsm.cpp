// receiver_fsm.cpp - see receiver_fsm.h.
#include "receiver_fsm.h"

#include "config.h"

namespace estop {

const char* toString(ReceiverState s) {
  switch (s) {
    case ReceiverState::Waiting: return "WAITING";
    case ReceiverState::Run: return "RUN";
    case ReceiverState::Locked: return "LOCKED";
  }
  return "unknown";
}

const char* toString(LockReason r) {
  switch (r) {
    case LockReason::None: return "none";
    case LockReason::StopPacket: return "stop_packet";
    case LockReason::Timeout: return "timeout";
    case LockReason::OtherSession: return "other_session";
    case LockReason::NotPowerOnReset: return "not_power_on_reset";
    case LockReason::HardwareError: return "hardware_error";
  }
  return "unknown";
}

void ReceiverFsm::begin(uint32_t now_ms, bool power_on_reset) {
  last_rx_ms_ = now_ms;
  if (!power_on_reset) lock(LockReason::NotPowerOnReset);
}

void ReceiverFsm::lock(LockReason r) {
  if (state_ == ReceiverState::Locked) return;  // keep the first reason
  state_ = ReceiverState::Locked;
  reason_ = r;
}

void ReceiverFsm::checkTimeout(uint32_t now_ms) {
  if (now_ms - last_rx_ms_ < cfg::LINK_TIMEOUT_MS) return;  // unsigned: millis() overflow is fine
  link_up_ = false;
  if (state_ == ReceiverState::Run) lock(LockReason::Timeout);
}

void ReceiverFsm::tick(uint32_t now_ms) { checkTimeout(now_ms); }

bool ReceiverFsm::onFrame(const uint8_t* data, size_t len, uint32_t now_ms) {
  checkTimeout(now_ms);  // detect a gap even if tick() was not called in time

  proto::Heartbeat p;
  if (!proto::decode(data, len, p)) return false;
  const bool new_session = p.session_id != session_;
  if (!new_session && p.seq <= last_seq_) return false;  // duplicate or old packet

  if (!new_session) lost_ += p.seq - last_seq_ - 1;
  session_ = p.session_id;
  last_seq_ = p.seq;
  last_rx_ms_ = now_ms;
  link_up_ = true;
  battery_mv_ = p.battery_mv;
  flags_ = p.flags;

  switch (state_) {
    case ReceiverState::Waiting:
      if (p.state == proto::State::Run) state_ = ReceiverState::Run;  // bind to this session
      break;
    case ReceiverState::Run:
      if (new_session) {
        lock(LockReason::OtherSession);
      } else if (p.state == proto::State::Stop) {
        lock(LockReason::StopPacket);
      }
      break;
    case ReceiverState::Locked:
      break;
  }
  return true;
}

}  // namespace estop
