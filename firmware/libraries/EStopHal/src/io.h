// io.h - LEDs, buzzer, PhotoMOS output (D4), button (D5), battery voltage (A0).
#pragma once

#include <cstdint>

#include <EStopCore.h>

namespace estop {
namespace hal {

// First thing in setup(): D4 LOW (STOP), LEDs and buzzer off, D5 as input.
void ioBegin();

// The ONLY place that drives D4. true = contact open = RUN.
// The receiver calls it with ReceiverFsm::runAllowed(); only the hardware test
// switches D4 by hand (that sketch must never run on the robot).
void setEstopOutput(bool run);

void setIndication(const Indication& i);

// D5 HIGH = button pressed or cable broken.
bool buttonStop();

// One reading of VDC in mV.
uint32_t readVdcMv();

}  // namespace hal
}  // namespace estop
