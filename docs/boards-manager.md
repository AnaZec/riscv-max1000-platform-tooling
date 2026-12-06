# MAX1000 Boards Manager installation

The **MAX1000 RISC-V Boards by AnaZec** package installs as
`max1000:riscv@0.2.0`. Select **MAX1000** with the fully qualified board
name `max1000:riscv:max1000_riscv`.

## Prerequisites

- Linux x86-64 for the bundled native UART loader.
- Python 3.11 or newer and a host `g++` with C++20 support to build the archive.
- Arduino CLI 1.6.0 for the procedure below, or Arduino IDE 2 for GUI installation.
- The pinned [RISC-V toolchain](toolchain.md) installed at
  `/opt/riscv32`. The platform's `compiler.prefix` points to
  `/opt/riscv32/bin/riscv32-unknown-elf-`. For a different install path,
  pass `--build-property "compiler.prefix=/path/to/bin/riscv32-unknown-elf-"`
  when compiling with Arduino CLI.

## Build and serve the package

Run from the repository root:

```bash
python3 tools/package_boards_manager.py
```

The packager compiles the host loader and archives the Arduino core and variant,
wrapper, startup assembly, linker script, and LED sketch. It generates the
archive URL, byte count, and SHA-256 in the index from the resulting archive.
The generated files live in `build/boards-manager/`.

Serve that directory in one terminal:

```bash
python3 -m http.server 8765 --bind 127.0.0.1 --directory build/boards-manager
```

The index for this local installation is:

```text
http://127.0.0.1:8765/package_max1000_index.json
```

## Install from Arduino IDE

Add the index URL under **File → Preferences → Additional Boards Manager URLs**.
Open **Boards Manager**, search for **MAX1000 RISC-V Boards**, and install
version **0.2.0**. Use an empty sketchbook when checking the installed platform.
Open the bundled sketch under
`packages/max1000/hardware/riscv/0.2.0/examples/Max1000Led/` in the Arduino
data directory, typically `~/.arduino15` on Linux. Select **MAX1000** and click
**Verify** to compile the sketch.

## Verify in a clean CLI profile

With the local server running, open a second terminal at the repository root.
These commands use an empty sketchbook and a fresh data directory. Set `cli`
to the absolute path of the Arduino CLI executable if it is outside your PATH.

```bash
(
  set -e
  cli=arduino-cli
  profile=$(mktemp -d "$PWD/build/arduino-clean.XXXXXX")
  index=http://127.0.0.1:8765/package_max1000_index.json

  export ARDUINO_DIRECTORIES_USER="$profile/sketchbook"
  export ARDUINO_DIRECTORIES_DATA="$profile/data"
  export ARDUINO_DIRECTORIES_DOWNLOADS="$profile/downloads"
  mkdir -p "$ARDUINO_DIRECTORIES_USER"

  "$cli" core update-index --additional-urls "$index"
  "$cli" core install --additional-urls "$index" max1000:riscv@0.2.0
  "$cli" core list
  "$cli" board listall MAX1000

  installed="$ARDUINO_DIRECTORIES_DATA/packages/max1000/hardware/riscv/0.2.0"
  "$cli" compile --clean --verbose --fqbn max1000:riscv:max1000_riscv \
    --build-path "$profile/led-build" "$installed/examples/Max1000Led"

  wc -c "$profile/led-build/Max1000Led.ino.bin"
  sha256sum "$profile/led-build/Max1000Led.ino.bin"
)
```

On 2026-12-06, Arduino CLI 1.6.0 installed version 0.2.0 on Ubuntu x86-64
and detected the MAX1000. The verbose build showed that the core, startup
assembly, and linker script came from the installed package. The example
produced a 140-byte BIN with SHA-256
`a535212d1ac7887cf2098a185e825820f9e62ab2e5f37d94340a85dbd7436bc3`,
matching the Issue #11 build.
