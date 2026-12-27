	.text
	.set noreorder

	.globl _kGetSyscall
	.ent _kGetSyscall
_kGetSyscall:
	addiu $3, $0, 91
	syscall
	jr $31
	nop
	.end _kGetSyscall
