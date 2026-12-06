# MAX1000 RISC-V Platform Tooling

This repository revisits my 2025 BSc thesis, *Software tools for a RISC-V based platform*, at the University of Novi Sad. I added Arduino IDE support for the RISC-V soft core on the MAX1000 FPGA board so a developer could write an Arduino sketch, click **Upload**, and run it on the board.

## Firmware workflow

The Arduino board package uses the GNU RISC-V toolchain to compile and link a sketch into an ELF executable. `objcopy` produces a raw binary, which the IDE passes through `upload_wrapper.sh` to a UART loader. The loader transfers the binary to the board and starts the program. I verified execution on hardware with a test program that wrote known patterns to the board’s memory-mapped LED register.

## Project status

This repository is rebuilding the thesis demonstration in stages. The [source inventory](docs/source-inventory.md) records the original FPGA design files, firmware examples, Arduino package, and thesis evidence.

## Build the LED firmware

Set up the [RISC-V toolchain](docs/toolchain.md), then run this
from the repository root:

```bash
make CROSS_COMPILE=/opt/riscv32/bin/riscv32-unknown-elf-
```

The build produces `build/test_leds.elf`, `build/test_leds.bin`, and
`build/test_leds.map`. Run `make clean` to remove the generated files.

The verified BIN is 72 bytes. Its first byte loads into BRAM at
`0x00000000`, which is also the ELF entry point.