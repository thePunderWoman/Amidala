// board.h
// Which Amidala board this firmware is built for. Set by the PlatformIO
// environment (-DAMIDALA_BOARD=2 in env:esp32s3-v2); unset means V1.
//
// The board decides the GPIO map (pin_config.h) and the reassignable pin
// pool (pin_assignment.h). Everything else is a runtime setting. Kept in its
// own header, free of Arduino and pin macros, so both of those headers and
// the native tests can include it.
//
//   V1: the V1.x shield on an ESP32-S3 DevKitC-1 N16R8 (PCB/v1.x).
//   V2: the integrated V2 board and V2 Lite (PCB/v2.x, PCB/v2.x-lite). Lite
//       leaves GP1-GP3, I2C, the SPI header and the audio DAC unconnected,
//       so the V2 build runs on it unchanged.

#pragma once

#define AMIDALA_BOARD_V1 1
#define AMIDALA_BOARD_V2 2

#ifndef AMIDALA_BOARD
#define AMIDALA_BOARD AMIDALA_BOARD_V1
#endif

// MAIN_SERIAL_LABEL: the silkscreen name of the UART0 header (GPIO43/44),
// the fixed WCB / main serial out. Serial 1 and Serial 2 keep their names on
// both boards.
#if AMIDALA_BOARD == AMIDALA_BOARD_V1
#define MAIN_SERIAL_LABEL  "Serial 0"
#elif AMIDALA_BOARD == AMIDALA_BOARD_V2
#define MAIN_SERIAL_LABEL  "Serial 3"
#else
#error "AMIDALA_BOARD must be AMIDALA_BOARD_V1 (1) or AMIDALA_BOARD_V2 (2)"
#endif
