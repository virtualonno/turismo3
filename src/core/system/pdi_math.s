	.text
	.set noreorder

	# Single-precision R5900 FPU-accumulator math routines (arcTangent,
	# raceSine, pdistd::expf, pdistd::logf). Every polynomial coefficient
	# is materialized inline via lui/ori/mtc1 with no .lit4 loads.
	# Retained in assembly (compiler_unresolved) to preserve the exact
	# retail instruction schedule.

	.globl arcTangent
	.ent arcTangent
arcTangent:
	daddu $a0, $zero, $zero
	abs.s $f9, $f12
	mfc1 $a1, $f12
	lui $v1, 0x3f80
	mtc1 $v1, $f6
	lui $v1, 0x3ed4
	lui $v0, 0x401a
	ori $v1, $v1, 0x13cd
	ori $v0, $v0, 0x827a
	div.s $f4, $f6, $f9
	mtc1 $a0, $f7
	sub.s $f3, $f6, $f9
	mtc1 $v0, $f2
	add.s $f1, $f6, $f9
	mtc1 $v1, $f0
	c.lt.s $f2, $f9
	div.s $f8, $f3, $f1
	bc1f .Latan_mid
	c.lt.s $f0, $f9
	mov.s $f9, $f4
	beq $zero, $zero, .Latan_poly
	ori $a0, $a0, 0x1
.Latan_mid:
	bc1f .Latan_poly
	nop
	mov.s $f9, $f8
	lui $a0, 0xffff
.Latan_poly:
	mul.s $f5, $f9, $f9
	lui $v1, 0x3f8e
	adda.s $f6, $f7
	ori $v1, $v1, 0x38e4
	mtc1 $v1, $f1
	lui $v1, 0x3e73
	mul.s $f2, $f5, $f5
	ori $v1, $v1, 0xcf3d
	mul.s $f4, $f5, $f9
	mtc1 $v1, $f0
	madda.s $f1, $f5
	lui $v1, 0x3f47
	ori $v1, $v1, 0x1c72
	madd.s $f0, $f0, $f2
	mtc1 $v1, $f3
	adda.s $f9, $f7
	lui $v1, 0x3d8a
	mul.s $f5, $f4, $f5
	ori $v1, $v1, 0xb356
	mtc1 $v1, $f1
	div.s $f0, $f6, $f0
	lui $v1, 0x3fc9
	madda.s $f3, $f4
	ori $v1, $v1, 0x0fdb
	madd.s $f1, $f1, $f5
	mtc1 $v1, $f3
	lui $v1, 0x3f49
	ori $v1, $v1, 0x0fdb
	mtc1 $v1, $f2
	mul.s $f1, $f1, $f0
	bgez $a0, .Latan_chk_hi
	nop
	sub.s $f1, $f2, $f1
	beq $zero, $zero, .Latan_sign
	nop
.Latan_chk_hi:
	blez $a0, .Latan_sign
	nop
	sub.s $f1, $f3, $f1
.Latan_sign:
	bgez $a1, .Latan_ret
	nop
	neg.s $f1, $f1
.Latan_ret:
	jr $ra
	mov.s $f0, $f1
	.end arcTangent

	.balign 8
	.globl raceSine__Ff
	.ent raceSine__Ff
raceSine__Ff:
	lui $v0, 0x3ea2
	lui $v1, 0x3fc9
	ori $v0, $v0, 0xf983
	ori $v1, $v1, 0x0fdb
	mtc1 $v0, $f1
	mul.s $f1, $f12, $f1
	mfc1 $a0, $f12
	mtc1 $v1, $f0
	cvt.w.s $f1, $f1
	slti $a0, $a0, 0
	add.s $f3, $f0, $f0
	mtc1 $zero, $f4
	suba.s $f12, $f0
	mfc1 $v0, $f1
	nor $v1, $v0, $v0
	subu $v0, $v0, $a0
	andi $v1, $v1, 0x1
	mtc1 $v0, $f0
	xor $a0, $a0, $v1
	cvt.s.w $f0, $f0
	sll $a0, $a0, 31
	lui $v1, 0x3f80
	or $a0, $a0, $v1
	msub.s $f12, $f0, $f3
	mtc1 $a0, $f2
	mul.s $f1, $f12, $f12
	lui $v1, 0xbe2a
	mul.s $f12, $f12, $f2
	ori $v1, $v1, 0xaaa4
	lui $v0, 0x3c08
	mtc1 $v1, $f7
	ori $v0, $v0, 0x873e
	lui $v1, 0xb94f
	mul.s $f0, $f1, $f1
	mtc1 $v0, $f6
	mul.s $f1, $f1, $f12
	ori $v1, $v1, 0xb21f
	adda.s $f12, $f4
	mtc1 $v1, $f5
	mul.s $f3, $f0, $f12
	lui $v0, 0x362e
	mul.s $f4, $f0, $f1
	ori $v0, $v0, 0x9c14
	madda.s $f7, $f1
	mtc1 $v0, $f2
	mul.s $f0, $f3, $f0
	madda.s $f6, $f3
	madda.s $f5, $f4
	madd.s $f0, $f2, $f0
	jr $ra
	nop
	.end raceSine__Ff

	.balign 8
	.globl expf__6pdistdf
	.ent expf__6pdistdf
