	.text
	.set noreorder

	.globl _set_syscall
	.ent _set_syscall
_set_syscall:
	addiu $3, $0, 116
	syscall
	jr $31
	nop
	.end _set_syscall
