/* Scan aligned blocks for a possible NUL before handing the suffix to strcpy. */
	.text
	.align 2
	.globl strcat
	.ent strcat
strcat:
	.set noreorder
	addiu	$sp, $sp, -32
	sq	$s0, 0($sp)
	daddu	$s0, $a0, $zero
	andi	$v0, $s0, 0x7
	bne	$v0, $zero, .Lbytes
	sq	$ra, 16($sp)
	andi	$v0, $s0, 0xf
	lui	$v1, 0x101
	ori	$v1, $v1, 0x101
	dsll	$v1, $v1, 0x10
	ori	$v1, $v1, 0x101
	dsll	$v1, $v1, 0x10
	ori	$v1, $v1, 0x101
	lui	$a0, 0x8080
	ori	$a0, $a0, 0x8080
	dsll	$a0, $a0, 0x10
	ori	$a0, $a0, 0x8080
	dsll	$a0, $a0, 0x10
	ori	$a0, $a0, 0x8080
	bne	$v0, $zero, .Ldoubles
	ld	$a2, 0($s0)
	lq	$v0, 0($s0)
	pcpyld	$a3, $v1, $v1
	pcpyld	$t0, $a0, $a0
	psubb	$v1, $v0, $a3
	pnor	$v0, $zero, $v0
	pand	$v1, $v1, $v0
	pand	$v1, $v1, $t0
	pcpyud	$v0, $v1, $v1
	or	$v1, $v0, $v1
	bne	$v1, $zero, .Lbytes
	daddu	$a0, $s0, $zero
	addiu	$a2, $a0, 16

.Lquads:
	lq	$v0, 0($a2)
	pnor	$v1, $zero, $v0
	psubb	$v0, $v0, $a3
	pand	$v0, $v0, $v1
	pand	$v0, $v0, $t0
	pcpyud	$v1, $v0, $v0
	or	$v0, $v0, $v1
	beql	$v0, $zero, .Lquads
	addiu	$a2, $a2, 16
	beq	$zero, $zero, .Lbytes
	daddu	$a0, $a2, $zero

.Ldoubles:
	daddu	$a3, $v1, $zero
	daddu	$t0, $a0, $zero
	dsubu	$v1, $a2, $v1
	nor	$v0, $zero, $a2
	and	$v1, $v1, $v0
	and	$v1, $v1, $a0
	bne	$v1, $zero, .Lbytes
	daddu	$a0, $s0, $zero
	addiu	$a2, $s0, 8

.Lscan:
	ld	$v0, 0($a2)
	nor	$v1, $zero, $v0
	dsubu	$v0, $v0, $a3
	and	$v0, $v0, $v1
	and	$v0, $v0, $t0
	beql	$v0, $zero, .Lscan
	addiu	$a2, $a2, 8
	daddu	$a0, $a2, $zero

.Lbytes:
	lb	$v0, 0($a0)
	bnel	$v0, $zero, .Lbytes
	addiu	$a0, $a0, 1
	jal	strcpy
	nop
	daddu	$v0, $s0, $zero
	lq	$ra, 16($sp)
	lq	$s0, 0($sp)
	jr	$ra
	addiu	$sp, $sp, 32
	.set reorder
	.end strcat
