// pairing_local.example.h - TEMPLATE for pairing_local.h (checked in).
//
// Copy this file to pairing_local.h in the same folder and enter the Wi-Fi MAC
// addresses of your two boards (the hardware test sketch EStopHwTest prints them).
// pairing_local.h is in .gitignore. Build sender and receiver with the same file.
#pragma once

#include <cstdint>

namespace estop {
namespace pairing {

inline constexpr uint8_t SENDER_MAC[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};    // hand-held sender
inline constexpr uint8_t RECEIVER_MAC[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};  // receiver on the robot

}  // namespace pairing
}  // namespace estop
