/* Mask the prefix before the string, then pack the matching byte lanes to locate the first NUL. */
	.text
	.align 3
	.globl strlen
	.ent strlen
strlen:
	.set noreorder
	andi	$t0, $a0, 0xf
	addiu	$t1, $zero, -1
	sll	$t2, $t0, 0x3
	sub	$a1, $a0, $t0
	dsllv	$t3, $t1, $t2
	lq	$v1, 0($a1)
	andi	$t4, $t0, 0x8
	nor	$t3, $t3, $zero
	beql	$t4, $zero, .Ltest
	or	$v1, $v1, $t3
	pcpyld	$t4, $t3, $t1
	por	$v1, $v1, $t4

.Ltest:
	pceqb	$t2, $v1, $zero
	pcpyud	$t1, $t2, $zero
	or	$t0, $t2, $t1
	bne	$t0, $zero, .Lfound
	sub	$v0, $a1, $a0

.Lnext:
	lq	$v1, 16($a1)
	addi	$a1, $a1, 16
	pceqb	$t2, $v1, $zero
	pcpyud	$t1, $t2, $zero
	or	$t0, $t2, $t1
	beq	$t0, $zero, .Lnext
	sub	$v0, $a1, $a0

.Lfound:
	beql	$t2, $zero, .Lcount
	addi	$v0, $v0, 8
	daddu	$t1, $t2, $zero

.Lcount:
	ppac5	$t0, $t1
	ppach	$t0, $zero, $t0
	dsub	$t1, $zero, $t0
	xor	$t0, $t0, $t1
	dsll	$t0, $t0, 0x1f
	plzcw	$t0, $t0
	addi	$v0, $v0, 7
	dsrl32	$t0, $t0, 0x2
	jr	$ra
	sub	$v0, $v0, $t0
	.set reorder
	.end strlen
