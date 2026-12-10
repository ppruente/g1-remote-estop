// pairing.h - includes pairing_local.h (MAC addresses) or stops the build with a hint.
// Included by EStopSender and EStopReceiver only; the hardware test does not need it.
#pragma once

#if __has_include("pairing_local.h")
#include "pairing_local.h"
#else
#error "pairing_local.h missing: copy pairing_local.example.h in firmware/libraries/EStopHal/src to pairing_local.h and enter the MAC addresses."
#endif
