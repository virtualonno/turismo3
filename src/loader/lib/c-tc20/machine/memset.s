/* memset for the R5900: replicates the fill byte across a quadword and stores 32 bytes per pass while the destination is 16-byte aligned. */

	.text
	.align	2
	.globl	memset
	.ent	memset
memset:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	sltiu	$2,$6,8
	bne	$2,$0,$L35
	daddu	$3,$4,$0
	andi	$2,$4,0xf
	bne	$2,$0,$L35
	daddu	$7,$4,$0
	andi	$9,$5,0xff
	sltiu	$10,$6,32
	daddu	$8,$9,$0
	dsll	$3,$8,8
	or	$8,$3,$9
	pcpyh	$3,$8
	bne	$10,$0,$L33
	sltiu	$2,$6,8
	pcpyld	$8,$3,$3

$L31:
	sq	$8,0($7)
	addiu	$6,$6,-32
	addiu	$7,$7,16
	sltiu	$2,$6,32
	sq	$8,0($7)
	beq	$2,$0,$L31
	addiu	$7,$7,16
	b	$L33
	sltiu	$2,$6,8

$L32:
	addiu	$6,$6,-8
	addiu	$7,$7,8
	sltiu	$2,$6,8
$L33:
	beql	$2,$0,$L32
	sd	$3,0($7)
	daddu	$3,$7,$0

$L35:
	lui	$2,0xffff
	addiu	$6,$6,-1
	ori	$2,$2,0xffff
	beq	$6,$2,$L37
	nop
	lui	$2,0xffff
	ori	$2,$2,0xffff

$L36:
	sb	$5,0($3)
	addiu	$6,$6,-1
	bne	$6,$2,$L36
	addiu	$3,$3,1

$L37:
	jr	$31
	daddu	$2,$4,$0

	.set	nomacro
	.set	reorder
	.end	memset
