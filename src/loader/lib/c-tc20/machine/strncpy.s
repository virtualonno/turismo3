/* strncpy for the R5900: copies by quadwords or doublewords while no zero byte is seen and enough count remains, then bytewise, then zero-fills the rest. */

	.text
	.align	3
	.globl	strncpy
	.ent	strncpy
strncpy:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	daddu	$8,$4,$0
	or	$7,$5,$4
	addiu	$10,$0,16
	andi	$2,$7,0x7
	addiu	$9,$0,8
	bne	$2,$0,$L70
	andi	$2,$7,0xf
	movz	$9,$10,$2
	bne	$2,$0,$L65
	sltu	$2,$6,$9
	bne	$2,$0,$L70
	nop
	lui	$7,0x101
	ori	$7,$7,0x101
	dsll	$7,$7,16
	ori	$7,$7,0x101
	dsll	$7,$7,16
	ori	$7,$7,0x101
	lq	$3,0($5)
	pcpyld	$9,$7,$7
	pnor	$3,$0,$3
	lui	$7,0x8080
	ori	$7,$7,0x8080
	dsll	$7,$7,16
	ori	$7,$7,0x8080
	dsll	$7,$7,16
	ori	$7,$7,0x8080
	psubb	$2,$3,$9
	pcpyld	$10,$7,$7
	pand	$2,$2,$3
	pand	$2,$2,$10
	pcpyud	$3,$2,$4
	or	$3,$2,$3
	bne	$3,$0,$L69
	daddu	$7,$8,$0
	lq	$3,0($5)
	addiu	$6,$6,-16
	addiu	$5,$5,16
	sltiu	$2,$6,16
	sq	$3,0($7)
	bne	$2,$0,$L69
	addiu	$7,$7,16
	lq	$2,0($5)
	pnor	$3,$0,$2
	psubb	$2,$2,$9
	pand	$2,$2,$3
	pand	$2,$2,$10
	pcpyud	$3,$2,$4
	or	$2,$2,$3
	beql	$2,$0,$L66
	lq	$3,0($5)
	b	$L70
	daddu	$4,$7,$0

$L65:
	bne	$2,$0,$L70
	nop
	ld	$3,0($5)
	lui	$9,0x101
	ori	$9,$9,0x101
	dsll	$9,$9,16
	ori	$9,$9,0x101
	dsll	$9,$9,16
	ori	$9,$9,0x101
	lui	$10,0x8080
	ori	$10,$10,0x8080
	dsll	$10,$10,16
	ori	$10,$10,0x8080
	dsll	$10,$10,16
	ori	$10,$10,0x8080
	dsubu	$2,$3,$9
	nor	$3,$0,$3
	and	$2,$2,$3
	and	$2,$2,$10
	bne	$2,$0,$L69
	daddu	$7,$8,$0
	ld	$3,0($5)
	nop

$L66:
	addiu	$6,$6,-8
	addiu	$5,$5,8
	sltiu	$2,$6,8
	sd	$3,0($7)
	bne	$2,$0,$L69
	addiu	$7,$7,8
	ld	$2,0($5)
	nor	$3,$0,$2
	dsubu	$2,$2,$9
	and	$2,$2,$3
	and	$2,$2,$10
	beql	$2,$0,$L66
	ld	$3,0($5)

$L69:
	daddu	$4,$7,$0
$L70:
	beq	$6,$0,$L73
	daddu	$2,$6,$0
	lbu	$2,0($5)
	addiu	$6,$6,-1
	addiu	$5,$5,1
	sb	$2,0($4)
	sll	$2,$2,24
	bne	$2,$0,$L70
	addiu	$4,$4,1
	daddu	$2,$6,$0
	beq	$2,$0,$L73
	addiu	$6,$6,-1

$L72:
	sb	$0,0($4)
	daddu	$2,$6,$0
	addiu	$4,$4,1
	bne	$2,$0,$L72
	addiu	$6,$6,-1

$L73:
	jr	$31
	daddu	$2,$8,$0

	.set	reorder
	.end	strncpy
