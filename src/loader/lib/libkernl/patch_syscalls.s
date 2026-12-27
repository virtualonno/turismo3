	.text
	.set noreorder

	.globl _kSetSyscall
	.ent _kSetSyscall
_kSetSyscall:
	addiu $3, $0, 116
	syscall
	jr $31
	nop
	.end _kSetSyscall

	.globl _kCopy
	.ent _kCopy
_kCopy:
	addiu $3, $0, 90
	syscall
	jr $31
	nop
	.end _kCopy
