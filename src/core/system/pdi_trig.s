	.text
	.set noreorder

	# Single-precision R5900 FPU-accumulator trig routines (sinCosPair,
	# raceCosine, raceTangent). Retained in assembly (compiler_unresolved)
	# to preserve the exact retail instruction schedule.

	.globl sinCosPair
	.ent sinCosPair
sinCosPair:
	lui $a2, 0x3ea2
	lui $a3, 0x4049
	ori $a2, $a2, 0xf983
	ori $a3, $a3, 0x0fdb
	mtc1 $a2, $f0
	lui $a2, 0x3fc9
	ori $a2, $a2, 0x0fdb
	mfc1 $v0, $f12
	mul.s $f0, $f12, $f0
	sra $v0, $v0, 31
	and $v1, $a3, $v0
	mtc1 $a2, $f4
	mtc1 $v1, $f1
	cvt.w.s $f0, $f0
	add.s $f13, $f12, $f1
	mtc1 $a3, $f2
	cvt.s.w $f1, $f0
	mfc1 $v1, $f0
	lui $a3, 0x3f80
	mtc1 $zero, $f7
	adda.s $f13, $f7
	msub.s $f14, $f1, $f2
	xor $v0, $v0, $v1
	suba.s $f2, $f13
	sll $v0, $v0, 31
	madd.s $f5, $f1, $f2
	or $v0, $v0, $a3
	suba.s $f13, $f4
	mtc1 $v0, $f3
	msub.s $f13, $f1, $f2
	neg.s $f0, $f3
	min.s $f14, $f14, $f5
	mul.s $f2, $f13, $f13
	lui $a3, 0xbe2a
	mul.s $f13, $f13, $f0
	lui $a2, 0x3c08
	mul.s $f5, $f14, $f14
	ori $a3, $a3, 0xaaa4
	mul.s $f14, $f14, $f3
	ori $a2, $a2, 0x873e
	mul.s $f0, $f2, $f2
	mtc1 $a3, $f12
	mul.s $f2, $f2, $f13
	mtc1 $a2, $f11
	mul.s $f1, $f5, $f5
	lui $a3, 0xb94f
	mul.s $f9, $f5, $f14
	lui $a2, 0x362e
	mul.s $f3, $f0, $f13
	ori $a3, $a3, 0xb21f
	mul.s $f8, $f0, $f2
	ori $a2, $a2, 0x9c14
	mul.s $f5, $f1, $f14
	mtc1 $a3, $f6
	mul.s $f10, $f1, $f9
	mtc1 $a2, $f4
	mul.s $f0, $f3, $f0
	adda.s $f13, $f7
	mul.s $f1, $f5, $f1
	madda.s $f12, $f2
	madda.s $f11, $f3
	madda.s $f6, $f8
	madd.s $f13, $f4, $f0
	adda.s $f14, $f7
	madda.s $f12, $f9
	madda.s $f11, $f5
	madda.s $f6, $f10
	madd.s $f14, $f4, $f1
	swc1 $f13, 0($a1)
	jr $ra
	swc1 $f14, 0($a0)
	.end sinCosPair

	.balign 8
	.globl raceCosine__Ff
	.ent raceCosine__Ff
raceCosine__Ff:
	lui $v0, 0x3fc9
	lui $v1, 0x3ea2
	ori $v0, $v0, 0x0fdb
	ori $v1, $v1, 0xf983
	mtc1 $v0, $f1
	add.s $f4, $f12, $f1
	mtc1 $v1, $f0
	add.s $f1, $f1, $f1
	mtc1 $zero, $f3
	mul.s $f0, $f4, $f0
	mfc1 $v1, $f4
	slti $v1, $v1, 0
	cvt.w.s $f0, $f0
	adda.s $f12, $f3
	mfc1 $v0, $f0
	andi $a0, $v0, 0x1
	subu $v0, $v0, $v1
	xor $v1, $v1, $a0
	mtc1 $v0, $f0
	cvt.s.w $f0, $f0
	sll $v1, $v1, 31
	lui $v0, 0x3f80
	or $v1, $v1, $v0
	msub.s $f4, $f0, $f1
	mtc1 $v1, $f2
	mul.s $f1, $f4, $f4
	lui $v0, 0xbe2a
	mul.s $f4, $f4, $f2
	ori $v0, $v0, 0xaaa4
	lui $v1, 0x3c08
	mtc1 $v0, $f7
	ori $v1, $v1, 0x873e
	lui $v0, 0xb94f
	mul.s $f0, $f1, $f1
	mtc1 $v1, $f6
	mul.s $f1, $f1, $f4
	ori $v0, $v0, 0xb21f
	adda.s $f4, $f3
	mtc1 $v0, $f5
	mul.s $f3, $f0, $f4
	lui $v1, 0x362e
	mul.s $f4, $f0, $f1
	ori $v1, $v1, 0x9c14
	madda.s $f7, $f1
	mtc1 $v1, $f2
	mul.s $f0, $f3, $f0
	madda.s $f6, $f3
	madda.s $f5, $f4
	madd.s $f0, $f2, $f0
	jr $ra
	nop
	.end raceCosine__Ff

	.balign 8
	.globl raceTangent
	.ent raceTangent
raceTangent:
	abs.s $f2, $f12
	lui $v1, 0x3f49
	daddu $a1, $zero, $zero
	ori $v1, $v1, 0x0fdb
	lui $v0, 0x3f22
	mtc1 $v1, $f0
	ori $v0, $v0, 0xf983
	mfc1 $a0, $f12
	c.lt.s $f0, $f2
	bc1f .Ltan_poly
	nop
	lui $v1, 0x3f00
	mtc1 $v0, $f0
	lui $v0, 0xbf00
	sra $a0, $a0, 31
	mul.s $f2, $f12, $f0
	movn $v1, $v0, $a0
	lui $v0, 0x3fc9
	mtc1 $v1, $f0
	ori $v0, $v0, 0x0fdb
	mtc1 $v0, $f1
	add.s $f2, $f2, $f0
	cvt.w.s $f2, $f2
	cvt.s.w $f0, $f2
	mfc1 $a1, $f2
	andi $a1, $a1, 0x1
	mul.s $f2, $f0, $f1
	sub.s $f12, $f12, $f2
.Ltan_poly:
	mul.s $f0, $f12, $f12
	lui $v0, 0x3f80
	sub.s $f5, $f5, $f5
	mtc1 $v0, $f4
	lui $v0, 0xbee3
	lui $v1, 0x3c82
	ori $v0, $v0, 0x8e39
	ori $v1, $v1, 0x0821
	mul.s $f2, $f0, $f0
	mtc1 $v0, $f1
	mul.s $f6, $f0, $f12
	mtc1 $v1, $f3
	adda.s $f4, $f5
	lui $v0, 0xbde3
	madda.s $f1, $f0
	ori $v0, $v0, 0x8e39
	mul.s $f4, $f2, $f12
	mtc1 $v0, $f1
	madd.s $f2, $f3, $f2
	lui $v0, 0x3a8a
	adda.s $f12, $f5
	ori $v0, $v0, 0xb356
	madda.s $f1, $f6
	mtc1 $v0, $f0
	madd.s $f0, $f0, $f4
	beq $a1, $zero, .Ltan_even
	nop
	neg.s $f2, $f2
	nop
	div.s $f0, $f2, $f0
	jr $ra
	nop
.Ltan_even:
	nop
	nop
	div.s $f0, $f0, $f2
	jr $ra
	nop
	.end raceTangent
