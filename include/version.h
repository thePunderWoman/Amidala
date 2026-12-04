// version.h
// Firmware identity and communication-baud constants.
//
// Included by controller.h so every .cpp that pulls in the controller
// header automatically gets these definitions.  FIRMWARE_NAME, VERSION_NUM,
// BUILD_NUM, and BUILD_DATE are used by AmidalaConsole; RDH_BAUD_RATE is used
// by AmidalaController::setup() and the .ino entry point.

#pragma once

#include "board.h"

// Plain C string literals — usable in web_api.h and anywhere F() can't be used
#define FIRMWARE_VERSION   "1.4.1"
#if AMIDALA_BOARD == AMIDALA_BOARD_V2
#define BOARD_REV          "2.0"   // V2 and V2 Lite (one build)
#else
#define BOARD_REV          "1.2"
#endif
#define MCU_VARIANT        "ESP32-S3 N16R8"

// Flash-string versions for Arduino serial output (saves RAM)
#define FIRMWARE_NAME   F("Amidala")
#define VERSION_NUM     F(FIRMWARE_VERSION)
#define BUILD_NUM       F("1")
#define BUILD_DATE      F(__DATE__)

#define RDH_BAUD_RATE   9600
