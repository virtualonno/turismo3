/* Assembler version of strncmp using quadword instructions.

   ============================================================
   Copyright (C) 1999 by Cygnus Solutions. All rights reserved.

   Permission to use, copy, modify, and distribute this
   software is freely granted, provided that this notice
   is preserved.
   ============================================================  */

	.text
	.align	3
	.globl	strncmp
	.ent	strncmp
strncmp:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	bne	$6,$0,$L2
	or	$3,$4,$5

$L1:
	jr	$31
	daddu	$2,$0,$0

$L2:
	andi	$2,$3,0x7
	bne	$2,$0,$L21
	daddu	$2,$6,$0

	andi	$2,$3,0xf
	sltiu	$7,$6,16
	lui	$9,0x101
	ori	$9,$9,0x101
	dsll	$9,$9,16
	ori	$9,$9,0x101
	dsll	$9,$9,16
	ori	$9,$9,0x101
	or	$2,$2,$7
	bne	$2,$0,$L10
	daddu	$7,$4,$0

	lq	$3,0($4)
	pcpyld	$10,$9,$9
	lq	$2,0($5)
	lui	$8,0x8080
	ori	$8,$8,0x8080
	dsll	$8,$8,16
	ori	$8,$8,0x8080
	dsll	$8,$8,16
	ori	$8,$8,0x8080
	psubw	$3,$3,$2
	pcpyld	$9,$8,$8
	pcpyud	$2,$3,$4
	daddu	$8,$5,$0
	or	$3,$2,$3
	bne	$3,$0,$L21
	daddu	$2,$6,$0
	addiu	$6,$6,-16

$L4:
	beq	$6,$0,$L1
	nop
	lq	$2,0($7)
	pnor	$3,$0,$2
	psubb	$2,$2,$10
	pand	$2,$2,$3
	pand	$3,$2,$9
	pcpyud	$2,$3,$4
	or	$2,$2,$3
	bne	$2,$0,$L1
	addiu	$7,$7,16

	sltiu	$2,$6,16
	lq	$3,0($7)
	bne	$2,$0,$L19
	addiu	$8,$8,16
	lq	$2,0($8)
	psubw	$3,$3,$2
	pcpyud	$2,$3,$4
	or	$2,$2,$3
	beql	$2,$0,$L4
	addiu	$6,$6,-16
	beq	$0,$0,$L20
	daddu	$4,$7,$0

$L10:
	sltiu	$2,$6,8
	bne	$2,$0,$L19
	daddu	$8,$5,$0
	ld	$3,0($4)
	ld	$2,0($5)
	bne	$3,$2,$L21
	daddu	$2,$6,$0
	addiu	$6,$6,-8
	lui	$10,0x8080
	ori	$10,$10,0x8080
	dsll	$10,$10,16
	ori	$10,$10,0x8080
	dsll	$10,$10,16
	ori	$10,$10,0x8080

$L12:
	beq	$6,$0,$L1
	nop
	ld	$2,0($7)
	nor	$3,$0,$2
	dsubu	$2,$2,$9
	and	$2,$2,$3
	and	$2,$2,$10
	bne	$2,$0,$L1
	addiu	$7,$7,8

	sltiu	$2,$6,8
	bne	$2,$0,$L19
	addiu	$8,$8,8
	ld	$3,0($7)
	ld	$2,0($8)
	beql	$3,$2,$L12
	addiu	$6,$6,-8

$L19:
	daddu	$4,$7,$0

$L20:
	daddu	$5,$8,$0
	daddu	$2,$6,$0

$L21:
	beq	$2,$0,$L24
	addiu	$6,$6,-1
	beq	$0,$0,$L23
	lb	$3,0($4)
	nop

$L22:
	beq	$6,$0,$L1
	nop
	beq	$7,$0,$L1
	addiu	$4,$4,1
	addiu	$5,$5,1
	lb	$3,0($4)
	addiu	$6,$6,-1

$L23:
	lb	$2,0($5)
	beq	$3,$2,$L22
	lbu	$7,0($4)

$L24:
	lbu	$2,0($5)
	lbu	$3,0($4)
	jr	$31
	subu	$2,$3,$2

	.set	macro
	.set	reorder
	.end	strncmp
