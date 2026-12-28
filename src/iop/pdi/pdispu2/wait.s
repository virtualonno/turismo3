	.text
	.set	noreorder
	.set	noat
	.globl	pdiSpuWaitSamples
	.ent	pdiSpuWaitSamples
pdiSpuWaitSamples:
	sll	$2, $4, 1
	addu	$2, $2, $4
	sll	$2, $2, 7
	addiu	$2, $2, -2
	addu	$1, $2, $0
.Lwait_loop:
	bgez	$1, .Lwait_loop
	addiu	$1, $1, -1
	jr	$31
	nop
	.end	pdiSpuWaitSamples
