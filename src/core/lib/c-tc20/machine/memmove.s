/* Copy backwards only when the destination begins inside the source. */
	.text
	.align 2
	.globl memmove
	.ent memmove
memmove:
	.set noreorder
	daddu	$t0, $a0, $zero
	sltu	$v0, $a1, $t0
	beq	$v0, $zero, .Lforward
	daddu	$v1, $t0, $zero
	addu	$a3, $a1, $a2
	sltu	$v0, $t0, $a3
	beq	$v0, $zero, .Lforward
	addiu	$v0, $zero, -1
	addu	$v1, $t0, $a2
	addiu	$a2, $a2, -1
	beq	$a2, $v0, .Ldone
	daddu	$a1, $a3, $zero
	daddu	$a0, $v0, $zero

.Lbackward:
	addiu	$a1, $a1, -1
	addiu	$v1, $v1, -1
	lbu	$v0, 0($a1)
	addiu	$a2, $a2, -1
	bne	$a2, $a0, .Lbackward
	sb	$v0, 0($v1)
	jr	$ra
	daddu	$v0, $t0, $zero

.Lforward:
	sltiu	$v0, $a2, 32
	bnel	$v0, $zero, .Ltest
	addiu	$a2, $a2, -1
	or	$v0, $a1, $v1
	andi	$v0, $v0, 0xf
	bnel	$v0, $zero, .Ltest
	addiu	$a2, $a2, -1
	daddu	$a3, $v1, $zero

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
	.end memmove
