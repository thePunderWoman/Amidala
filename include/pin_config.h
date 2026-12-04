// pin_config.h
// Hardware pin assignments and serial port mappings for Amidala Firmware.
// All physical I/O pin numbers and serial port aliases are defined here so
// that wiring changes require edits in exactly one place.
//
// Two boards, chosen at build time by AMIDALA_BOARD (see board.h):
//   V1: ESP32-S3 DevKitC-1 N16R8 on the V1.x shield (PCB/v1.x).
//   V2: ESP32-S3-WROOM-1-N16R8 on the integrated V2 / V2 Lite board
//       (PCB/v2.x, PCB/v2.x-lite; the GPIO map is in PCB/v2.x/stackup/board.kdl).
//
// The servo, digital-out, analog, PPM and Hall pins below are only the
// compiled-in defaults and fallbacks: at runtime each header's role comes
// from the Pins page (pin_assignment.h, params.pinRole[]).
//
// Note: RDH_SERIAL (see rdh_serial.h) must be resolved before this header is
// included — it shares Serial0's RX/TX pins with the SERIAL macro below.

#pragma once

#include "board.h"

#if AMIDALA_BOARD == AMIDALA_BOARD_V1

// ---- Servo output pins (LEDC PWM via ServoDispatchESP32) --------------------
// 3 active channels: right drive, left drive, throttle. SERVO4 defined but unassigned.

#define SERVO1_PIN  3   // Drive Right
#define SERVO2_PIN  4   // Drive Left
#define SERVO3_PIN  5   // Throttle / speed-control
#define SERVO4_PIN  6

// ---- Digital output pins ----------------------------------------------------
// 4 channels on this PCB (v1.2).
// DRIVE_ACTIVE / DOME_ACTIVE are not wired; setDigitalPin() treats a 0 entry
// as absent.

#define DOUT1_PIN   39
#define DOUT2_PIN   40
#define DOUT3_PIN   41
#define DOUT4_PIN   42

// ---- Hall-effect sensor (RoboClaw dome drive) --------------------------------
// Wired to the Digital 2 header (GPIO40).  All ESP32-S3 GPIOs support
// external interrupts, so any digital pin would work here.

#define DOME_HALL_PIN  40

// ---- PPM RC input -----------------------------------------------------------

#define PPMIN_PIN   47

// ---- Analog inputs (ADC1, WiFi-safe) ----------------------------------------

#define ANALOG1_PIN  1   // ADC1_0
#define ANALOG2_PIN  2   // ADC1_1

// ---- Serial1 (UART1 / Serial 1 header) --------------------------------------
// GPIO17 TX / GPIO18 RX. Real hardware UART1; explicit pins required since
// ESP32-S3 UART1 has no hardware-fixed default pins. Reassignable (issue
// #147) between the dome and drive serial links -- see serial_assignment.h.
// Historically only used by the RoboClaw dome (as ROBOCLAW_RX_PIN/TX_PIN in
// drive_config.h, same GPIOs) before reassignment existed.

#define SERIAL1_TX_PIN  17
#define SERIAL1_RX_PIN  18

// ---- AUX serial (UART2 / Serial 2 header) -----------------------------------
// GPIO21 TX / GPIO38 RX.  Always compiled in; enabled at runtime via auxserial3=.

#define AUX_SERIAL_TX_PIN  21
#define AUX_SERIAL_RX_PIN  38

// ---- XBee and the spare SPI chip select -------------------------------------

#define XBEE_CS_PIN        7
#define XBEE_ATTN_PIN     16
#define XBEE_SLEEP_PIN    15
#define SPI_SPARE_CS_PIN  14

#elif AMIDALA_BOARD == AMIDALA_BOARD_V2

// ---- Servo outputs (SERVO 1-4 headers) --------------------------------------
// Each has 220 Ω in series and a 10 kΩ pull-down, so it idles low through
// reset.

#define SERVO1_PIN  2
#define SERVO2_PIN  1
#define SERVO3_PIN  7
#define SERVO4_PIN  15

// ---- Hall-effect sensor (HALL header) ---------------------------------------
// 1 kΩ in series, 10 kΩ pull-up to 3.3 V and 10 nF to GND on the board, for
// an open-drain sensor.

#define DOME_HALL_PIN  14

// ---- GP block (GP 1, GP 2, GP 3 / PPM) --------------------------------------
// General-purpose pins, ADC1-capable. GP3 doubles as the RC receiver's PPM
// input. Not connected on V2 Lite.

