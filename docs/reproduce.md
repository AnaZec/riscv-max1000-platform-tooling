# Reproduce the MAX1000 LED demo

Build the FPGA image and install the Arduino platform from a clean checkout. Then check UART access to BRAM, compile the bundled sketch, and upload it from Arduino IDE. The hardware result is a steady pattern on LED1 (`D2`) and LED6 (`D7`).

The [2026-12-07 test record](evidence/clean-checkout-2026-12-07.txt) captures the clean checkout, FPGA compilation, UART readbacks, and observed LEDs.

## Prerequisites

- A MAX1000 connected over USB with a data cable. Prepare Quartus and the Arrow USB Programmer driver using the [board bring-up guide](board-bring-up.md).
- The Quartus project `picorv32__uart_bridge__sdram` from the thesis hardware sources. Obtain the project directory containing the `.qpf`, `.qsf`, RTL, and IP files before starting. The FPGA source directory is an external input to this checkout. See the [platform and memory map](platform.md) for the exact design and device.
- Linux x86-64, Python 3, Git, and a host `g++` with C++20 support. The generated package includes a native Linux x86-64 UART loader.
- The [RISC-V cross-toolchain](toolchain.md) at `/opt/riscv32`. The Arduino recipes use the `riscv32-unknown-elf-` prefix and pass `-march=rv32i_zmmul -mabi=ilp32` explicitly.
- Arduino CLI and Arduino IDE 2. See the test record for the exact versions.

## 1. Create a clean worktree and build the FPGA image

Run this from the repository root. Set `fpga_src`, `quartus`, and `cli` for your installation. `fpga_src` should point to the directory containing the `.qpf` file. Use a new worktree path for each fresh run.

```bash
run="$PWD/../riscv-max1000-reproduction"
revision=picorv32__uart_bridge__sdram
fpga_src="/path/to/FPGA/$revision"
quartus="$HOME/intelFPGA_lite/20.1/quartus/bin"
cli=arduino-cli
cross=/opt/riscv32/bin/riscv32-unknown-elf-

test -f "$fpga_src/$revision.qpf" &&
  git worktree add --detach "$run" 2f102c1d9fca8861b5b02ec965eb54da9a774637 &&
  cd "$run"
```

From the new worktree, run the build and capture the environment and image checksum.

```bash
(
  set -e -o pipefail
  logs=build/reproduction
  mkdir -p "$logs" build/fpga

  {
    date -Is
    git rev-parse HEAD
    git status --short --branch
    grep '^PRETTY_NAME=' /etc/os-release
    uname -m
    "$cli" version
    "$quartus/quartus_sh" --version
    "${cross}gcc" --version
    "${cross}objdump" --version
  } | tee "$logs/environment.log"

  python3 tools/package_boards_manager.py --base-url http://127.0.0.1:8766
  cp -a "$fpga_src/." build/fpga/
  (cd build/fpga && "$quartus/quartus_sh" --flow compile "$revision") 2>&1 |
    tee "$logs/quartus-compile.log"
  sha256sum "build/fpga/output_files/$revision.sof" | tee "$logs/fpga-image.sha256"
)
```

The clean run produced `build/fpga/output_files/picorv32__uart_bridge__sdram.sof` with zero errors and 105 warnings. The warnings include the PLL input-frequency range and a power review notice. The test covers the LED workflow. SDRAM functionality and production timing or power margins require their own verification.

## 2. Program the FPGA and verify UART

Connect the MAX1000, then check the JTAG chain and USB serial device.

```bash
"$quartus/jtagconfig" | tee build/reproduction/jtag.log
ls -l /dev/serial/by-id/
```

For an Arrow USB-Blaster listed as cable `1` with one `10M16S(A|C)` device in position `1`, run the command below. Use the cable and device positions from your own scan. Keep the USB cable connected after programming to retain the volatile `.sof` configuration.

```bash
(
  set -o pipefail
  sof="$PWD/build/fpga/output_files/$revision.sof"
  "$quartus/quartus_pgm" -c 1 -m JTAG -o "p;${sof}@1" 2>&1 |
    tee build/reproduction/quartus-program.log
)
```

Build the [host UART tool](uart.md). Set `device` to the board's serial node, for example `/dev/ttyUSB0` or its stable `/dev/serial/by-id/` symlink. Close any serial monitor before using the loader.

```bash
g++ -std=c++20 -O2 -Wall -Wextra \
  tools/uart/max1000_riscv_loader.cpp tools/uart/UART.cpp \
  -o build/max1000_riscv_loader

device=/dev/ttyUSB0
loader=./build/max1000_riscv_loader
baud=2000000

(
  set -o pipefail
  {
    "$loader" "$device" "$baud" write 0x11000000 1 &&
    "$loader" "$device" "$baud" write 0x00003000 0x12345678 &&
    "$loader" "$device" "$baud" read  0x00003000 &&
    "$loader" "$device" "$baud" write 0x00003000 0xa5c35a7e &&
    "$loader" "$device" "$baud" read  0x00003000
  } 2>&1 | tee build/reproduction/uart-bram.log
)
```

The first command holds PicoRV32 in reset. The two reads should return `0x12345678` and `0xa5c35a7e` from `0x00003000`. This checks the host serial connection, bridge, and BRAM independently of the firmware. The firmware drives LEDs through CPU MMIO at `0x10000000`.

## 3. Install and build the Arduino package

