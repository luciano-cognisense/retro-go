.arm
.section .init
.global _start
_start: b 1f
.space 0xbc,0
1: mov r0,#0x12
 msr cpsr,r0
 ldr sp,=0x03007fa0
 mov r0,#0x1f
 msr cpsr,r0
 ldr sp,=0x03007e00
 ldr r0,=__iw_l
 ldr r1,=__iw_s
 ldr r2,=__iw_e
2: cmp r1,r2
 ldrlo r3,[r0],#4
 strlo r3,[r1],#4
 blo 2b
 ldr r0,=__bss_s
 ldr r1,=__bss_e
 mov r2,#0
3: cmp r0,r1
 strlo r2,[r0],#4
 blo 3b
 ldr r0,=main
 bx r0
.pool
