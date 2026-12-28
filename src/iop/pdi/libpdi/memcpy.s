	.text
	.set	noreorder
	.set	noat
	.globl	pdiMemcpy
	.ent	pdiMemcpy
pdiMemcpy:
	sltiu	$1, $6, 32
	bne	$1, $0, .Lshort
	addu	$2, $4, $0
	addiu	$10, $0, 4
	andi	$8, $4, 3
	andi	$9, $5, 3
	bne	$8, $9, .Lunaligned
	sub	$3, $10, $9
	beq	$9, $0, .Laligned_word
	addiu	$10, $0, 16
	sub	$6, $6, $3
	lwr	$12, 0($5)
	add	$5, $5, $3
	swr	$12, 0($4)
	add	$4, $4, $3
.Laligned_word:
	lw	$12, 0($5)
	andi	$9, $5, 12
	beq	$9, $0, .Laligned_16
	sub	$3, $10, $9
	sub	$6, $6, $3
	add	$7, $5, $3
.Laligned_4_loop:
	sw	$12, 0($4)
	lw	$12, 4($5)
	addi	$5, $5, 4
	bne	$7, $5, .Laligned_4_loop
	addi	$4, $4, 4
.Laligned_16:
	srl	$3, $6, 4
	beq	$3, $0, .Laligned_tail4
	sll	$3, $3, 4
	sub	$6, $6, $3
	add	$7, $5, $3
.Laligned_16_loop:
	lw	$9, 4($5)
	lw	$10, 8($5)
	lw	$11, 12($5)
	addu	$8, $12, $0
	lw	$12, 16($5)
	sw	$8, 0($4)
	sw	$9, 4($4)
	sw	$10, 8($4)
	sw	$11, 12($4)
	addi	$5, $5, 16
	bne	$7, $5, .Laligned_16_loop
	addi	$4, $4, 16
.Laligned_tail4:
	andi	$3, $6, 12
	beq	$3, $0, .Laligned_tail_bytes
	sub	$6, $6, $3
	add	$7, $5, $3
.Laligned_tail4_loop:
	sw	$12, 0($4)
	lw	$12, 4($5)
	addi	$5, $5, 4
	bne	$7, $5, .Laligned_tail4_loop
	addi	$4, $4, 4
.Laligned_tail_bytes:
	beq	$6, $0, .Ldone
	xori	$3, $6, 3
	sll	$3, $3, 3
	sllv	$12, $12, $3
	sll	$12, $12, 8
	add	$4, $4, $6
	jr	$31
	swl	$12, -1($4)
.Lunaligned:
	beq	$8, $0, .Lunaligned_dst_aligned
	sub	$3, $0, $8
	lwr	$12, 0($5)
	lwl	$12, 3($5)
	addi	$3, $3, 4
	add	$5, $5, $3
	sub	$6, $6, $3
	add	$7, $4, $3
.Lunaligned_head_loop:
	sb	$12, 0($4)
	addi	$4, $4, 1
	bne	$7, $4, .Lunaligned_head_loop
	srl	$12, $12, 8
.Lunaligned_dst_aligned:
	lwr	$12, 0($5)
	lwl	$12, 3($5)
	addi	$7, $5, 4
	andi	$3, $7, 12
	beq	$3, $0, .Lunaligned_16
	sub	$3, $0, $3
	addi	$3, $3, 16
	sub	$6, $6, $3
	add	$7, $5, $3
.Lunaligned_4_loop:
	sw	$12, 0($4)
	lwr	$12, 4($5)
	lwl	$12, 7($5)
	addi	$5, $5, 4
	bne	$7, $5, .Lunaligned_4_loop
	addi	$4, $4, 4
.Lunaligned_16:
	srl	$3, $6, 4
	beq	$3, $0, .Lunaligned_tail4
	sll	$3, $3, 4
	sub	$6, $6, $3
	add	$7, $5, $3
.Lunaligned_16_loop:
	lwr	$9, 4($5)
	lwl	$9, 7($5)
	lwr	$10, 8($5)
	lwl	$10, 11($5)
	lwr	$11, 12($5)
	lwl	$11, 15($5)
	addu	$8, $12, $0
	lwr	$12, 16($5)
	lwl	$12, 19($5)
	sw	$8, 0($4)
	sw	$9, 4($4)
	sw	$10, 8($4)
	sw	$11, 12($4)
	addi	$5, $5, 16
	bne	$7, $5, .Lunaligned_16_loop
	addi	$4, $4, 16
.Lunaligned_tail4:
	andi	$3, $6, 12
	beq	$3, $0, .Lunaligned_tail_bytes
	sub	$6, $6, $3
	add	$7, $5, $3
.Lunaligned_tail4_loop:
	sw	$12, 0($4)
	lwr	$12, 4($5)
	lwl	$12, 7($5)
	addi	$5, $5, 4
	bne	$7, $5, .Lunaligned_tail4_loop
	addi	$4, $4, 4
.Lunaligned_tail_bytes:
	beq	$6, $0, .Ldone
	xori	$3, $6, 3
	sll	$3, $3, 3
	sllv	$12, $12, $3
	sll	$12, $12, 8
	add	$4, $4, $6
	jr	$31
	swl	$12, -1($4)
.Lshort:
	beq	$6, $0, .Ldone
	andi	$3, $6, 0xfffc
	lwr	$12, 0($5)
	lwl	$12, 3($5)
	beq	$3, $0, .Lshort_tail
	sub	$6, $6, $3
	add	$7, $5, $3
.Lshort_4_loop:
	swr	$12, 0($4)
	swl	$12, 3($4)
	lwr	$12, 4($5)
	lwl	$12, 7($5)
	addi	$5, $5, 4
	bne	$7, $5, .Lshort_4_loop
	addi	$4, $4, 4
.Lshort_tail:
	lui	$7, %hi(.Ldone)
	addiu	$7, $7, %lo(.Ldone)
	sll	$1, $6, 2
	sub	$7, $7, $1
	srl	$9, $12, 8
	jr	$7
	srl	$10, $12, 16
	sb	$10, 2($4)
	sb	$9, 1($4)
	sb	$12, 0($4)
.Ldone:
	jr	$31
	nop
	.end	pdiMemcpy
