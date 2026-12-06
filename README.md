# Arduino Tooling for RISC-V on MAX1000

**Compile an Arduino sketch for a RISC-V soft core and run it on an FPGA with one Upload action.** This project connects Arduino IDE to the PicoRV32 processor on a MAX1000 board. It builds a bare-metal image, loads it into FPGA block RAM over UART, verifies the bytes by reading them back, and releases CPU reset to start the program.

I developed the Arduino and UART integration for my 2025 BSc thesis, *Software tools for a RISC-V based platform*, at the University of Novi Sad. The work solves the gap between writing a sketch and getting compatible machine code to run on a custom FPGA system. This repository rebuilds that workflow against a specific Quartus project and records the checks that distinguish a successful transfer from successful execution.

## What I built

- **Arduino board support.** A MAX1000 board definition and build recipes that select a 32-bit bare-metal RISC-V compiler, link the sketch with the board's startup code and memory layout, and export the raw binary.
- **UART deployment.** An upload wrapper and an adapted host loader that take the IDE's selected serial port and BIN, write the image into BRAM, compare the readback, and release the CPU only after verification.
- **A repeatable hardware test.** Both a bare-metal C++ program and an Arduino sketch write `0x21` to the memory-mapped LED register. The test uses BRAM readback to verify the transport and the physical LEDs to verify execution.

## Install and run the demo

1. Prepare the MAX1000, load the matching Quartus image, and install the [RISC-V cross-toolchain](docs/toolchain.md). The [reproduction guide](docs/reproduce.md) walks through the FPGA source prerequisite and the UART check.
2. Install **MAX1000 RISC-V Boards by AnaZec** version **0.2.0**. Follow the [Boards Manager guide](docs/boards-manager-public.md) for the package URL and the [local build guide](docs/boards-manager.md) to build and serve the archive yourself. The bundled uploader targets Linux x86-64.
3. Open [Max1000Led.ino](arduino/examples/Max1000Led/Max1000Led.ino). Select **MAX1000** (`max1000:riscv:max1000_riscv`), select the board's serial port, and click **Upload**. LED1 (`D2`) and LED6 (`D7`) should stay lit.

## From sketch to execution

```mermaid
flowchart TB
    subgraph Host[Linux host]
        IDE["Arduino IDE"] --> Build["RISC-V GCC and objcopy"]
        Build -->|Raw BIN| Loader["UART uploader"]
    end
    subgraph Board[MAX1000 FPGA]
        Bridge["UART bridge and DMA"] -->|Write and read back| BRAM["Block RAM"]
        BRAM -->|Instruction fetch| CPU["PicoRV32"]
        CPU -->|MMIO write| LED["Board LEDs"]
    end
    Loader -->|2 Mbaud UART| Bridge
    Bridge -.->|CPU reset control| CPU
```

The build uses `-march=rv32i_zmmul -mabi=ilp32` to match the selected core's instruction support. The linker puts `_start` at `0x00000000`. After readback verification, the loader releases reset so the CPU starts there, initializes its stack pointer, and calls the Arduino core's `main()`. The core calls `setup()` once and then calls `loop()` repeatedly. The [platform notes](docs/platform.md) describe the hardware boundary, and the [UART notes](docs/uart.md) describe the message format and loader.

## Hardware results

| Check | Result |
| --- | --- |
| Clean FPGA build | `picorv32__uart_bridge__sdram` for Intel MAX 10 `10M16SAU169C8G`, built with Quartus Prime Lite 20.1.0 |
| UART register access | `0x12345678` and `0xa5c35a7e` written and read back at BRAM address `0x00003000` |
| Arduino firmware | A 140-byte BIN in the verified build, loaded at `0x00000000` |
| Physical execution | LED1 and LED6 lit after Upload from Arduino IDE 2.3.6 |

See the [clean-checkout evidence](docs/evidence/clean-checkout-2026-12-07.txt) for the tested source commit, FPGA image checksum, and exact tool versions. The rebuild requires the matching external Quartus source project. The hardware test covers UART access, firmware load, and LED execution on this design.

## Source credits

The hardware target is the archived MAX1000 Wishbone design, which uses [Clifford Wolf's PicoRV32 core](https://github.com/YosysHQ/picorv32). The UART loader adapts the archived loader project whose Waf recipe credits Miloš Subotić and lists the MIT license. The reused Arduino core and variant sources retain their copyright and LGPL notices. [Arduino license text](arduino/hardware/max1000/riscv/COPYING.LESSER)
