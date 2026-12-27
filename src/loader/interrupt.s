	.text
	.align 3
	.set noreorder

	# Return Status.EIE as it was before entering the critical section.
	.globl disableLoaderInterrupts
	.ent disableLoaderInterrupts
disableLoaderInterrupts:
	mfc0 $a1, $12
	lui $a0, 1
.Ldisable:
	di
	sync.p
	mfc0 $v0, $12
	srl $v1, $a1, 16
	and $v0, $v0, $a0
	bne $v0, $zero, .Ldisable
	nop
	jr $ra
	andi $v0, $v1, 1
	.end disableLoaderInterrupts
