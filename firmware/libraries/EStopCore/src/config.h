// config.h - all tunable constants in one place.
//
// Pure C++17 (no Arduino headers).
#pragma once

#include <cstdint>

namespace estop {
namespace cfg {

// ---- Radio ------------------------------------------------------------------

// Sender: one heartbeat packet every HEARTBEAT_INTERVAL_MS.
inline constexpr uint32_t HEARTBEAT_INTERVAL_MS = 20;

// Receiver: no valid packet for this long -> STOP (about 50 lost packets).
// Long enough that short radio dropouts do not stop the robot; the button still
// stops within one heartbeat while the link is up.
inline constexpr uint32_t LINK_TIMEOUT_MS = 1000;

// Fixed Wi-Fi channel for ESP-NOW, identical on both devices.
// Choose 1, 6 or 11, whichever is least busy at your site.
inline constexpr uint8_t ESPNOW_CHANNEL = 1;

// Receiver -> sender status packet (display only, no safety function).
inline constexpr uint32_t STATUS_INTERVAL_MS = 100;
inline constexpr uint32_t STATUS_TIMEOUT_MS = LINK_TIMEOUT_MS;  // sender shows "no link" after this

// Sender beeps (2 x short every 3 s) while the mean RSSI of one second is below this.
// Range walk with the external antennas: -40 to -50 dBm at 1-2 m, first beeps at 10-15 m,
// link lost at about -92 dBm. This leaves about 20 dB margin.
inline constexpr int32_t RSSI_WARN_DBM = -70;

// ---- Battery (sender only) --------------------------------------------------

// Thresholds from a discharge measurement with the sender running:
//   3500 -> 3400 mV: 2 h 10 min, 3400 -> 3350 mV: 45 min, 3350 -> 3000 mV (brown-out): 1 h 45 min.
inline constexpr uint32_t BATT_WARN_MV = 3500;   // below: LED "ON" blinks, one beep, LOW_BATT flag
inline constexpr uint32_t BATT_ALARM_MV = 3400;  // below: one beep every 5 min
inline constexpr uint32_t BATT_STOP_MV = 3350;   // below: STOP latched
inline constexpr uint32_t BATT_HYST_MV = 10;     // warning/alarm clear only above threshold + this
// Above this the measurement is broken (divider open, ADC saturated) -> STOP latched.
// A Li-ion cell never exceeds 4200 mV; USB without battery reads about 4050 mV.
inline constexpr uint32_t BATT_PLAUSIBLE_MAX_MV = 4500;

inline constexpr uint32_t VDC_DIVIDER_RATIO = 2;  // R1/R2 = 200k/200k: VDC = 2 x A0
inline constexpr uint32_t ADC_AVG_SAMPLES = 16;   // moving average over this many readings

// ---- LEDs and buzzer --------------------------------------------------------

inline constexpr uint32_t BLINK_SLOW_HALF_MS = 500;  // 1 Hz
inline constexpr uint32_t BLINK_FAST_HALF_MS = 125;  // 4 Hz
inline constexpr uint32_t BEEP_MS = 100;
inline constexpr uint32_t BATT_ALARM_BEEP_INTERVAL_MS = 5u * 60u * 1000u;
inline constexpr uint32_t WEAK_LINK_BEEP_INTERVAL_MS = 3000;

// ---- Sender sleep -----------------------------------------------------------

// No status packet from the receiver for this long (counted from power-on): the sender was
// probably forgotten. It beeps for SLEEP_BEEP_MS and goes into deep sleep; only switching it
// off and on wakes it. While the robot is on, the receiver answers and the sender stays awake.
inline constexpr uint32_t SLEEP_AFTER_MS = 10u * 60u * 1000u;
inline constexpr uint32_t SLEEP_BEEP_MS = 5000;

// ---- Watchdog ---------------------------------------------------------------

inline constexpr uint32_t WDT_TIMEOUT_MS = 1000;

// ---- Sanity checks (the build fails if one is violated) ---------------------

static_assert(LINK_TIMEOUT_MS >= 3 * HEARTBEAT_INTERVAL_MS, "timeout must span several heartbeats");
static_assert(ESPNOW_CHANNEL >= 1 && ESPNOW_CHANNEL <= 13, "Wi-Fi channel 1..13 (EU)");
static_assert(BATT_STOP_MV < BATT_ALARM_MV && BATT_ALARM_MV < BATT_WARN_MV, "battery: stop < alarm < warning");
static_assert(STATUS_TIMEOUT_MS >= 2 * STATUS_INTERVAL_MS, "sender needs several status packets per timeout");

}  // namespace cfg
}  // namespace estop
