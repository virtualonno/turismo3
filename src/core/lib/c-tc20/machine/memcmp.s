/* Assembler version of memcmp using quadword instructions.

   ============================================================
   Copyright (C) 1999 by Cygnus Solutions. All rights reserved.

   Permission to use, copy, modify, and distribute this
   software is freely granted, provided that this notice
   is preserved.
   ============================================================  */

	.text
	.align	2
	.globl	memcmp
	.ent	memcmp
memcmp:
	.frame	$sp,0,$31
	.mask	0x00000000,0
	.fmask	0x00000000,0
	.set	noreorder
	.set	nomacro

	sltu	$2,$6,16
	bne	$2,$0,$L1
	or	$2,$4,$5
	andi	$2,$2,0xf
	bne	$2,$0,$L1
	nop

$L2:
	lq	$3,0($4)
	sltu	$7,$6,32
	lq	$2,0($5)
	addiu	$4,$4,16
	pxor	$8,$2,$3
	addiu	$2,$5,16
	pcpyud	$10,$8,$7
	or	$9,$10,$8
	movz	$5,$2,$9
	bnel	$9,$0,$L1
	addiu	$4,$4,-16
	beq	$7,$0,$L2
	addiu	$6,$6,-16

$L1:
	lui	$2,0xffff
	addiu	$6,$6,-1
	ori	$2,$2,0xffff
	beq	$6,$2,$L4
	nop
	lui	$7,0xffff
	ori	$7,$7,0xffff

$L3:
	lbu	$3,0($4)
	lbu	$2,0($5)
	beq	$3,$2,$L5
	addiu	$4,$4,1
	jr	$31
	subu	$2,$3,$2

$L5:
	addiu	$6,$6,-1
	bne	$6,$7,$L3
	addiu	$5,$5,1

$L4:
	jr	$31
	daddu	$2,$0,$0

	.set	macro
	.set	reorder
	.end	memcmp
