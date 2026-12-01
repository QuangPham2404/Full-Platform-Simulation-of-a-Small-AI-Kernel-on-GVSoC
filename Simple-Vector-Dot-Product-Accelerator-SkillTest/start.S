.section .text.start
.global _start
_start:
    la sp, __stack_top
    la t0, trap
    csrw mtvec, t0
    call main
    beqz a0, success
trap:
    li a1, 0x20023
    j finish
success:
    li a1, 0x20026
finish:
    li a0, 0x18
    .option push
    .option norvc
    .balign 16
    slli zero, zero, 0x1f
    ebreak
    srai zero, zero, 7
    .option pop
1:  j 1b

// The first MAC consumes its own old destination as both rd and rs1.
// The second MAC consumes the first result via implicit old rd.
// The final ADDI is an immediate explicit reader of the second result.
.global mac_probe
mac_probe:
    li t0, 0x100000000
    li t1, 3
    .global probe_first, probe_second, probe_consumer, probe_finished
probe_first:
    .insn r 0x0b, 0, 0x2a, t0, t0, t1
probe_second:
    .insn r 0x0b, 0, 0x2a, t0, t1, t1
probe_consumer:
    addi a0, t0, 1
probe_finished:
    .insn r 0x0b, 0, 0x2a, zero, t0, t1
    add a0, a0, zero
    ret
