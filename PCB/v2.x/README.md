# Amidala V2 PCB

In design. V2 replaces the V1 shield and DevKit with a single board: an ESP32-S3-WROOM-1-N16R8
module on board, 5 V in from a DroidPowerSense board, classic CAN, a socketed XBee, an SD card,
native audio, and JST-XH connectors throughout.

The electrical design is Stackup KDL in [stackup/](stackup/), with every sheet in place: power,
comms, radio, SPI, I/O and servos, UI, and audio. Layout is next. Project footprints are in
`libraries/AmidalaV2.pretty`, registered in [fp-lib-table](fp-lib-table) for the KiCad project
that will live here. Manufacturer datasheets are in [datasheets/](datasheets/). The current board
is [V1](../v1.x/).
