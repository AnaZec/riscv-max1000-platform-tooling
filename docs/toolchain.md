# RISC-V cross-toolchain

## Verified toolchain

The MAX1000 firmware uses the GNU bare-metal toolchain for `riscv32-unknown-elf`. The compiler verified for this rebuild is GCC 15.1.0 (`g1b306039a`) with GNU Binutils 2.45. The installation used for verification was under `/opt/riscv32`.

| Source component | Revision |
| --- | --- |
| `riscv-gnu-toolchain` | `4e7952b5f6c106c01b2e1c056476687e1390105d` |
| GCC | `1b306039ac49f8ad91ca71d3de3150a3c9fa792a` |
| Binutils | `2bc7af1ff7732451b6a7b09462a815c3284f9613` |
| Newlib | `26f7004bf73c421c3fd5e5a6ccf470d05337b435` |
| GDB | `800169229d1c69a6d9ad4a6f7b7481aca75eeefb` |

## Build from source

Install the prerequisites for your host from the pinned upstream README. Run these commands in a working directory outside the firmware repository. Choose a fresh, writable installation prefix. The example uses `$HOME/.local/riscv32-4e7952b`. [Upstream build instructions](https://github.com/riscv-collab/riscv-gnu-toolchain/blob/4e7952b5f6c106c01b2e1c056476687e1390105d/README.md)

```bash
git clone https://github.com/riscv-collab/riscv-gnu-toolchain.git
cd riscv-gnu-toolchain
git checkout --detach 4e7952b5f6c106c01b2e1c056476687e1390105d

./configure --prefix="$HOME/.local/riscv32-4e7952b" \
  --with-arch=rv32imac --with-abi=ilp32 --with-isa-spec=20191213 \
  --with-languages=c,c++ --disable-multilib

make -j"$(nproc)"
git submodule status binutils gcc gdb newlib
```

The default `make` target builds the Newlib bare-metal toolchain and checks out the needed submodules at the pinned revisions. The commands mirror the architecture, ABI, and single-library configuration reported by the verified compiler. Verification below was performed using the existing installation.

## Select and verify the compiler

Set `CROSS_COMPILE` to the full tool prefix, including the trailing hyphen. For the verified installation, use:

```bash
export CROSS_COMPILE=/opt/riscv32/bin/riscv32-unknown-elf-
```

For the source installation above, use:

```bash
export CROSS_COMPILE="$HOME/.local/riscv32-4e7952b/bin/riscv32-unknown-elf-"
```

The prefix lets each command select the compiler and companion tools from the same installation.

```bash
for tool in gcc objcopy readelf objdump; do
  "${CROSS_COMPILE}${tool}" --version | head -n 1
done
"${CROSS_COMPILE}gcc" -dumpmachine
```

## Compile and inspect a probe

Compile firmware sources with `-march=rv32i_zmmul -mabi=ilp32` for the selected PicoRV32 configuration. This keeps hardware multiplication available. The core has compressed instructions and hardware division disabled. [FPGA platform](platform.md)

```bash
probe_dir=$(mktemp -d)
cat > "$probe_dir/probe.c" <<'EOF'
unsigned int probe_mul(unsigned int a, unsigned int b)
{
    return a * b;
}

unsigned int probe_div(unsigned int a, unsigned int b)
{
    return a / b;
}
EOF

"${CROSS_COMPILE}gcc" -march=rv32i_zmmul -mabi=ilp32 -ffreestanding -O2 \
  -c "$probe_dir/probe.c" -o "$probe_dir/probe.o" &&
"${CROSS_COMPILE}readelf" -h -A "$probe_dir/probe.o" &&
"${CROSS_COMPILE}objdump" -dr "$probe_dir/probe.o"
```

The tested compiler produced an ELF32 little-endian RISC-V relocatable object with `Tag_RISCV_arch: "rv32i2p1_zmmul1p0"`. The multiply function used `mul`. The division function referenced the software helper `__udivsi3`. With the historical `rv32im` flags, the same division function emitted `divu`.

The verified installation defaults to `rv32imac` and has multilib disabled. An explicit `-march` changes the instructions the compiler can emit for the source being compiled. It leaves the prebuilt runtime libraries as installed. Use a compatible implementation for any runtime helpers you link, and inspect the final firmware ELF before running it on the FPGA.
