/* strcat for the R5900: finds the end of the destination a quadword or doubleword at a time, then hands the copy to strcpy. */

	.text
	.align	2
	.globl	strcat
	.ent	strcat
strcat:
	.frame	$sp,32,$31
	.mask	0x80010000,-16
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	addiu	$sp,$sp,-32
	sq	$16,0($sp)
	daddu	$16,$4,$0
	andi	$2,$16,0x7
	bne	$2,$0,$L48
	sq	$31,16($sp)
	andi	$2,$16,0xf
	lui	$3,0x101
	ori	$3,$3,0x101
	dsll	$3,$3,16
	ori	$3,$3,0x101
	dsll	$3,$3,16
	ori	$3,$3,0x101
	lui	$4,0x8080
	ori	$4,$4,0x8080
	dsll	$4,$4,16
	ori	$4,$4,0x8080
	dsll	$4,$4,16
	ori	$4,$4,0x8080
	bne	$2,$0,$L44
	ld	$6,0($16)
	lq	$2,0($16)
	pcpyld	$7,$3,$3
	pcpyld	$8,$4,$4
	psubb	$3,$2,$7
	pnor	$2,$0,$2
	pand	$3,$3,$2
	pand	$3,$3,$8
	pcpyud	$2,$3,$3
	or	$3,$2,$3
	bne	$3,$0,$L48
	daddu	$4,$16,$0
	addiu	$6,$4,16

$L42:
	lq	$2,0($6)
	pnor	$3,$0,$2
	psubb	$2,$2,$7
	pand	$2,$2,$3
	pand	$2,$2,$8
	pcpyud	$3,$2,$2
	or	$2,$2,$3
	beql	$2,$0,$L42
	addiu	$6,$6,16
	b	$L48
	daddu	$4,$6,$0

$L44:
	daddu	$7,$3,$0
	daddu	$8,$4,$0
	dsubu	$3,$6,$3
	nor	$2,$0,$6
	and	$3,$3,$2
	and	$3,$3,$4
	bne	$3,$0,$L48
	daddu	$4,$16,$0
	addiu	$6,$16,8

$L45:
	ld	$2,0($6)
	nor	$3,$0,$2
	dsubu	$2,$2,$7
	and	$2,$2,$3
	and	$2,$2,$8
	beql	$2,$0,$L45
	addiu	$6,$6,8
	daddu	$4,$6,$0

$L48:
	lb	$2,0($4)
	bnel	$2,$0,$L48
	addiu	$4,$4,1
	jal	strcpy
	nop
	daddu	$2,$16,$0
	lq	$31,16($sp)
	lq	$16,0($sp)
	jr	$31
	addiu	$sp,$sp,32

	.set	reorder
	.end	strcat
