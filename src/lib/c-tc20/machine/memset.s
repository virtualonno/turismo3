/* Broadcast the low byte through a halfword, then fill aligned blocks. */
	.text
	.align 2
	.globl memset
	.ent memset
memset:
	.set noreorder
	sltiu	$v0, $a2, 8
	bne	$v0, $zero, .Ltail
	daddu	$v1, $a0, $zero
	andi	$v0, $a0, 0xf
	bne	$v0, $zero, .Ltail
	daddu	$a3, $a0, $zero
	andi	$t1, $a1, 0xff
	sltiu	$t2, $a2, 32
	daddu	$t0, $t1, $zero
	dsll	$v1, $t0, 0x8
	or	$t0, $v1, $t1
	pcpyh	$v1, $t0
	bne	$t2, $zero, .Lcheck
	sltiu	$v0, $a2, 8
	pcpyld	$t0, $v1, $v1

.Lpairs:
	sq	$t0, 0($a3)
	addiu	$a2, $a2, -32
	addiu	$a3, $a3, 16
	sltiu	$v0, $a2, 32
	sq	$t0, 0($a3)
	beq	$v0, $zero, .Lpairs
	addiu	$a3, $a3, 16
	beq	$zero, $zero, .Lcheck
	sltiu	$v0, $a2, 8

.Ldoubles:
	addiu	$a2, $a2, -8
	addiu	$a3, $a3, 8
	sltiu	$v0, $a2, 8

.Lcheck:
	beql	$v0, $zero, .Ldoubles
	sd	$v1, 0($a3)
	daddu	$v1, $a3, $zero

.Ltail:
	lui	$v0, 0xffff
	addiu	$a2, $a2, -1
	ori	$v0, $v0, 0xffff
	beq	$a2, $v0, .Ldone
	nop
	lui	$v0, 0xffff
	ori	$v0, $v0, 0xffff

.Lbytes:
	sb	$a1, 0($v1)
	addiu	$a2, $a2, -1
	bne	$a2, $v0, .Lbytes
	addiu	$v1, $v1, 1

.Ldone:
	jr	$ra
	daddu	$v0, $a0, $zero
	.set reorder
	.end memset
