/* memmove for the R5900: copies backwards when the regions overlap upwards, otherwise forwards by quadwords, doublewords, then bytes. */

	.text
	.align	2
	.globl	memmove
	.ent	memmove
memmove:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	daddu	$8,$4,$0
	sltu	$2,$5,$8
	beq	$2,$0,$L20
	daddu	$3,$8,$0
	addu	$7,$5,$6
	sltu	$2,$8,$7
	beq	$2,$0,$L20
	addiu	$2,$0,-1
	addu	$3,$8,$6
	addiu	$6,$6,-1
	beq	$6,$2,$L29
	daddu	$5,$7,$0
	daddu	$4,$2,$0

$L11:
	addiu	$5,$5,-1
	addiu	$3,$3,-1
	lbu	$2,0($5)
	addiu	$6,$6,-1
	bne	$6,$4,$L11
	sb	$2,0($3)
	jr	$31
	daddu	$2,$8,$0

$L20:
	sltiu	$2,$6,32
	bnel	$2,$0,$L25
	addiu	$6,$6,-1
	or	$2,$5,$3
	andi	$2,$2,0xf
	bnel	$2,$0,$L25
	addiu	$6,$6,-1
	daddu	$7,$3,$0

$L21:
	lq	$3,0($5)
	addiu	$6,$6,-32
	addiu	$5,$5,16
	sltiu	$4,$6,32
	sq	$3,0($7)
	addiu	$7,$7,16
	lq	$2,0($5)
	addiu	$5,$5,16
	sq	$2,0($7)
	beq	$4,$0,$L21
	addiu	$7,$7,16
	sltiu	$2,$6,8
	bne	$2,$0,$L24
	daddu	$3,$7,$0

$L22:
	ld	$3,0($5)
	addiu	$6,$6,-8
	addiu	$5,$5,8
	sltiu	$2,$6,8
	sd	$3,0($7)
	beq	$2,$0,$L22
	addiu	$7,$7,8
	daddu	$3,$7,$0

$L24:
	addiu	$6,$6,-1
$L25:
	addiu	$2,$0,-1
	beq	$6,$2,$L29
	daddu	$4,$2,$0

$L26:
	lbu	$2,0($5)
	addiu	$6,$6,-1
	addiu	$5,$5,1
	sb	$2,0($3)
	bne	$6,$4,$L26
	addiu	$3,$3,1

$L29:
	jr	$31
	daddu	$2,$8,$0

	.set	nomacro
	.set	reorder
	.end	memmove
