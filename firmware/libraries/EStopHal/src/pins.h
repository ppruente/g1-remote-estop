// pins.h - pin map of the XIAO ESP32C6 on the E-stop PCB. The only place for pin numbers.
#pragma once

#include <Arduino.h>
#include <cstdint>

namespace estop {
namespace pins {

inline constexpr uint8_t VDC_SENSE = 0;    // D0/A0: VDC via divider R1/R2 (sender only)
inline constexpr uint8_t LED_ON = 1;       // D1: LED "ON" (green), HIGH = on
inline constexpr uint8_t LED_STATUS = 2;   // D2: LED "STATUS" (red), HIGH = on
inline constexpr uint8_t BUZZER = 21;      // D3: gate of Q1 -> active buzzer, HIGH = on (sender only)
inline constexpr uint8_t ESTOP_OUT = 22;   // D4: PhotoMOS U1, HIGH = contact open = RUN, LOW = STOP
inline constexpr uint8_t ESTOP_BTN = 23;   // D5: button J4 (NC), LOW = ok, HIGH = pressed or cable broken
inline constexpr uint8_t RF_SWITCH_ENABLE = 3;  // must be LOW to enable the RF switch
inline constexpr uint8_t ANTENNA_SELECT = 14;   // HIGH = external U.FL antenna

// Do not use: GPIO15 (user LED, strapping pin), GPIO9 (boot button), D6/D7 (UART0).

// Cross-check against the board variant of the Arduino core.
static_assert(VDC_SENSE == A0 && LED_ON == D1 && LED_STATUS == D2 && BUZZER == D3 && ESTOP_OUT == D4 &&
                  ESTOP_BTN == D5 && RF_SWITCH_ENABLE == WIFI_ENABLE && ANTENNA_SELECT == WIFI_ANT_CONFIG,
              "pins.h does not match the XIAO_ESP32C6 board variant");

}  // namespace pins
}  // namespace estop
