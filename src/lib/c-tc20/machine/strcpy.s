/* Test for zero bytes before storing a whole aligned block. */
	.text
	.align 2
	.globl strcpy
	.ent strcpy
strcpy:
	.set noreorder
	daddu	$a3, $a0, $zero
	or	$t0, $a1, $a3
	andi	$v0, $t0, 0x7
	bne	$v0, $zero, .Lbytes
	daddu	$v1, $a3, $zero
	andi	$v0, $t0, 0xf
	lui	$t1, 0x101
	ori	$t1, $t1, 0x101
	dsll	$t1, $t1, 0x10
	ori	$t1, $t1, 0x101
	dsll	$t1, $t1, 0x10
	ori	$t1, $t1, 0x101
	lui	$a0, 0x8080
	ori	$a0, $a0, 0x8080
	dsll	$a0, $a0, 0x10
	ori	$a0, $a0, 0x8080
	dsll	$a0, $a0, 0x10
	ori	$a0, $a0, 0x8080
	bnel	$v0, $zero, .Ldoubles
	ld	$t2, 0($a1)
	pcpyld	$t2, $t1, $t1
	lq	$t1, 0($a1)
	pcpyld	$t0, $a0, $a0
	psubb	$v0, $t1, $t2
	pnor	$v1, $zero, $t1
	pand	$v0, $v0, $v1
	pand	$v0, $v0, $t0
	pcpyud	$a0, $v0, $t1
	or	$v1, $v0, $a0
	bne	$v1, $zero, .Ltail
	daddu	$a2, $a3, $zero

.Lquads:
	sq	$t1, 0($a2)
	addiu	$a1, $a1, 16
	lq	$t1, 0($a1)
	psubb	$v0, $t1, $t2
	pnor	$v1, $zero, $t1
	pand	$v0, $v0, $v1
	pand	$v0, $v0, $t0
	pcpyud	$a0, $v0, $t1
	or	$v1, $v0, $a0
	beq	$v1, $zero, .Lquads
	addiu	$a2, $a2, 16
	beq	$zero, $zero, .Lbytes
	daddu	$v1, $a2, $zero

.Ldoubles:
	dsubu	$v0, $t2, $t1
	nor	$v1, $zero, $t2
	and	$v0, $v0, $v1
	and	$v0, $v0, $a0
	bne	$v0, $zero, .Ltail
	daddu	$a2, $a3, $zero

.LcopyDouble:
	sd	$t2, 0($a2)
	addiu	$a1, $a1, 8
	ld	$t2, 0($a1)
	nor	$v0, $zero, $t2
	dsubu	$v1, $t2, $t1
	and	$v1, $v1, $v0
	and	$v1, $v1, $a0
	beq	$v1, $zero, .LcopyDouble
	addiu	$a2, $a2, 8

.Ltail:
	daddu	$v1, $a2, $zero

.Lbytes:
	lbu	$v0, 0($a1)
	addiu	$a1, $a1, 1
	sb	$v0, 0($v1)
	sll	$v0, $v0, 0x18
	bne	$v0, $zero, .Lbytes
	addiu	$v1, $v1, 1
	jr	$ra
	daddu	$v0, $a3, $zero
	.set reorder
	.end strcpy
