/* Bound block loads by the remaining count and zero-pad after the terminator. */
	.text
	.align 2
	.globl strncpy
	.ent strncpy
strncpy:
	.set noreorder
	daddu	$t0, $a0, $zero
	or	$a3, $a1, $a0
	addiu	$t2, $zero, 16
	andi	$v0, $a3, 0x7
	addiu	$t1, $zero, 8
	bne	$v0, $zero, .Lbytes
	andi	$v0, $a3, 0xf
	movz	$t1, $t2, $v0
	bne	$v0, $zero, .Ldoubles
	sltu	$v0, $a2, $t1
	bne	$v0, $zero, .Lbytes
	nop
	lui	$a3, 0x101
	ori	$a3, $a3, 0x101
	dsll	$a3, $a3, 0x10
	ori	$a3, $a3, 0x101
	dsll	$a3, $a3, 0x10
	ori	$a3, $a3, 0x101
	lq	$v1, 0($a1)
	pcpyld	$t1, $a3, $a3
	pnor	$v1, $zero, $v1
	lui	$a3, 0x8080
	ori	$a3, $a3, 0x8080
	dsll	$a3, $a3, 0x10
	ori	$a3, $a3, 0x8080
	dsll	$a3, $a3, 0x10
	ori	$a3, $a3, 0x8080
	psubb	$v0, $v1, $t1
	pcpyld	$t2, $a3, $a3
	pand	$v0, $v0, $v1
	pand	$v0, $v0, $t2
	pcpyud	$v1, $v0, $a0
	or	$v1, $v0, $v1
	bne	$v1, $zero, .Ltail
	daddu	$a3, $t0, $zero
	lq	$v1, 0($a1)
	addiu	$a2, $a2, -16
	addiu	$a1, $a1, 16
	sltiu	$v0, $a2, 16
	sq	$v1, 0($a3)
	bne	$v0, $zero, .Ltail
	addiu	$a3, $a3, 16
	lq	$v0, 0($a1)
	pnor	$v1, $zero, $v0
	psubb	$v0, $v0, $t1
	pand	$v0, $v0, $v1
	pand	$v0, $v0, $t2
	pcpyud	$v1, $v0, $a0
	or	$v0, $v0, $v1
	beql	$v0, $zero, .LcopyDouble
	lq	$v1, 0($a1)
	beq	$zero, $zero, .Lbytes
	daddu	$a0, $a3, $zero

.Ldoubles:
	bne	$v0, $zero, .Lbytes
	nop
	ld	$v1, 0($a1)
	lui	$t1, 0x101
	ori	$t1, $t1, 0x101
	dsll	$t1, $t1, 0x10
	ori	$t1, $t1, 0x101
	dsll	$t1, $t1, 0x10
	ori	$t1, $t1, 0x101
	lui	$t2, 0x8080
	ori	$t2, $t2, 0x8080
	dsll	$t2, $t2, 0x10
	ori	$t2, $t2, 0x8080
	dsll	$t2, $t2, 0x10
	ori	$t2, $t2, 0x8080
	dsubu	$v0, $v1, $t1
	nor	$v1, $zero, $v1
	and	$v0, $v0, $v1
	and	$v0, $v0, $t2
	bne	$v0, $zero, .Ltail
	daddu	$a3, $t0, $zero
	ld	$v1, 0($a1)
	nop

.LcopyDouble:
	addiu	$a2, $a2, -8
	addiu	$a1, $a1, 8
	sltiu	$v0, $a2, 8
	sd	$v1, 0($a3)
	bne	$v0, $zero, .Ltail
	addiu	$a3, $a3, 8
	ld	$v0, 0($a1)
	nor	$v1, $zero, $v0
	dsubu	$v0, $v0, $t1
	and	$v0, $v0, $v1
	and	$v0, $v0, $t2
	beql	$v0, $zero, .LcopyDouble
	ld	$v1, 0($a1)

.Ltail:
	daddu	$a0, $a3, $zero

.Lbytes:
	beq	$a2, $zero, .Ldone
	daddu	$v0, $a2, $zero
	lbu	$v0, 0($a1)
	addiu	$a2, $a2, -1
	addiu	$a1, $a1, 1
	sb	$v0, 0($a0)
	sll	$v0, $v0, 0x18
	bne	$v0, $zero, .Lbytes
	addiu	$a0, $a0, 1
	daddu	$v0, $a2, $zero
	beq	$v0, $zero, .Ldone
	addiu	$a2, $a2, -1

.Lpad:
	sb	$zero, 0($a0)
	daddu	$v0, $a2, $zero
	addiu	$a0, $a0, 1
	bne	$v0, $zero, .Lpad
	addiu	$a2, $a2, -1

.Ldone:
	jr	$ra
	daddu	$v0, $t0, $zero
	.set reorder
	.end strncpy