expf__6pdistdf:
	lui $v1, 0x3fb8
	mfc1 $a2, $f12
	abs.s $f12, $f12
	ori $v1, $v1, 0xaa3b
	lui $v0, 0x3f31
	mtc1 $v1, $f1
	ori $v0, $v0, 0x7218
	lui $v1, 0x3f80
	mtc1 $v0, $f0
	mul.s $f1, $f1, $f12
	mtc1 $v1, $f13
	cvt.w.s $f2, $f1
	cvt.s.w $f1, $f2
	mfc1 $a1, $f2
	mul.s $f1, $f1, $f0
	sub.s $f12, $f12, $f1
	mul.s $f2, $f12, $f12
	mtc1 $zero, $f1
	lui $v0, 0x3c83
	lui $a0, 0x3f00
	ori $v0, $v0, 0x4835
	mtc1 $a0, $f3
	lui $v1, 0x38b7
	mtc1 $v0, $f11
	mul.s $f0, $f2, $f12
	ori $v1, $v1, 0x5147
	mul.s $f9, $f2, $f2
	mtc1 $v1, $f8
	lui $v0, 0x3378
	lui $v1, 0x3dec
	ori $v0, $v0, 0x4d94
	ori $v1, $v1, 0x4ec5
	mul.s $f4, $f0, $f2
	mtc1 $v0, $f6
	mul.s $f5, $f9, $f0
	mtc1 $v1, $f7
	mul.s $f10, $f0, $f0
	lui $v0, 0x3abe
	mula.s $f3, $f12
	ori $v0, $v0, 0xf4a9
	madda.s $f11, $f0
	mtc1 $v0, $f3
	madda.s $f8, $f4
	lui $v0, 0x3659
	madda.s $f6, $f5
	ori $v0, $v0, 0x43e2
	madd.s $f1, $f1, $f1
	mtc1 $v0, $f0
	madda.s $f7, $f2
	addiu $a1, $a1, 127
	madda.s $f3, $f9
	sll $a1, $a1, 23
	madda.s $f0, $f10
	mtc1 $a1, $f2
	add.s $f1, $f1, $f1
	madd.s $f0, $f13, $f13
	sub.s $f1, $f0, $f1
	mul.s $f0, $f0, $f2
	bgez $a2, .Lexp_pos
	nop
	nop
	nop
	div.s $f0, $f1, $f0
	jr $ra
	nop
.Lexp_pos:
	nop
	nop
	div.s $f0, $f0, $f1
	jr $ra
	nop
	.end expf__6pdistdf

	.balign 8
	.globl logf__6pdistdf
	.ent logf__6pdistdf
logf__6pdistdf:
	lui $a0, 0x3f80
	mfc1 $a1, $f12
	lui $v0, 0xff80
	mtc1 $a0, $f0
	lui $v1, 0xc000
	or $v0, $v0, $a1
	subu $v0, $v0, $v1
	mtc1 $a0, $f2
	lui $v1, 0x4020
	mtc1 $v0, $f12
	lui $a2, 0x4000
	mtc1 $v1, $f1
	sub.s $f12, $f12, $f0
	mtc1 $a2, $f6
	lui $a0, 0x400e
	srl $a1, $a1, 23
	ori $a0, $a0, 0x38e4
	addiu $v0, $zero, 127
	subu $a1, $a1, $v0
	lui $v1, 0x3fa7
	mtc1 $a0, $f4
	ori $v1, $v1, 0x1c72
	mtc1 $a1, $f3
	mul.s $f11, $f1, $f12
	mtc1 $v1, $f8
	mul.s $f1, $f12, $f12
	lui $v0, 0x3f55
	mov.s $f0, $f12
	ori $v0, $v0, 0x5555
	cvt.s.w $f3, $f3
	mtc1 $v0, $f5
	add.s $f2, $f2, $f11
	lui $v0, 0x3f31
	mul.s $f10, $f6, $f1
	ori $v0, $v0, 0x7218
	mul.s $f11, $f4, $f1
	mtc1 $v0, $f9
	mul.s $f1, $f1, $f12
	lui $v0, 0x3e9c
	lui $v1, 0x3df3
	ori $v0, $v0, 0x71c7
	add.s $f0, $f0, $f10
	ori $v1, $v1, 0xcf3d
	add.s $f2, $f2, $f11
	mtc1 $v0, $f7
	mul.s $f10, $f8, $f1
	mtc1 $v1, $f6
	mul.s $f11, $f5, $f1
	lui $v0, 0x3c94
	mul.s $f1, $f1, $f12
	ori $v0, $v0, 0x73f2
	lui $v1, 0x3b82
	mtc1 $v0, $f5
	add.s $f0, $f0, $f10
	ori $v1, $v1, 0x0821
	add.s $f2, $f2, $f11
	mtc1 $v1, $f4
	mul.s $f10, $f7, $f1
	mul.s $f11, $f6, $f1
	mul.s $f1, $f1, $f12
	mul.s $f3, $f3, $f9
	add.s $f0, $f0, $f10
	add.s $f2, $f2, $f11
	mul.s $f10, $f5, $f1
	mul.s $f11, $f4, $f1
	add.s $f0, $f0, $f10
	add.s $f2, $f2, $f11
	div.s $f0, $f0, $f2
	jr $ra
	add.s $f0, $f3, $f0
	.end logf__6pdistdf
