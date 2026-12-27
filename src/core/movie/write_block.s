	.text
	.align 3
	.set noreorder

	# void mpeg::writeBlock(unsigned char *dest, void *block, int add)
	# Saturates 384 signed 16-bit macroblock samples (optionally adding to existing
	# unsigned 8-bit prediction samples) using R5900 MMI quadword instructions.
	.globl writeBlock__4mpegPUcPvi
	.ent writeBlock__4mpegPUcPvi
writeBlock__4mpegPUcPvi:
	pref 0, 0($a3)
	daddu $a3, $a1, $zero
	daddu $t2, $a0, $zero
	pnor $t1, $zero, $zero
	psrlh $t1, $t1, 8
	bne $a2, $zero, .Ladd
	addiu $t4, $a3, 768
	addiu $a2, $a3, 768
.Lcopy:
	lq $v1, 0($a3)
	addiu $a1, $a3, 64
	beq $a1, $a2, .Lcopy_nopref
	nop
	pref 0, 0($a1)
.Lcopy_nopref:
	lq $v0, 16($a3)
	pmaxh $v1, $v1, $zero
	pminh $v1, $v1, $t1
	lq $a0, 32($a3)
	pmaxh $v0, $v0, $zero
	pminh $v0, $v0, $t1
	ppacb $v0, $v0, $v1
	lq $v1, 48($a3)
	pmaxh $a0, $a0, $zero
	pminh $a0, $a0, $t1
	pmaxh $v1, $v1, $zero
	pminh $v1, $v1, $t1
	ppacb $v1, $v1, $a0
	sq $v0, 0($t2)
	sq $v1, 16($t2)
	addiu $t2, $t2, 32
	daddu $a3, $a1, $zero
	bne $a3, $a2, .Lcopy
	nop
	jr $ra
	nop
.Ladd:
	lq $t0, 0($t2)
	lq $a2, 0($a3)
	addiu $t3, $a3, 64
	beq $t3, $t4, .Ladd_nopref
	nop
	pref 0, 0($t3)
.Ladd_nopref:
	pextlb $v1, $zero, $t0
	pextub $a0, $zero, $t0
	lq $v0, 16($a3)
	paddh $a2, $a2, $v1
	pmaxh $a2, $a2, $zero
	pminh $a2, $a2, $t1
	lq $a1, 16($t2)
	lq $v1, 32($a3)
	paddh $v0, $v0, $a0
	pmaxh $v0, $v0, $zero
	pminh $v0, $v0, $t1
	ppacb $t0, $v0, $a2
	pextlb $a0, $zero, $a1
	pextub $a1, $zero, $a1
	lq $v0, 48($a3)
	paddh $v1, $v1, $a0
	pmaxh $v1, $v1, $zero
	pminh $v1, $v1, $t1
	paddh $v0, $v0, $a1
	pmaxh $v0, $v0, $zero
	pminh $v0, $v0, $t1
	ppacb $a1, $v0, $v1
	sq $t0, 0($t2)
	sq $a1, 16($t2)
	addiu $t2, $t2, 32
	daddu $a3, $t3, $zero
	bne $a3, $t4, .Ladd
	nop
	jr $ra
	nop
	.end writeBlock__4mpegPUcPvi
