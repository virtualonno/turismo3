	.text
	.align 3
	.set noreorder
	.set noat

	# Busy-wait delay loop using $at (~75 loop iterations per unit).
	.globl spinDelay
	.ent spinDelay
spinDelay:
	dsll $v1, $a0, 2
	daddu $v1, $v1, $a0
	dsll $v0, $v1, 4
	dsubu $v0, $v0, $v1
	daddu $at, $v0, $zero
.Lspin:
	nop
	nop
	nop
	nop
	nop
	nop
	bgez $at, .Lspin
	daddiu $at, $at, -1
	jr $ra
	nop
	.end spinDelay
