# Bare-metal LED demo

**Result:** Passed on the MAX1000 on 2026-12-06. After loading the FPGA
image, all eight user LEDs were off. After firmware upload and CPU reset
release, LED1 (`D2`) and LED6 (`D7`) lit and stayed on. This matches `0x21`,
which sets bits 0 and 5 of the LED register at `0x10000000`.

## Tested revisions

| Component | Revision or artifact |
|---|---|
| Firmware source | Git commit `f7c28f7` |
| Host UART loader | Git commit `6e9323ff6c589295e64331fe7a7a6b4bd5efbd96` |
| FPGA project | `picorv32__uart_bridge__sdram`, built with Quartus Lite 20.1.0 Build 711 |
| FPGA image SHA-256 | `4e57fc131a28a45797e174dffb5f0325c4b937ea944c2969f114295073d7dad0` |
| Firmware image | `build/test_leds.bin`, 72 bytes |
| Firmware BIN SHA-256 | `b516a44638cdab07a7738316ebba6886564991fe59f397210bc3dca59069f9a8` |

## Repeat the test

Load the `.sof` from [board bring-up](board-bring-up.md) to restore the
all-off LED state. Keep the board powered. Build the [host loader](uart.md)
and confirm the board's UART device. It was `/dev/ttyUSB0` on the test laptop.

```bash
export CROSS_COMPILE=/opt/riscv32/bin/riscv32-unknown-elf-

make -B CROSS_COMPILE="$CROSS_COMPILE" build/test_leds.bin
"${CROSS_COMPILE}readelf" -h -A build/test_leds.elf
"${CROSS_COMPILE}objdump" -d build/test_leds.elf
sha256sum build/test_leds.bin
./build/max1000_riscv_loader /dev/ttyUSB0 2000000 upload build/test_leds.bin
```

The loader holds PicoRV32 in reset, writes the BIN to BRAM at `0x00000000`,
and compares all 72 bytes against the readback. When they match, it
releases reset. PicoRV32 starts at `_start` at `0x00000000`, calls `main`,
and executes the byte store to the LED register.

```text
Verified 72 bytes at 0x00000000 and sent CPU reset release.
```

## Check instruction compatibility before uploading

In the thesis test, the transfer succeeded with a binary containing
compressed instructions. The configured core had `COMPRESSED_ISA=0`,
so it could not execute those instructions.

Check the linked ELF with `readelf -h -A` and confirm the encodings with
`objdump -d`. This build reports `Flags: 0x0` and
`Tag_RISCV_arch: "rv32i2p1_zmmul1p0"`. The startup and `main` disassembly
contain only 32-bit instructions, including the `sb` to `0x10000000`.
UART readback verifies byte integrity. The ELF inspection checks
whether those bytes encode instructions the core supports.
