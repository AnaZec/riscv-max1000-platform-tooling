.section .init, "ax", @progbits
.global _start
.type _start, @function

_start:
    .option push
    .option norelax
    lui sp, %hi(__stack_top)
    addi sp, sp, %lo(__stack_top)
    .option pop

    jal ra, main
    ebreak

.size _start, . - _start
