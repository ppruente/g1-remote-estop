// system.cpp - see system.h.
#include "system.h"

#include <esp_sleep.h>
#include <esp_task_wdt.h>
#include <esp_wifi.h>

namespace estop {
namespace hal {

const char* resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "POWERON";
    case ESP_RST_SW: return "SOFTWARE";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_USB: return "USB (e.g. after flashing)";
    default: return "OTHER";
  }
}

bool watchdogBegin(uint32_t timeout_ms) {
  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms = timeout_ms;
  cfg.idle_core_mask = 0;
  cfg.trigger_panic = true;  // panic -> reset
  // The core may have started the watchdog already: reconfigure it, otherwise start it.
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK && esp_task_wdt_init(&cfg) != ESP_OK) return false;
  return esp_task_wdt_add(nullptr) == ESP_OK;
}

void watchdogFeed() { esp_task_wdt_reset(); }

void triggerWatchdogReset() {
  for (;;) {
    __asm__ __volatile__("");  // spin without feeding the watchdog
  }
}

void deepSleep() {
  esp_wifi_stop();
  esp_deep_sleep_start();  // no wake-up source is configured
}

}  // namespace hal
}  // namespace estop
