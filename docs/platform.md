# MAX1000 FPGA platform

The rebuild targets the `picorv32__uart_bridge__sdram` design for the MAX1000 board. The design combines a PicoRV32 soft core, block RAM, an SDRAM controller, a UART bridge, and a memory-mapped LED register.

## Quartus project

| Setting | Value |
| --- | --- |
| Project revision | `picorv32__uart_bridge__sdram` |
| FPGA family | MAX 10 |
| Device | `10M16SAU169C8G` |
| Top-level module | `system` in `system.v` |

The project's `.qpf` records the revision and lists Quartus 18.0. The `.qsf` defines the target, source files, and board pin assignments. Its `LAST_QUARTUS_VERSION` is 19.1.0 Lite Edition.

## CPU configuration

`system.v` instantiates `picorv32_wb` with multiplication and the coprocessor interface enabled. The instance uses the defaults in `picorv32.v` for its reset address (`0x00000000`), compressed instructions (disabled), and hardware division (disabled).

```mermaid
flowchart LR
    CPU["PicoRV32"] --> WB["Wishbone decoder"]
    WB --> BRAM["Block RAM"]
    WB --> SDRAM["SDRAM controller"]
    WB --> LED["LED register"]
    UART["UART bridge"] --> DMA["DMA controller"]
    DMA --> BRAM
    DMA --> RESET["CPU reset register"]
```

## CPU memory map

| Region | Address range | RTL evidence |
| --- | --- | --- |
| BRAM | `0x00000000`–`0x00007FFF` | `WB_slave_arbiter.vhd` decodes a 32 KiB window. `memory.v` implements 4,096 32-bit words, or 16 KiB. The upper 16 KiB of the CPU window mirrors the lower 16 KiB. |
| SDRAM | `0x00400000`–`0x007FFFFF` | `WB_slave_arbiter.vhd` routes this window to the SDRAM controller in `wbsdram.v` and forwards address bits `[20:0]`. The range describes the decoder window. |
| LED register | `0x10000000` | `WB_slave_arbiter.vhd` selects `MM_Reg.vhd` at this address. The register stores a 32-bit value. `system.v` drives the eight LED outputs from bits `[7:0]`. |

The LED example issues a byte store at `0x10000000`. On a rising clock edge, `MM_Reg.vhd` latches the full 32-bit bus value when the address matches, write enable is high, and at least one byte lane is selected.

## UART upload path

In `system.v`, `uart_bridge.vhd` delivers received bytes to `DMA_FSM.vhd`. The DMA controller sends address, data, and write-enable signals to the second BRAM port. `memory.v` accepts writes on that port within the first 16 KiB.

`RST_Reg.vhd` also observes the DMA writes. A write to `0x11000000` updates the CPU reset signal from bit 0 of the write value. The uploaded firmware starts at the reset address when the CPU is released and uses its Wishbone interface to access the LED register.

## Firmware linker layout

The matching LED firmware's `bram_sdram.lds` defines these regions.

| Region | Range available to the linker | Size |
| --- | --- | --- |
| BRAM | `0x00000000`–`0x00002FFF` | 12 KiB |
| SDRAM | `0x00400000`–`0x004FFFFF` | 1 MiB |

## Rebuild scope

The selected Wishbone design and its LED firmware agree on `0x10000000`. The thesis reports `0x40000100` for its LED test. The exact bitstream used in that test remains unidentified. This page describes the selected RTL and firmware layout. Hardware validation of the rebuild is pending.
