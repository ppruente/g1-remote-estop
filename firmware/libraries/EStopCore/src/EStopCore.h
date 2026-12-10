// EStopCore.h - core logic of the wireless E-stop: protocol, state machines, display.
//
// Pure C++17: no Arduino, ESP-IDF or FreeRTOS headers anywhere in this library.
// The state machines get time and events as parameters and never touch hardware.
#pragma once

#include "config.h"
#include "display.h"
#include "moving_average.h"
#include "protocol.h"
#include "receiver_fsm.h"
#include "sender_fsm.h"
