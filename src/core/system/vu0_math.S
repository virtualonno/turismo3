/* VU0 math and random helpers written by hand in assembly: coprocessor moves
   sit in branch delay slots, where the compiler never puts them, vu0Random's
   body differs by region, and vu0RandomSeed runs on into seedMenuRandom. */

#include <regdef.h>
#include "gt3/edition.h"

	.rdata
	.align 3
	/* The octant is 4 for a negative y, 2 for a negative x and 1 when y is the
	   longer side. */
$Loctant_signs:
	.float 1.0, -1.0, -1.0, 1.0, -1.0, 1.0, 1.0, -1.0
$Loctant_angles:
	.float 0.0, 1.57079632679, 3.14159265359, 1.57079632679
	.float 0.0, -1.57079632679, -3.14159265359, -1.57079632679

	.text
	.align 3

	/* float cameraAtan2(float y, float x)
	   Hands the shorter side over the longer one to a VU0 microprogram, then
	   moves the result to the octant the arguments came from. */
	.globl cameraAtan2
	.ent cameraAtan2
cameraAtan2:
	mtc1 zero, $f0
	c.eq.s $f12, $f0
	.set noreorder
	nop
	bc1f $Lnonzero_y
	move a0, zero
	c.le.s $f0, $f13
	bc1t $Lreturn
	nop
	.set reorder
	li.s $f0, 3.14159265359
	.set noreorder
	jr ra
	nop
$Lnonzero_y:
	c.eq.s $f13, $f0
	nop
	bc1f $Lnonzero_x
	mov.s $f2, $f13
	c.le.s $f0, $f12
	.set reorder
	li.s $f0, 1.57079632679
	.set noreorder
	bc1t $Lreturn
	nop
	.set reorder
	li.s $f0, -1.57079632679
	.set noreorder
	jr ra
	nop

	/* f2 = |x|, f1 = |y| */
$Lnonzero_x:
	c.lt.s $f2, $f0
	nop
	bc1tl $Lx_positive
	neg.s $f2, $f2
$Lx_positive:
	mov.s $f1, $f12
	c.lt.s $f1, $f0
	nop
	bc1tl $Ly_positive
	neg.s $f1, $f1
$Ly_positive:
	c.le.s $f1, $f2
	bc1f $Ly_longer
	nop
	mfc1 v0, $f2
	qmtc2.ni v0, $vf1
	mfc1 v1, $f1
	b $Ldivide
	qmtc2.ni v1, $vf2
$Ly_longer:
	mfc1 v0, $f1
	qmtc2.ni v0, $vf1
	mfc1 v1, $f2
	qmtc2.ni v1, $vf2
$Ldivide:
	vnop
	vnop
	vcallms 0x2d0

	mtc1 zero, $f3
	c.lt.s $f12, $f3
	nop
	bc1tl $Ltest_x
	li a0, 4
$Ltest_x:
	c.lt.s $f13, $f3
	nop
	bc1tl $Ltest_longer
	ori a0, a0, 2
$Ltest_longer:
	c.lt.s $f2, $f1
	nop
	bc1tl $Llook_up
	ori a0, a0, 1
$Llook_up:
	lui v0, %hi($Loctant_signs)
	sll a0, a0, 2
	addiu v0, v0, %lo($Loctant_signs)
	lui v1, %hi($Loctant_angles)
	addu v0, a0, v0
	addiu v1, v1, %lo($Loctant_angles)
	lwc1 $f0, 0(v0)
	addu a0, a0, v1
	c.le.s $f3, $f0
	li.s $f1, -1.0
	bc1f $Lsigned
	lwc1 $f2, 0(a0)
	li.s $f1, 1.0
$Lsigned:
	qmfc2.i v0, $vf4
	mtc1 v0, $f0
	c.lt.s $f1, $f3
	nop
	bc1tl $Lrotate
	neg.s $f0, $f0
$Lrotate:
	add.s $f0, $f0, $f2
$Lreturn:
	jr ra
	nop
	.end cameraAtan2

	/* float vu0Random()
	   Steps the R register, which reads back as a float in [1, 2), and returns
	   it less one. */
	.globl vu0Random
	.ent vu0Random
vu0Random:
#if GT3_VU0_RANDOM_ARG_HANDOVER
	/* Hands over an argument, as vu0RandomSeed does. The step replaces it. */
	mfc1 t0, $f12
	qmtc2.i t0, $vf1
#endif
	vrnext.x $vf1, R
	qmfc2.ni t0, $vf1
	mtc1 t0, $f0
	li.s $f1, 1.0
	jr ra
	sub.s $f0, $f0, $f1
	.end vu0Random

	/* void vu0RandomSeed(float seed)
	   Has no return of its own: it runs on into seedMenuRandom, an empty routine
	   that the image places right after it. */
	.globl vu0RandomSeed
	.ent vu0RandomSeed
vu0RandomSeed:
	mfc1 t0, $f12
	qmtc2.i t0, $vf1
	vrinit R, $vf1x
	nop
	.end vu0RandomSeed
