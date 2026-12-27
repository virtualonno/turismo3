/* strcpy for the R5900: copies a quadword or doubleword at a time until one holds the terminating zero byte, then finishes bytewise. */

	.text
	.align	2
	.globl	strcpy
	.ent	strcpy
strcpy:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	daddu	$7,$4,$0
	or	$8,$5,$7
	andi	$2,$8,0x7
	bne	$2,$0,$L58
	daddu	$3,$7,$0
	andi	$2,$8,0xf
	lui	$9,0x101
	ori	$9,$9,0x101
	dsll	$9,$9,16
	ori	$9,$9,0x101
	dsll	$9,$9,16
	ori	$9,$9,0x101
	lui	$4,0x8080
	ori	$4,$4,0x8080
	dsll	$4,$4,16
	ori	$4,$4,0x8080
	dsll	$4,$4,16
	ori	$4,$4,0x8080
	bnel	$2,$0,$L55
	ld	$10,0($5)
	pcpyld	$10,$9,$9
	lq	$9,0($5)
	pcpyld	$8,$4,$4
	psubb	$2,$9,$10
	pnor	$3,$0,$9
	pand	$2,$2,$3
	pand	$2,$2,$8
	pcpyud	$4,$2,$9
	or	$3,$2,$4
	bne	$3,$0,$L57
	daddu	$6,$7,$0

$L53:
	sq	$9,0($6)
	addiu	$5,$5,16
	lq	$9,0($5)
	psubb	$2,$9,$10
	pnor	$3,$0,$9
	pand	$2,$2,$3
	pand	$2,$2,$8
	pcpyud	$4,$2,$9
	or	$3,$2,$4
	beq	$3,$0,$L53
	addiu	$6,$6,16
	b	$L58
	daddu	$3,$6,$0

$L55:
	dsubu	$2,$10,$9
	nor	$3,$0,$10
	and	$2,$2,$3
	and	$2,$2,$4
	bne	$2,$0,$L57
	daddu	$6,$7,$0

$L56:
	sd	$10,0($6)
	addiu	$5,$5,8
	ld	$10,0($5)
	nor	$2,$0,$10
	dsubu	$3,$10,$9
	and	$3,$3,$2
	and	$3,$3,$4
	beq	$3,$0,$L56
	addiu	$6,$6,8

$L57:
	daddu	$3,$6,$0
$L58:
	lbu	$2,0($5)
	addiu	$5,$5,1
	sb	$2,0($3)
	sll	$2,$2,24
	bne	$2,$0,$L58
	addiu	$3,$3,1
	jr	$31
	daddu	$2,$7,$0

	.set	reorder
	.end	strcpy
