	.text
	.set noreorder
	.set noat

	# The loader entry is two instructions past the start of .text.
	nop
	nop

	# EE startup runs without a stack until SetupThread returns.
	.globl _start
	.ent _start
_start:
	lui $2, %hi(_fbss)
	lui $3, %hi(_end)
	addiu $2, $2, %lo(_fbss)
	addiu $3, $3, %lo(_end)
.Lclear:
	nop
	nop
	nop
	sq $0, 0($2)
	sltu $1, $2, $3
	bne $1, $0, .Lclear
	addiu $2, $2, 16

	lui $4, %hi(_gp)
	lui $5, %hi(_stack)
	lui $6, %hi(_stack_size)
	lui $7, %hi(loaderArgs)
	lui $8, %hi(loaderThreadExit)
	addiu $4, $4, %lo(_gp)
	addiu $5, $5, %lo(_stack)
	addiu $6, $6, %lo(_stack_size)
	addiu $7, $7, %lo(loaderArgs)
	addiu $8, $8, %lo(loaderThreadExit)
	daddu $28, $4, $0
	addiu $3, $0, 60
	syscall
	daddu $29, $2, $0

	# SetupHeap
	lui $4, %hi(_end)
	lui $5, %hi(_heap_size)
	addiu $4, $4, %lo(_end)
	addiu $5, $5, %lo(_heap_size)
	addiu $3, $0, 61
	syscall
	jal _InitSys
	nop
	jal FlushCache
	daddu $4, $0, $0
	ei
	lui $2, %hi(loaderArgs)
	addiu $2, $2, %lo(loaderArgs)
	lw $4, 0($2)
	jal main
	addiu $5, $2, 4
	j _Exit
	daddu $4, $2, $0
	.end _start

	# SetupThread returns argc, argv[16] and the argument strings here.
	.bss
	.align 3
	.globl loaderArgs
	.type loaderArgs, @object
loaderArgs:
	.space 4 + 16 * 4 + 256
	.size loaderArgs, .-loaderArgs
