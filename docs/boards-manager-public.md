# Install MAX1000 support from Boards Manager

**MAX1000 RISC-V Boards by AnaZec** adds the MAX1000 target, Arduino core and variant, LED example, and UART uploader. The uploader in this release targets Linux x86-64. To build sketches, first install the separate [RISC-V toolchain](toolchain.md) at `/opt/riscv32`.

## Install in Arduino IDE

1. In **File → Preferences → Additional Boards Manager URLs**, add the public index below.
2. Open **Boards Manager** and search for **MAX1000 RISC-V Boards**. Install version **0.2.0**.
3. Select **MAX1000**, whose board ID is `max1000:riscv:max1000_riscv`. Open the bundled **Max1000Led** sketch from the board examples. You can also open the [sketch from this repository](../arduino/examples/Max1000Led/Max1000Led.ino).
4. Use **Verify** for a build without hardware. To run the example, prepare the FPGA image, choose the serial port, and click **Upload**. [Hardware reproduction guide](reproduce.md)

```text
https://raw.githubusercontent.com/AnaZec/MAX1000-RISC-V-Arduino-installation/main/package_max1000_index.json
```

The same index also serves the original thesis package, version `0.1.0`. Select `0.2.0` for the rebuilt workflow described here. The `0.2.0` archive is also available from the [GitHub release](https://github.com/AnaZec/MAX1000-RISC-V-Arduino-installation/releases/tag/v0.2.0).

The public index was tested with a fresh Arduino CLI 1.6.0 profile. It installed `max1000:riscv@0.2.0` and built the bundled `Max1000Led` sketch.

## If the board is selectable but the Boards Manager entry is missing

Arduino can load the MAX1000 platform from the `hardware/` folder of a development sketchbook. Both installations use the same board ID, so seeing **MAX1000** in the toolbar only confirms that a board definition is loaded. The **by AnaZec** label in Boards Manager comes from the index's `maintainer` field. [Arduino package index specification](https://docs.arduino.cc/arduino-cli/package_index_json-specification/)

1. In **File → Preferences**, temporarily set the sketchbook location to an empty directory.
2. If you previously tested a `127.0.0.1` package URL, remove that entry from **Additional Boards Manager URLs** and keep the public index URL shown above. The test and public indexes share the same filename.
3. Restart Arduino IDE and open Boards Manager again. On compilation, the verbose `Using board` line should point to the installed `packages/max1000/hardware/riscv/0.2.0` directory.

To build the package archive from source and test it locally, follow the [local package build](boards-manager.md).
