// espnow_link.h - ESP-NOW link to exactly one peer.
//
// Wi-Fi station mode without a connection, fixed channel, unicast. The receive
// callback runs in the Wi-Fi task: it drops frames from other MAC addresses and
// only queues the raw frame; the frame is checked in loop() by the state machine.
#pragma once

#include <cstddef>
#include <cstdint>

namespace estop {
namespace hal {

struct RxFrame {
  uint8_t data[16];  // larger than any packet; longer frames are cut and then rejected by length
  uint16_t len;      // real length of the received frame
  int8_t rssi;       // dBm
};

// Selects the external antenna and starts ESP-NOW. false on error.
bool linkBegin(const uint8_t peer_mac[6]);

bool linkSend(const void* data, size_t len);

// Non-blocking; false if nothing is pending.
bool linkReceive(RxFrame& out);

}  // namespace hal
}  // namespace estop
