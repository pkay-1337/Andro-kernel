.section .text
.global _start
fact:
	stp x29, x30, [sp, #-16]!
	mov x29, sp
	stp x19, x20, [sp, #-16]!
	cmp x0, #1
	b.le set_one
	mov x19, x0
	sub x0, x19, #1
	bl fact
	mul x0, x19, x0
	b end
	set_one:
		mov x0, #1
		b end
	end:
		ldp x19, x20, [sp], #16
		ldp x29, x30, [sp], #16
		ret
_start:
	mov x0, #6
	bl fact
	mov x8, #94
	svc #0
