/* memcpy for the R5900: quadword moves while both pointers are 16-byte aligned, doubleword moves for the remainder, then bytes. */

	.text
	.align	2
	.globl	memcpy
	.ent	memcpy
memcpy:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	daddu	$8,$4,$0
	sltiu	$2,$6,32
	bne	$2,$0,$L5
	daddu	$3,$8,$0
	or	$2,$5,$8
	andi	$2,$2,0xf
	bnel	$2,$0,$L6
	addiu	$6,$6,-1
	daddu	$7,$8,$0

$L2:
	lq	$3,0($5)
	addiu	$6,$6,-32
	addiu	$5,$5,16
	sltiu	$4,$6,32
	sq	$3,0($7)
	addiu	$7,$7,16
	lq	$2,0($5)
	addiu	$5,$5,16
	sq	$2,0($7)
	beq	$4,$0,$L2
	addiu	$7,$7,16
	sltiu	$2,$6,8
	bne	$2,$0,$L5
	daddu	$3,$7,$0

$L3:
	ld	$3,0($5)
	addiu	$6,$6,-8
	addiu	$5,$5,8
	sltiu	$2,$6,8
	sd	$3,0($7)
	beq	$2,$0,$L3
	addiu	$7,$7,8
	daddu	$3,$7,$0

$L5:
	addiu	$6,$6,-1
$L6:
	addiu	$2,$0,-1
	beq	$6,$2,$L8
	daddu	$4,$2,$0

$L7:
	lbu	$2,0($5)
	addiu	$6,$6,-1
	addiu	$5,$5,1
	sb	$2,0($3)
	bne	$6,$4,$L7
	addiu	$3,$3,1

$L8:
	jr	$31
	daddu	$2,$8,$0

	.set	nomacro
	.set	reorder
	.end	memcpy
