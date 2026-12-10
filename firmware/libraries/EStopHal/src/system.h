// system.h - reset reason, task watchdog, deep sleep.
#pragma once

#include <cstdint>

#include <esp_system.h>

namespace estop {
namespace hal {

const char* resetReasonText(esp_reset_reason_t r);

// Only a real power-on may start a RUN-capable session.
// Note: the reset button of the XIAO also reports POWERON (measured).
inline bool isPowerOnReset() { return esp_reset_reason() == ESP_RST_POWERON; }

// Arm the task watchdog for the calling task (loop); false on error. Then feed it.
bool watchdogBegin(uint32_t timeout_ms);
void watchdogFeed();

// Test command: blocks without feeding the watchdog -> reset with reason TASK_WDT.
// It can only cause a STOP, never a RUN.
[[noreturn]] void triggerWatchdogReset();

// Radio off and deep sleep without a wake-up source: the board only starts again when it is
// switched off and on (reset reason POWERON, new session).
[[noreturn]] void deepSleep();

}  // namespace hal
}  // namespace estop
