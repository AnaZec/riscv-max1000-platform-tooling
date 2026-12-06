# MAX1000 Arduino board support

The `arduino/` directory serves as a development sketchbook. Its
`hardware/max1000/riscv/` platform registers the board `MAX1000` with the
fully qualified board name `max1000:riscv:max1000_riscv`.

## Verify board discovery

From the repository root, run the following with Arduino CLI installed.
If you downloaded the CLI into `build/`, use `./build/arduino-cli` in
place of `arduino-cli`.

```bash
export ARDUINO_DIRECTORIES_USER="$PWD/arduino"
export ARDUINO_DIRECTORIES_DATA="$PWD/build/arduino-data"

arduino-cli core update-index
arduino-cli board listall MAX1000
arduino-cli board details --fqbn max1000:riscv:max1000_riscv --show-properties |
  rg '^(build\.(core|variant)(\.path)?=)'
```

Verified with Arduino CLI 1.6.0. The selected core is `arduino` and the
selected variant is `max1000_riscv`. Both paths resolve inside this checkout.

## How a sketch runs

`boards.txt` selects the core and the variant. The core's `Arduino.h`
declares `setup()` and `loop()`, which the sketch supplies. The core's
`main.cpp` calls `setup()` once and then calls `loop()` repeatedly.

Issue #11 adds the compiler and linker recipes. The verified RISC-V
startup in `firmware/init.S` will supply `_start` and call the core's `main()`.

## Source and license

The core and variant sources come from the Arduino package version 0.1.0.
They retain the original Arduino copyright headers. The platform directory
includes the LGPL 2.1 license text in `COPYING.LESSER`.
[Original package](https://github.com/AnaZec/MAX1000-RISC-V-Arduino-installation/blob/main/max1000.zip)
