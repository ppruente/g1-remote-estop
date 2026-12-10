// protocol.h - the two radio packets.
//
// Packets are sent as plain structs. Both ends are ESP32-C6 (little-endian),
// so no byte-order conversion is needed. Corrupted frames never get here: the
// Wi-Fi hardware checks every frame with a CRC-32 and drops broken ones.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace estop {
namespace proto {

// Increment whenever a packet layout changes; mismatching firmware is then ignored.
inline constexpr uint8_t VERSION = 2;

// Deliberately not 0/1, so a zeroed or garbled byte is never a valid state.
enum class State : uint8_t { Run = 0xA5, Stop = 0x5A };

inline constexpr uint8_t FLAG_LOW_BATT = 0x01;

// Sender -> receiver, every HEARTBEAT_INTERVAL_MS.
struct __attribute__((packed)) Heartbeat {
  uint8_t version = VERSION;
  State state = State::Stop;
  uint8_t flags = 0;        // FLAG_LOW_BATT
  uint32_t session_id = 0;  // random per sender power-on, never 0
  uint32_t seq = 0;         // starts at 0 per session, +1 per packet
  uint16_t battery_mv = 0;
};

// Receiver -> sender, every STATUS_INTERVAL_MS. Display only: the sender shows
// RUN only if the receiver reports RUN, and warns on a weak signal.
struct __attribute__((packed)) Status {
  uint8_t version = VERSION;
  State state = State::Stop;  // receiver output
  int8_t rssi = 0;            // mean RSSI of the sender's packets in dBm
  uint32_t session_id = 0;    // session the receiver is listening to
};

static_assert(sizeof(Heartbeat) == 13, "Heartbeat layout");
static_assert(sizeof(Status) == 7, "Status layout");

// Copies a received frame into `out`. Returns false if the length, version,
// state or session id is invalid. The two packets differ in length, so a
// Heartbeat is never accepted as a Status and vice versa.
template <typename Packet>
bool decode(const uint8_t* data, size_t len, Packet& out) {
  if (data == nullptr || len != sizeof(Packet)) return false;
  std::memcpy(&out, data, sizeof(Packet));
  return out.version == VERSION && (out.state == State::Run || out.state == State::Stop) && out.session_id != 0;
}

}  // namespace proto
}  // namespace estop
