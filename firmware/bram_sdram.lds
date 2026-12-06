ENTRY(_start)

STACK_SIZE = 0x800;

MEMORY
{
    bram  (rwx) : ORIGIN = 0x00000000, LENGTH = 0x3000
    sdram (rw)  : ORIGIN = 0x00400000, LENGTH = 0x100000
}

__stack_top = ORIGIN(sdram) + LENGTH(sdram);
__stack_bottom = __stack_top - STACK_SIZE;

SECTIONS
{
    .text ORIGIN(bram) :
    {
        KEEP(*(.init))
        *(.text .text.*)
        *(.rodata .rodata.*)
    } > bram

    .data :
    {
        *(.data .data.* .sdata .sdata.*)
    } > bram

    .bss (NOLOAD) :
    {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        __bss_end = .;
    } > sdram

    .stack __stack_bottom (NOLOAD) :
    {
        . += STACK_SIZE;
    } > sdram
}