Open a second terminal in the same worktree, start the server, and leave that terminal running.

```bash
python3 -m http.server 8766 --bind 127.0.0.1 --directory build/boards-manager
```

In the first terminal, install `max1000:riscv@0.2.0` from the generated index with fresh data, downloads, and sketchbook directories. This uses the example bundled with the installed package. See [Boards Manager installation](boards-manager.md) for more on the archive and index.

```bash
profile=$(mktemp -d "$PWD/build/arduino-clean.XXXXXX")
index=http://127.0.0.1:8766/package_max1000_index.json
platform="$profile/data/packages/max1000/hardware/riscv/0.2.0"

(
  set -e -o pipefail
  mkdir -p "$profile"/{data,downloads,sketchbook}
  export ARDUINO_DIRECTORIES_DATA="$profile/data"
  export ARDUINO_DIRECTORIES_DOWNLOADS="$profile/downloads"
  export ARDUINO_DIRECTORIES_USER="$profile/sketchbook"

  "$cli" core update-index --additional-urls "$index"
  "$cli" core install --additional-urls "$index" max1000:riscv@0.2.0
  "$cli" core list | tee build/reproduction/arduino-core.log
  "$cli" compile --fqbn max1000:riscv:max1000_riscv --verbose \
    --build-path "$profile/led-build" "$platform/examples/Max1000Led" 2>&1 |
    tee build/reproduction/arduino-compile.log

  bin="$profile/led-build/Max1000Led.ino.bin"
  wc -c "$bin"
  sha256sum "$bin" | tee build/reproduction/arduino-bin.sha256
)
```

Inspect the ELF to check the entry point and the ISA. Expect the raw BIN to be 140 bytes with the tested compiler. Its first byte belongs at BRAM address `0x00000000`. The ELF stack region in SDRAM has zero file bytes.

```bash
elf="$profile/led-build/Max1000Led.ino.elf"
"${cross}readelf" -h -A -l "$elf"
"${cross}objdump" -d "$elf"
```

## 4. Upload from Arduino IDE

On Linux, quit Arduino IDE with **File → Quit**. In the first terminal, back up the IDE's CLI settings and point it to the profile from step 3. The backup path is printed so you can restore it afterward. [Arduino IDE configuration](https://forum.arduino.cc/t/problem-installing-arduino-ide-v2-3-2/1302501/8)

```bash
(
  set -e
  config="$HOME/.arduinoIDE/arduino-cli.yaml"
  sketch="$platform/examples/Max1000Led/Max1000Led.ino"
  test -f "$sketch"
  backup=$(mktemp "$config.before-reproduction.XXXXXX")
  cp -p -- "$config" "$backup"
  printf '%s\n' "$backup" > build/reproduction/ide-config-backup.path

  cat > "$config" <<EOF
board_manager:
  additional_urls:
    - "$index"
directories:
  data: "$profile/data"
  downloads: "$profile/downloads"
  user: "$profile/sketchbook"
EOF

  printf 'Sketch: %s\nBackup: %s\n' "$sketch" "$backup"
)
```

1. Open Arduino IDE and use **File → Open** to open the printed sketch path.
2. Select **MAX1000** and the serial port identified in step 2. Enable verbose compilation and upload in **File → Preferences**.
3. Click **Upload**. Check that `Using board` points to the installed `data/packages/max1000/hardware/riscv/0.2.0` directory. The upload recipe runs the bundled wrapper and loader at 2,000,000 baud. Expect `Verified 140 bytes at 0x00000000 and sent CPU reset release.`
4. Check the board. LED1 (`D2`) and LED6 (`D7`) should stay lit. The sketch writes `0x21` to the LED register. The two LEDs lit in the clean-checkout run.

After collecting evidence, quit the IDE and restore the saved configuration from the test worktree. Stop the local package server with **Ctrl+C** in its terminal.

```bash
backup=$(cat build/reproduction/ide-config-backup.path) &&
  test -f "$backup" &&
  cp -p -- "$backup" "$HOME/.arduinoIDE/arduino-cli.yaml"
```

## Troubleshooting

| Where it stops | What to check |
| --- | --- |
| USB or JTAG detection | `lsusb -d 0403:6010` should show the FTDI device. If USB is visible and `jtagconfig` is empty, check the Arrow Quartus driver and permissions on the USB device. Reconnect after updating the udev rule and restart your `jtagd` per the [bring-up guide](board-bring-up.md). If the FPGA disappears after unplugging, program the `.sof` again. |
| UART register access | Confirm that the serial path resolves and is accessible to your user, typically through `dialout`. Close serial monitors. Verify 2,000,000 baud and begin with the aligned BRAM scratch address `0x00003000`. |
| Package install or sketch build | Verify that the index URL is reachable and that the package URL uses the same port as the server. Check for the selected core under the clean profile's `data/packages/` directory. Check `/opt/riscv32/bin/riscv32-unknown-elf-g++` and the verbose compile flags. |
| Firmware transfer | Check the IDE's selected port and whether the FPGA is still programmed. Inspect the exact uploader error. On readback mismatch, the loader exits with a failure and leaves the CPU held in reset. |
| Execution after transfer | Compare ELF entry and BIN load address with `0x00000000`. Check `readelf -h -A` and the disassembly for compressed instructions, which this PicoRV32 configuration cannot execute. Check the final MMIO store to `0x10000000` and the LED labels on the board. |
