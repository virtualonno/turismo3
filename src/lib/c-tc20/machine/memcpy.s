/* Copy aligned pairs of quadwords, then doublewords and trailing bytes. */
	.text
	.align 2
	.globl memcpy
	.ent memcpy
memcpy:
	.set noreorder
	daddu	$t0, $a0, $zero
	sltiu	$v0, $a2, 32
	bne	$v0, $zero, .Ltail
	daddu	$v1, $t0, $zero
	or	$v0, $a1, $t0
	andi	$v0, $v0, 0xf
	bnel	$v0, $zero, .Ltest
	addiu	$a2, $a2, -1
	daddu	$a3, $t0, $zero

.Lpairs:
	lq	$v1, 0($a1)
	addiu	$a2, $a2, -32
	addiu	$a1, $a1, 16
	sltiu	$a0, $a2, 32
	sq	$v1, 0($a3)
	addiu	$a3, $a3, 16
	lq	$v0, 0($a1)
	addiu	$a1, $a1, 16
	sq	$v0, 0($a3)
	beq	$a0, $zero, .Lpairs
	addiu	$a3, $a3, 16
	sltiu	$v0, $a2, 8
	bne	$v0, $zero, .Ltail
	daddu	$v1, $a3, $zero

.Ldoubles:
	ld	$v1, 0($a1)
	addiu	$a2, $a2, -8
	addiu	$a1, $a1, 8
	sltiu	$v0, $a2, 8
	sd	$v1, 0($a3)
	beq	$v0, $zero, .Ldoubles
	addiu	$a3, $a3, 8
	daddu	$v1, $a3, $zero

.Ltail:
	addiu	$a2, $a2, -1

.Ltest:
	addiu	$v0, $zero, -1
	beq	$a2, $v0, .Ldone
	daddu	$a0, $v0, $zero

.Lbytes:
	lbu	$v0, 0($a1)
	addiu	$a2, $a2, -1
	addiu	$a1, $a1, 1
	sb	$v0, 0($v1)
	bne	$a2, $a0, .Lbytes
	addiu	$v1, $v1, 1

.Ldone:
	jr	$ra
	daddu	$v0, $t0, $zero
	.set reorder
	.end memcpy
