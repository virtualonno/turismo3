.text
.set noreorder
.globl measureTextGlyph__Fi
measureTextGlyph__Fi:
addiu $sp, $sp, -64
lui $v0, %hi(textState)
sd $s2, 32($sp)
daddu $t6, $a0, $zero
sd $s0, 0($sp)
lui $s2, 0x7000
ori $s2, $s2, 0x3000
sd $ra, 48($sp)
addiu $s0, $v0, %lo(textState)
sq $s1, 16($sp)
lw $s1, 120($s0)
beq $s1, $zero, .Lreload_ra
addiu $v0, $zero, -1
slti $v0, $t6, 128
bnel $v0, $zero, .Lscale_height
lbu $v0, 35($s2)
sra $a0, $t6, 0x8
andi $v0, $a0, 0xff
slti $v0, $v0, 161
bne $v0, $zero, .Llookup_glyph
andi $a1, $t6, 0xff
jal advanceTextSpace
andi $a0, $t6, 0x7f7f
beq $zero, $zero, .Lepilogue
ld $ra, 48($sp)
.Llookup_glyph:
jal lookupGlyph__FUii
andi $a0, $a0, 0x7f
daddu $t6, $v0, $zero
lbu $v0, 35($s2)
.Lscale_height:
lwc1 $f5, 164($s0)
beq $v0, $zero, .Lcheck_control
lwc1 $f4, 168($s0)
lui $at, 0x3f00
mtc1 $at, $f0
mul.s $f4, $f4, $f0
.Lcheck_control:
addiu $v0, $zero, 10
beq $t6, $v0, .Lnewline
addiu $v0, $zero, 13
beql $t6, $v0, .Lcarriage_return
lwc1 $f1, 152($s0)
lhu $a2, 8($s1)
slt $v0, $t6, $a2
bne $v0, $zero, .Lglyph_missing
addiu $v1, $zero, -1
lhu $v0, 10($s1)
slt $v0, $v0, $t6
beq $v0, $zero, .Lmeasure_glyph
subu $v0, $t6, $a2
beq $zero, $zero, .Lreset_prev_glyph
daddu $v0, $zero, $zero
.Lnewline:
lwc1 $f1, 152($s0)
lwc1 $f0, 188($s0)
max.s $f1, $f1, $f0
lwc1 $f2, 172($s0)
addiu $v1, $zero, -1
swc1 $f1, 152($s0)
swc1 $f2, 188($s0)
lwc1 $f3, 160($s0)
lbu $v0, 13($s1)
lwc1 $f1, 192($s0)
mtc1 $v0, $f0
cvt.s.w $f0, $f0
sw $v1, 128($s0)
mul.s $f0, $f0, $f4
add.s $f0, $f0, $f3
add.s $f1, $f1, $f0
beq $zero, $zero, .Lreturn_ok
swc1 $f1, 192($s0)
.Lcarriage_return:
lwc1 $f0, 188($s0)
max.s $f1, $f1, $f0
lwc1 $f2, 172($s0)
addiu $v0, $zero, -1
sw $v0, 128($s0)
swc1 $f1, 152($s0)
beq $zero, $zero, .Lreturn_ok
swc1 $f2, 188($s0)
.Lglyph_missing:
daddu $v0, $zero, $zero
.Lreset_prev_glyph:
beq $zero, $zero, .Lreload_ra
sw $v1, 128($s0)
.Lmeasure_glyph:
lw $a0, 4($s1)
sll $v0, $v0, 0x4
lw $a1, 128($s0)
addu $v1, $a0, $v0
bltz $a1, .Lfirst_glyph
daddu $a3, $zero, $zero
subu $v0, $a1, $a2
lbu $t3, 15($s1)
sll $v0, $v0, 0x4
por $s1, $zero, $zero
addu $v0, $a0, $v0
lw $t0, 8($v1)
lw $a3, 12($v0)
por $t7, $zero, $zero
addiu $t7, $zero, 128
ldl $t5, 7($t0)
ldr $t5, 0($t0)
pnor $t1, $s1, $s1
ldl $t4, 15($t0)
ldr $t4, 8($t0)
psrlh $t1, $t1, 0x9
ldl $t2, 7($a3)
ldr $t2, 0($a3)
ppacb $t9, $t1, $t1
ldl $a2, 15($a3)
ldr $a2, 8($a3)
blez $t3, .Lno_kern_rows
lbu $t8, 4($v1)
lwc1 $f3, 188($s0)
lbu $a0, 0($v1)
lwc1 $f2, 156($s0)
addiu $v0, $zero, 16
nop
.Lkern_strip_loop:
addiu $v1, $zero, -1
subu $v0, $v0, $t3
addiu $a3, $a3, 16
slt $v1, $v1, $v0
addiu $t3, $t3, -16
movz $v0, $zero, $v1
mtsab $v0, 0x0
addiu $t0, $t0, 16
qfsrv $v1, $t9, $s1
pcpyld $a1, $t4, $t5
pcpyld $v0, $a2, $t2
ldl $t5, 7($t0)
ldr $t5, 0($t0)
paddsb $v0, $v0, $a1
paddsb $v0, $v0, $v1
ldl $t4, 15($t0)
ldr $t4, 8($t0)
psrlh $a1, $v0, 0x8
pand $v0, $v0, $t1
ldl $t2, 7($a3)
ldr $t2, 0($a3)
pminh $v0, $v0, $a1
prevh $a1, $v0
ldl $a2, 15($a3)
ldr $a2, 8($a3)
pminh $v0, $v0, $a1
pcpyud $a1, $v0, $v0
pminh $v0, $v0, $a1
psrlw $a1, $v0, 0x10
pminh $v0, $v0, $a1
pminh $t7, $t7, $v0
bgtz $t3, .Lkern_strip_loop
addiu $v0, $zero, 16
beq $zero, $zero, .Lapply_kern
nop
.Lno_kern_rows:
lwc1 $f3, 188($s0)
lbu $a0, 0($v1)
lwc1 $f2, 156($s0)
.Lapply_kern:
andi $a3, $t7, 0x7f
beq $zero, $zero, .Ladvance_cursor
sll $v0, $a0, 0x18
.Lfirst_glyph:
lbu $t8, 4($v1)
lwc1 $f3, 188($s0)
lbu $a0, 0($v1)
lwc1 $f2, 156($s0)
sll $v0, $a0, 0x18
.Ladvance_cursor:
mtc1 $t8, $f1
cvt.s.w $f1, $f1
sra $v0, $v0, 0x18
sw $t6, 128($s0)
subu $v0, $v0, $a3
mtc1 $v0, $f0
cvt.s.w $f0, $f0
mul.s $f1, $f1, $f5
mul.s $f0, $f0, $f5
add.s $f0, $f3, $f0
add.s $f0, $f0, $f1
add.s $f0, $f0, $f2
swc1 $f0, 188($s0)
.Lreturn_ok:
daddu $v0, $zero, $zero
.Lreload_ra:
ld $ra, 48($sp)
.Lepilogue:
ld $s2, 32($sp)
lq $s1, 16($sp)
ld $s0, 0($sp)
jr $ra
addiu $sp, $sp, 64
.size measureTextGlyph__Fi, .-measureTextGlyph__Fi