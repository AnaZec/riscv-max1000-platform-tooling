# MAX1000 UART host tool

The loader under `tools/uart/` is adapted from the recovered `max1000_riscv_loader` Waf project. That project's build recipe credits Miloš Subotić and lists the MIT license. This tool targets the UART DMA bridge in the selected [MAX1000 FPGA design](platform.md).

## Build on the host

Run these commands from the repository root with a Linux host C++ compiler.

```bash
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra \
  tools/uart/max1000_riscv_loader.cpp tools/uart/UART.cpp \
  -o build/max1000_riscv_loader

./build/max1000_riscv_loader --help
```

## Connect to the board

Use the serial device assigned to the board and the configured baud rate of `2000000`. The examples use `/dev/ttyUSB0`. Substitute your board's device path when it differs.

### Check BRAM access

The UART bridge reads and writes 32-bit words in BRAM. The commands below hold the CPU in reset, write a test word at `0x00003000` outside the LED firmware's link region, and read it back. The expected readback is `0x12345678`.

```bash
loader=./build/max1000_riscv_loader
device=/dev/ttyUSB0
baud=2000000

"$loader" "$device" "$baud" write 0x11000000 1
"$loader" "$device" "$baud" write 0x00003000 0x12345678
"$loader" "$device" "$baud" read 0x00003000
```

Use aligned BRAM addresses from `0x00000000` through `0x00003FFC`. Address `0x11000000` is a write-only CPU reset control in this interface. Write `1` to assert reset or `0` to release it. The CPU drives the LEDs when firmware executes an MMIO store to `0x10000000`.

### Upload the LED firmware

Build `build/test_leds.bin` using the firmware build command in the [README](../README.md), then run:

```bash
./build/max1000_riscv_loader /dev/ttyUSB0 2000000 upload build/test_leds.bin
```

The loader checks that the BIN contains 1 to 12,288 bytes and pads the last word with zeros if needed. It holds the CPU in reset, writes the image at `0x00000000`, and reads back the transmitted bytes. A matching readback triggers the reset-release write. A mismatch or serial read timeout returns a nonzero status, and reset release is skipped on that path.

## UART message layout

Each request begins with an 8-byte header. `DMA_FSM.vhd` decodes the fields in this order.

| Field | Size | Encoding |
| --- | --- | --- |
| Command | 1 byte | `0x80` for write or `0x40` for read |
| Byte count | 3 bytes | Little-endian, a multiple of four |
| Start address | 4 bytes | Little-endian |

Write requests carry that many payload bytes after the header. Read requests return that many bytes from BRAM. In `system.v`, the FPGA connects the UART decoder to BRAM's second port and to `RST_Reg.vhd`. A reset write uses a four-byte payload whose low bit becomes the CPU reset signal.

For the 72-byte LED image, the loader sends `80 48 00 00 00 00 00 00` followed by the image. It then sends `40 48 00 00 00 00 00 00` and compares the 72 reply bytes. The reset-control header is `80 04 00 00 00 00 00 11`.

## Verification

The host build and message handling were checked with a Linux pseudo-terminal. Checks covered an upload of 72 bytes, padding, BRAM reads and writes, timeout handling, and a readback mismatch with no reset-release message. Board-level UART and LED validation are pending.
