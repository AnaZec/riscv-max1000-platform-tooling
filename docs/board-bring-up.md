# MAX1000 board bring-up

The UART BRAM read/write test passed on 2026-12-06 with PicoRV32 held in reset.

## FPGA configuration

- Project and revision `picorv32__uart_bridge__sdram`, top-level entity `system`
- FPGA `10M16SAU169C8G`, JTAG ID `0x031830DD`
- Quartus Prime Lite `20.1.0 Build 711`
- Image `picorv32__uart_bridge__sdram.sof`
- Image SHA-256 `4e57fc131a28a45797e174dffb5f0325c4b937ea944c2969f114295073d7dad0`

The full compilation completed with 0 errors and 105 warnings, including a PLL
lock-range warning. Quartus Programmer configured one device with 0 errors
and 0 warnings.

## Build and load the FPGA image

From a working copy of the Quartus project, run:

```bash
quartus="$HOME/intelFPGA_lite/20.1/quartus/bin"
revision=picorv32__uart_bridge__sdram
"$quartus/quartus_sh" --flow compile "$revision"
"$quartus/jtagconfig"
"$quartus/quartus_pgm" -c 1 -m JTAG -o "p;output_files/${revision}.sof@1"
```

Cable `1` and device `@1` matched the detected Arrow USB-Blaster and MAX 10
on the test laptop. On Linux, the programmer required Arrow's
`libjtag_hw_arrow.so` plug-in in `quartus/linux64` and a udev rule granting
the `plugdev` group read/write access to the board's raw USB device.
The `.sof` is loaded into volatile configuration memory.

## UART readback

Run from the repository root with the board still powered. Confirm the UART
device with `ls -l /dev/serial/by-id/` and substitute its path below.
On the test laptop the board's `if01` link resolved to `/dev/ttyUSB0`.

```bash
loader=./build/max1000_riscv_loader
serial=/dev/ttyUSB0
baud=2000000

"$loader" "$serial" "$baud" write 0x11000000 1
"$loader" "$serial" "$baud" write 0x00003000 0x12345678
"$loader" "$serial" "$baud" read  0x00003000
"$loader" "$serial" "$baud" write 0x00003000 0xa5c35a7e
"$loader" "$serial" "$baud" read  0x00003000
```

Observed readback:

```text
BRAM[0x00003000] = 0x12345678
BRAM[0x00003000] = 0xa5c35a7e
```

The UART bridge accesses BRAM and CPU reset control directly. The LED
register is on the PicoRV32 Wishbone bus. Issue #9 verifies that path by
running the LED firmware.

Host UART loader source commit `6e9323ff6c589295e64331fe7a7a6b4bd5efbd96`.
