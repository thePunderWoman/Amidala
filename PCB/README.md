# Amidala PCB

Each hardware version lives in its own folder:

| Folder | Board | Status |
|---|---|---|
| [v1.x](v1.x/) | AmidalaShield: a shield that carries an ESP32-S3 DevKit | Current |
| [v2.x](v2.x/) | A fully integrated board with an ESP32-S3 module on board | In design |
| [v2.x-lite](v2.x-lite/) | V2 Lite: V2 without audio, I2C, the GP block and the SPI header | In design |

[standoffs/](standoffs/) has 3D-printable mounts for V2 and V2 Lite.

[solder-jigs/](solder-jigs/) has 3D-printable jigs that hold the through-hole parts in place for
hand-soldering V2 and V2 Lite.

Each version's electrical design is written in [Stackup](https://github.com/stackup-eda/stackup) KDL
(`stackup/board.kdl`), with its KiCad PCB beside it. All versions share the parts-library pin in
the repository's `manifest.kdl`.
