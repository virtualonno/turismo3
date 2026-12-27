/* EE entry: no stack or GP until SetupThread has returned. */
	.text
	.set noreorder
	.set noat
	.equ STACK_TOP, 0x01f00000
	.equ STACK_SIZE, 0x100000
	.equ HEAP_SIZE, -1
	.equ SETUP_THREAD, 60
	.equ SETUP_HEAP, 61

	/* The entry point is two instructions past the start of .text. */
	nop
	nop

	.globl _start
	.ent _start
_start:
	lui	$2, %hi(_fbss)
	lui	$3, %hi(_end)
	addiu	$2, $2, %lo(_fbss)
	addiu	$3, $3, %lo(_end)
.Lclear:
	nop
	nop
	nop
	sq	$0, 0($2)
	sltu	$1, $2, $3
	bne	$1, $0, .Lclear
	addiu	$2, $2, 16

	lui	$4, %hi(_gp)
	lui	$5, %hi(STACK_TOP)
	lui	$6, %hi(STACK_SIZE)
	lui	$7, %hi(_args)
	lui	$8, %hi(exitMainThread)
	addiu	$4, $4, %lo(_gp)
	addiu	$5, $5, %lo(STACK_TOP)
	addiu	$6, $6, %lo(STACK_SIZE)
	addiu	$7, $7, %lo(_args)
	addiu	$8, $8, %lo(exitMainThread)
	move	$gp, $4
	li	$3, SETUP_THREAD
	syscall
	move	$sp, $2

	lui	$4, %hi(_end)
	lui	$5, %hi(HEAP_SIZE + 0x8000)
	addiu	$4, $4, %lo(_end)
	addiu	$5, $5, %lo(HEAP_SIZE)
	li	$3, SETUP_HEAP
	syscall
	jal	_InitSys
	nop
	jal	FlushCache
	move	$4, $0
	ei

	/* The kernel places argc immediately before the argv vector. */
	lui	$2, %hi(_args)
	addiu	$2, $2, %lo(_args)
	lw	$4, 0($2)
	jal	main
	addiu	$5, $2, 4
	j	_Exit
	move	$4, $2
	.end _start

	/* argc, sixteen argv pointers and the argument text, filled in by SetupThread. */
	.bss
	.align	6
	.globl _args
	.type _args, @object
_args:
	.space	4 + 16 * 4 + 256
	.size _args, .-_args
