# Amidala PCB

Each hardware version lives in its own folder:

| Folder | Board | Status |
|---|---|---|
| [v1.x](v1.x/) | AmidalaShield: a shield that carries an ESP32-S3 DevKit | Current |
| [v2.x](v2.x/) | A fully integrated board with an ESP32-S3 module on board | In design |

Each version's electrical design is written in [Stackup](https://github.com/stackup-eda/stackup) KDL
(`stackup/board.kdl`), with its KiCad PCB beside it. All versions share the parts-library pin in
the repository's `manifest.kdl`.
