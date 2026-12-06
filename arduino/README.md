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

The RISC-V startup in `firmware/init.S` supplies `_start` and calls the
core's `main()`. The platform links with `firmware/bram_sdram.lds`.

## Source and license

The core and variant sources come from the Arduino package version 0.1.0.
They retain the original Arduino copyright headers. The platform directory
includes the LGPL 2.1 license text in `COPYING.LESSER`.
[Original package](https://github.com/AnaZec/MAX1000-RISC-V-Arduino-installation/blob/main/max1000.zip)

## Build and inspect the LED sketch

Run from the repository root with the RISC-V toolchain installed at
`/opt/riscv32` and Arduino CLI 1.6.0 available under `build/`.

```bash
export ARDUINO_DIRECTORIES_USER="$PWD/arduino"
export ARDUINO_DIRECTORIES_DATA="$PWD/build/arduino-data"
export CROSS_COMPILE=/opt/riscv32/bin/riscv32-unknown-elf-

./build/arduino-cli compile --clean --verbose \
  --fqbn max1000:riscv:max1000_riscv \
  --build-path "$PWD/build/arduino-led" \
  "$PWD/arduino/examples/Max1000Led"

"${CROSS_COMPILE}readelf" -h -A -l -SW build/arduino-led/Max1000Led.ino.elf
"${CROSS_COMPILE}objdump" -d -C build/arduino-led/Max1000Led.ino.elf
wc -c build/arduino-led/Max1000Led.ino.bin
sha256sum build/arduino-led/Max1000Led.ino.bin
```

The verified build produced the ELF, BIN, and map under `build/arduino-led/`.
The 140-byte BIN contains the BRAM load segment at `0x00000000`.
The ELF entry point is `_start` at `0x00000000`, and the ISA attribute is
`rv32i2p1_zmmul1p0`. In `setup()`, the instruction at `0x18` stores `0x21`
as a byte at `0x10000000`. The 2 KiB stack is reserved in SDRAM and has
zero file bytes.

BIN SHA-256 for the verified build
`a535212d1ac7887cf2098a185e825820f9e62ab2e5f37d94340a85dbd7436bc3`.

## Upload from Arduino IDE

Set the IDE sketchbook location to this repository's `arduino/` directory.
Build the [host UART loader](../docs/uart.md) and load the FPGA image from
[board bring-up](../docs/board-bring-up.md). Open `Max1000Led.ino`, select
**MAX1000** and the board's serial port, then click **Upload**.

The IDE passes the generated BIN and selected port to `upload_wrapper.sh`.
The loader transfers the image at 2,000,000 baud, verifies the BRAM
readback, and releases CPU reset after a match.

On 2026-12-06, the IDE reported
`Verified 140 bytes at 0x00000000 and sent CPU reset release.`
LED1 (`D2`) and LED6 (`D7`) stayed lit. In a separate simulated test,
Arduino CLI reported a readback mismatch as an upload failure.
