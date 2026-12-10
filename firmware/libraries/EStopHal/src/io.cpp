// io.cpp - see io.h.
#include "io.h"

#include <Arduino.h>
#include <driver/gpio.h>

#include "pins.h"

namespace estop {
namespace hal {

void ioBegin() {
  // Set the output register LOW before enabling the output -> no HIGH pulse on D4.
  gpio_set_level(static_cast<gpio_num_t>(pins::ESTOP_OUT), 0);
  pinMode(pins::ESTOP_OUT, OUTPUT);
  digitalWrite(pins::ESTOP_OUT, LOW);

  pinMode(pins::LED_ON, OUTPUT);
  pinMode(pins::LED_STATUS, OUTPUT);
  pinMode(pins::BUZZER, OUTPUT);
  setIndication(Indication{});
  pinMode(pins::ESTOP_BTN, INPUT);  // no internal pull-up, R8 is external
}

void setEstopOutput(bool run) { digitalWrite(pins::ESTOP_OUT, run ? HIGH : LOW); }

void setIndication(const Indication& i) {
  digitalWrite(pins::LED_ON, i.led_on ? HIGH : LOW);
  digitalWrite(pins::LED_STATUS, i.led_status ? HIGH : LOW);
  digitalWrite(pins::BUZZER, i.buzzer ? HIGH : LOW);
}

bool buttonStop() { return digitalRead(pins::ESTOP_BTN) == HIGH; }

uint32_t readVdcMv() { return cfg::VDC_DIVIDER_RATIO * analogReadMilliVolts(pins::VDC_SENSE); }

}  // namespace hal
}  // namespace estop