#define GP1_PIN      6   // ADC1_CH5
#define GP2_PIN      5   // ADC1_CH4
#define GP3_PIN      4   // ADC1_CH3
#define PPMIN_PIN    GP3_PIN

// Analog defaults, used only to seed random() at boot (a floating GP pin is
// fine for that).
#define ANALOG1_PIN  GP1_PIN
#define ANALOG2_PIN  GP2_PIN

// ---- Serial1 (UART1 / SERIAL 1 header) --------------------------------------
// Reassignable (issue #147) between the dome and drive serial links -- see
// serial_assignment.h.

#define SERIAL1_TX_PIN  39
#define SERIAL1_RX_PIN  40

// ---- AUX serial (UART2 / SERIAL 2 header) -----------------------------------

#define AUX_SERIAL_TX_PIN  41
#define AUX_SERIAL_RX_PIN  42

// ---- XBee and the SPI header's chip select ----------------------------------
// ATTN has a 10 kΩ pull-up on the board. V2 has no XBee SLEEP line.
// SPI_SPARE_CS_PIN is the external SPI header's CS (10 kΩ pull-up; not
// connected on V2 Lite).

#define XBEE_CS_PIN       21
#define XBEE_ATTN_PIN     47
#define SPI_SPARE_CS_PIN   3

// ---- Status LED --------------------------------------------------------------
// Green LED through 1 kΩ to GND, lit by driving the pin high. GPIO46 is a
// strapping pin that must be low at reset; the LED holds it there.

#define STATUS_LED_PIN  46

// ---- Reserved: wired on the board, no driver yet ----------------------------
// Classic CAN (TCAN334) and the I2S DAC (PCM5102A; not fitted on V2 Lite).
// AUDIO_MUTE_N (GPIO45) is a strapping pin held low by the DAC's pull-down.

#define CAN_TX_PIN        48
#define CAN_RX_PIN        38
#define I2S_BCLK_PIN      16
#define I2S_LRCK_PIN      17
#define I2S_DOUT_PIN      18
#define AUDIO_MUTE_N_PIN  45

#endif  // AMIDALA_BOARD

// ---- Common to both boards --------------------------------------------------

#define AUX_SERIAL  Serial2

// ---- SD card chip-select pin ------------------------------------------------

#define SD_CS_PIN   10

// ---- SPI bus pins (shared by the XBee, the SD card and the SPI header) ------

#define SPI_MOSI_PIN      11
#define SPI_MISO_PIN      13
#define SPI_SCK_PIN       12

// ---- I2C bus pins -----------------------------------------------------------

#define I2C_SDA_PIN  8
#define I2C_SCL_PIN  9


// ---- Serial port assignments ------------------------------------------------
// Serial  = USB-CDC console  (ARDUINO_USB_CDC_ON_BOOT=1)
// Serial0 = UART0 GPIO43/44  WCB / body controller out  (was Serial3 on Mega;
//           silkscreen "Serial 0" on V1, "SERIAL 3" on V2)
// Serial1 = UART1            dome or drive serial link  (SERIAL1_*_PIN above)
// Serial2 = UART2            AUX_SERIAL                  (AUX_SERIAL_*_PIN above)
//
// Always pass explicit pin args to Serial0/Serial1.begin(): on ESP32-S3 the
// GPIO matrix routes UARTs to whatever pins you specify, and board-variant
// defaults may not match the Amidala PCB wiring.

#define SERIAL0_RX_PIN  44   // UART0 RX — WCB / body controller out
#define SERIAL0_TX_PIN  43   // UART0 TX

#define CONSOLE_SERIAL  Serial   // USB-CDC

// SERIAL (downstream WCB output) — ESP32 Arduino.h defines SERIAL as 0x0
// (a UART index constant).  Undefine it so we can use SERIAL as a Stream alias.
// DOME_DRIVE_SERIAL / DRIVE_SERIAL no longer need to suppress this: drive and
// dome serial links use AUX_SERIAL (UART2), not Serial0 — see
// drive_config.h. Only RDH_SERIAL, which shares Serial0's RX/TX pins (see
// AmidalaFirmware.ino), still genuinely conflicts.
#if !defined(RDH_SERIAL)
#undef  SERIAL
#define SERIAL  Serial0          // UART0, GPIO43/44 — WCB serial out
#endif
