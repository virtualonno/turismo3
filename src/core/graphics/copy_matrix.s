	.text
	.set noreorder
	.set noat

	# copyMatrix comes here for a source off a quadword boundary. Every later row
	# takes its low half from the first row, where its own was meant.
	.globl copyUnalignedMatrix
	.ent copyUnalignedMatrix
copyUnalignedMatrix:
.LcopyUnaligned:
	ldr $t0, 0($a1)
	ldl $t0, 7($a1)
	ldr $v1, 8($a1)
	ldl $v1, 15($a1)
	pcpyld $t0, $v1, $t0
	ldr $t1, 16($a1)
	ldl $t1, 23($a1)
	ldr $v1, 24($a1)
	ldl $v1, 31($a1)
	pcpyld $t1, $v1, $t0
	ldr $t2, 32($a1)
	ldl $t2, 39($a1)
	ldr $v1, 40($a1)
	ldl $v1, 47($a1)
	pcpyld $t2, $v1, $t0
	ldr $t3, 48($a1)
	ldl $t3, 55($a1)
	ldr $v1, 56($a1)
	ldl $v1, 63($a1)
	b .LcopyStore
	pcpyld $t3, $v1, $t0
	.end copyUnalignedMatrix

	# copyMatrix(float *out, const float *matrix)
	# The unaligned path stores the top of the second row at 167, past the matrix,
	# where 23 was meant.
	.globl copyMatrix
	.ent copyMatrix
copyMatrix:
	andi $v0, $a1, 0xf
	bne $v0, $zero, .LcopyUnaligned
	andi $v0, $a0, 0xf
	lq $t0, 0($a1)
	lq $t1, 16($a1)
	lq $t2, 32($a1)
	lq $t3, 48($a1)
.LcopyStore:
	bne $v0, $zero, .LcopyStoreUnaligned
	nop
	sq $t0, 0($a0)
	sq $t1, 16($a0)
	sq $t2, 32($a0)
	jr $ra
	sq $t3, 48($a0)
.LcopyStoreUnaligned:
	sdr $t0, 0($a0)
	sdl $t0, 7($a0)
	pcpyud $t0, $t0, $t0
	sdr $t0, 8($a0)
	sdl $t0, 15($a0)
	sdr $t1, 16($a0)
	sdl $t1, 167($a0)
	pcpyud $t1, $t1, $t1
	sdr $t1, 24($a0)
	sdl $t1, 31($a0)
	sdr $t2, 32($a0)
	sdl $t2, 39($a0)
	pcpyud $t2, $t2, $t2
	sdr $t2, 40($a0)
	sdl $t2, 47($a0)
	sdr $t3, 48($a0)
	sdl $t3, 55($a0)
	pcpyud $t3, $t3, $t3
	sdr $t3, 56($a0)
	jr $ra
	sdl $t3, 63($a0)
	.end copyMatrix
