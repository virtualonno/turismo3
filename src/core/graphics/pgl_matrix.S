/* Handwritten EE/VU0 matrix code: the retail ABI keeps the current matrix in
   $vf28..$vf31, saves $ra with sq, and calls VU0 macro-mode programs with
   vcallms. Those scheduling and register facts, including cross-routine
   fallthrough, are why this remains assembly rather than compiler-generated C. */

#include <regdef.h>

	/* Byte addresses of the VU0 microprograms the module starts. */
	.equ MULTIPLY_PROGRAM, 0x0
	.equ PREMULTIPLY_PROGRAM, 0x90
	.equ SIN_COS_PROGRAM, 0x1d0
	.equ SCRATCHPAD_BASE, 0x70003000
	.equ SCRATCHPAD_DIRTY, 0
	.equ MATRIX_SCALE_X, 2848
	.equ MATRIX_SCALE_Y, 2852
	.equ MATRIX_SCALE_Z, 2856

	.text
	.set noreorder
	.set noat

	/* pglSinCosVector(float degrees) */
	/* Leaves the sine and cosine of the angle in vf1.x and vf1.y. The EE brings the */
	/* angle and its complement within half a turn of zero, folding the sign, and a */
	/* VU0 microprogram evaluates both series at once. f0 is 90, then pi; f1 is */
	/* 1/180 and f8 is pi/180. */
	.globl pglSinCosVector
	.ent pglSinCosVector
pglSinCosVector:
	lui t0, 0x42b4
	ori t0, t0, 0x0
	lui t1, 0x3bb6
	mtc1 t0, $f0
	ori t1, t1, 0xb61
	lui v0, 0x3c8e
	sub.s $f13, $f12, $f0
	mtc1 t1, $f1
	lui t0, 0x4049
	ori v0, v0, 0xfa35
	ori t0, t0, 0xfdb
	mtc1 v0, $f8
	mul.s $f2, $f12, $f1
	mfc1 v0, $f12
	mul.s $f3, $f13, $f1
	mfc1 v1, $f13
	sub.s $f12, $f0, $f12
	sra v0, v0, 0x1f
	sub.s $f13, $f0, $f13
	sra v1, v1, 0x1f
	cvt.w.s $f2, $f2
	and a0, v0, t0
	cvt.w.s $f3, $f3
	and a1, v1, t0
	mul.s $f12, $f12, $f8
	mtc1 a0, $f6
	mul.s $f13, $f13, $f8
	mtc1 a1, $f7
	cvt.s.w $f4, $f2
	mfc1 a0, $f2
	cvt.s.w $f5, $f3
	mfc1 a1, $f3
	sub.s $f12, $f12, $f6
	mtc1 t0, $f0
	sub.s $f13, $f13, $f7
	lui t0, 0x3f80
	mul.s $f4, $f4, $f0
	add a0, a0, v0
	mul.s $f5, $f5, $f0
	add a1, a1, v1
	andi a0, a0, 0x1
	andi a1, a1, 0x1
	sll a0, a0, 0x1f
	sll a1, a1, 0x1f
	add.s $f12, $f12, $f4
	or a0, a0, t0
	add.s $f13, $f13, $f5
	or a1, a1, t0
	mtc1 a0, $f2
	mtc1 a1, $f3
	mul.s $f12, $f12, $f2
	mul.s $f13, $f13, $f3
	mfc1 t0, $f12
	mfc1 t1, $f13
	pextlw t0, t0, t1
	qmtc2.i t0, $vf1
	vcallms SIN_COS_PROGRAM
	jr ra
	nop
	.end pglSinCosVector

	/* The current matrix is vf28-vf31. Every change sets the dirty flag that opens the */
	/* scratchpad state at 0x70003000. */
	.globl pglLoadIdentity
	.ent pglLoadIdentity
pglLoadIdentity:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	vsub.xyzw $vf29, $vf0, $vf0
	vsub.xyzw $vf28, $vf0, $vf0
	vmove.xyzw $vf31, $vf0
	vmr32.xyzw $vf30, $vf0
	vaddw.y $vf29, $vf0, $vf0w
	vaddw.x $vf28, $vf0, $vf0w
	addiu v1, zero, 1
	jr ra
	sb v1, SCRATCHPAD_DIRTY(v0)
	.end pglLoadIdentity

	.globl pglClearRotation
	.ent pglClearRotation
pglClearRotation:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	vsub.xyz $vf29, $vf0, $vf0
	vsub.xyz $vf28, $vf0, $vf0
	vmr32.xyz $vf30, $vf0
	vaddw.y $vf29, $vf29, $vf0w
	vaddw.x $vf28, $vf28, $vf0w
	addiu v1, zero, 1
	jr ra
	sb v1, SCRATCHPAD_DIRTY(v0)
	.end pglClearRotation

	/* Keeps the rotation and scale. */
	.globl pglClearTranslation
	.ent pglClearTranslation
pglClearTranslation:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	vsub.xyz $vf31, $vf0, $vf0
	addiu v1, zero, 1
	jr ra
	sb v1, SCRATCHPAD_DIRTY(v0)
	.end pglClearTranslation

	/* pglLoadMatrix(const float *matrix) */
	/* A matrix off a quadword boundary comes in by unaligned doubleword pairs. */
	.globl pglLoadMatrix
	.ent pglLoadMatrix
pglLoadMatrix:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	sb v1, SCRATCHPAD_DIRTY(v0)
	andi t0, a0, 0xf
	bne t0, zero, .LloadUnaligned
	vnop
	lqc2 $vf28, 0(a0)
	lqc2 $vf29, 16(a0)
	lqc2 $vf30, 32(a0)
	lqc2 $vf31, 48(a0)
	jr ra
	nop
.LloadUnaligned:
	ldl t0, 7(a0)
	ldr t0, 0(a0)
	ldl t1, 15(a0)
	ldr t1, 8(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf28
	ldl t0, 23(a0)
	ldr t0, 16(a0)
	ldl t1, 31(a0)
	ldr t1, 24(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf29
	ldl t0, 39(a0)
	ldr t0, 32(a0)
	ldl t1, 47(a0)
	ldr t1, 40(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf30
	ldl t0, 55(a0)
	ldr t0, 48(a0)
	ldl t1, 63(a0)
	ldr t1, 56(a0)
	pcpyld t0, t1, t0
	jr ra
	qmtc2.ni t0, $vf31
	.end pglLoadMatrix

	.globl pglStoreMatrix
	.ent pglStoreMatrix
pglStoreMatrix:
	andi t0, a0, 0xf
	bne t0, zero, .LstoreUnaligned
	vnop
	sqc2 $vf28, 0(a0)
	sqc2 $vf29, 16(a0)
	sqc2 $vf30, 32(a0)
	jr ra
	sqc2 $vf31, 48(a0)
.LstoreUnaligned:
	qmfc2.i t1, $vf28
	sdl t1, 7(a0)
	sdr t1, 0(a0)
	pcpyud t1, t1, t1
	sdl t1, 15(a0)
	sdr t1, 8(a0)
	qmfc2.ni t1, $vf29
	sdl t1, 23(a0)
	sdr t1, 16(a0)
	pcpyud t1, t1, t1
	sdl t1, 31(a0)
	sdr t1, 24(a0)
	qmfc2.ni t1, $vf30
	sdl t1, 39(a0)
	sdr t1, 32(a0)
	pcpyud t1, t1, t1
	sdl t1, 47(a0)
	sdr t1, 40(a0)
	qmfc2.ni t1, $vf31
	sdl t1, 55(a0)
	sdr t1, 48(a0)
	pcpyud t1, t1, t1
	sdl t1, 63(a0)
	sdr t1, 56(a0)
	jr ra
	nop
	.end pglStoreMatrix

	/* pglRotate(float degrees, float x, float y, float z) */
	/* Builds the rotation about any axis: the squared terms in vf7-vf9, the cross */
	/* terms in vf10-vf12, weighed by the cosine in vf6.y and its complement in vf6.w. */
	.globl pglRotate
	.ent pglRotate
pglRotate:
	addiu sp, sp, -32
	sq ra, 0(sp)
	swc1 $f13, 16(sp)
	swc1 $f14, 20(sp)
	swc1 $f15, 24(sp)
	jal pglSinCosVector
	sw zero, 28(sp)
	lq ra, 0(sp)
	vnop
	lqc2 $vf5, 16(sp)
	addiu sp, sp, 32
	vmul.xyzw $vf2, $vf5, $vf5
	vmulw.xyzw $vf6, $vf1, $vf0w
	vmulx.xyzw $vf7, $vf5, $vf5x
	vmulw.xyzw $vf4, $vf0, $vf0w
	vaddy.x $vf2, $vf2, $vf2y
	vsuby.w $vf6, $vf0, $vf6y
	vmuly.xyzw $vf8, $vf5, $vf5y
	vmr32.xyzw $vf3, $vf4
	vaddz.x $vf2, $vf2, $vf2z
	vmulz.xyzw $vf9, $vf5, $vf5z
	vrsqrt Q, $vf0w, $vf2x
	vsub.xyzw $vf10, $vf0, $vf0
	vsub.xyzw $vf11, $vf0, $vf0
	vsub.xyzw $vf12, $vf0, $vf0
	vmr32.xyzw $vf2, $vf3
	vaddz.y $vf10, $vf10, $vf5z
	vsubz.x $vf11, $vf11, $vf5z
	vaddy.x $vf12, $vf12, $vf5y
	vmr32.xyzw $vf1, $vf2
	vsuby.z $vf10, $vf10, $vf5y
	vaddx.z $vf11, $vf11, $vf5x
	vsubx.y $vf12, $vf12, $vf5x
	vwaitq
	vmulq.xw $vf6, $vf6, Q
	vmulq.xyzw $vf7, $vf7, Q
	vmulq.xyzw $vf8, $vf8, Q
	vmulq.xyzw $vf9, $vf9, Q
	vmulay.xyzw ACC, $vf1, $vf6y
	vmaddaw.xyzw ACC, $vf7, $vf6w
	vmaddx.xyz $vf1, $vf10, $vf6x
	vmulay.xyzw ACC, $vf2, $vf6y
	vmaddaw.xyzw ACC, $vf8, $vf6w
	vmaddx.xyz $vf2, $vf11, $vf6x
	vmulay.xyzw ACC, $vf3, $vf6y
	vmaddaw.xyzw ACC, $vf9, $vf6w
	j pglMultiplyCurrent
	vmaddx.xyz $vf3, $vf12, $vf6x
	.end pglRotate

	/* Replaces the current matrix with its product with vf1-vf4. */
	.globl pglMultiplyCurrent
	.ent pglMultiplyCurrent
pglMultiplyCurrent:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	vcallms MULTIPLY_PROGRAM
	jr ra
	sb v1, SCRATCHPAD_DIRTY(v0)
	.end pglMultiplyCurrent

	/* pglMultiplyMatrix(const float *matrix) */
	.globl pglMultiplyMatrix
	.ent pglMultiplyMatrix
pglMultiplyMatrix:
	andi t0, a0, 0xf
	bne t0, zero, .LmultiplyUnaligned
	vnop
	lqc2 $vf1, 0(a0)
	lqc2 $vf2, 16(a0)
	lqc2 $vf3, 32(a0)
	b pglMultiplyCurrent
	lqc2 $vf4, 48(a0)
.LmultiplyUnaligned:
	ldl t0, 7(a0)
	ldr t0, 0(a0)
	ldl t1, 15(a0)
	ldr t1, 8(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf1
	ldl t0, 23(a0)
	ldr t0, 16(a0)
	ldl t1, 31(a0)
	ldr t1, 24(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf2
	ldl t0, 39(a0)
	ldr t0, 32(a0)
	ldl t1, 47(a0)
	ldr t1, 40(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf3
	ldl t0, 55(a0)
	ldr t0, 48(a0)
	ldl t1, 63(a0)
	ldr t1, 56(a0)
	pcpyld t0, t1, t0
	b pglMultiplyCurrent
	qmtc2.ni t0, $vf4
	.end pglMultiplyMatrix

	/* The same product with the operands exchanged. */
	.globl pglPremultiplyCurrent
	.ent pglPremultiplyCurrent
pglPremultiplyCurrent:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	vcallms PREMULTIPLY_PROGRAM
	jr ra
	sb v1, SCRATCHPAD_DIRTY(v0)
	.end pglPremultiplyCurrent

	/* applyReflectionMatrix(const float *matrix) */
	.globl applyReflectionMatrix
	.ent applyReflectionMatrix
applyReflectionMatrix:
	andi t0, a0, 0xf
	bne t0, zero, .LpremultiplyUnaligned
	vnop
	lqc2 $vf1, 0(a0)
	lqc2 $vf2, 16(a0)
	lqc2 $vf3, 32(a0)
	b pglPremultiplyCurrent
	lqc2 $vf4, 48(a0)
.LpremultiplyUnaligned:
	ldl t0, 7(a0)
	ldr t0, 0(a0)
	ldl t1, 15(a0)
	ldr t1, 8(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf1
	ldl t0, 23(a0)
	ldr t0, 16(a0)
	ldl t1, 31(a0)
	ldr t1, 24(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf2
	ldl t0, 39(a0)
	ldr t0, 32(a0)
	ldl t1, 47(a0)
	ldr t1, 40(a0)
	pcpyld t0, t1, t0
	qmtc2.ni t0, $vf3
	ldl t0, 55(a0)
	ldr t0, 48(a0)
	ldl t1, 63(a0)
	ldr t1, 56(a0)
	pcpyld t0, t1, t0
	b pglPremultiplyCurrent
	qmtc2.ni t0, $vf4
	.end applyReflectionMatrix

	/* translateModel(float x, float y, float z) */
	.globl translateModel
	.ent translateModel
translateModel:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	sb v1, SCRATCHPAD_DIRTY(v0)
	mfc1 a0, $f12
	mfc1 a1, $f13
	mfc1 a2, $f14
	qmtc2.i a0, $vf1
	qmtc2.ni a1, $vf2
	qmtc2.ni a2, $vf3
	vmulax.xyzw ACC, $vf28, $vf1x
	vmaddax.xyzw ACC, $vf29, $vf2x
	vmaddax.xyzw ACC, $vf30, $vf3x
	jr ra
	vmaddw.xyzw $vf31, $vf31, $vf0w
	.end translateModel

	/* pglAspectRatio(float aspect) */
	/* Scales y by the inverse of the ratio, falling through with x and z at one. */
	.globl pglAspectRatio
	.ent pglAspectRatio
pglAspectRatio:
	nop
	lui v0, 0x3f80
	mtc1 v0, $f14
	div.s $f13, $f14, $f12
	mtc1 v0, $f12
	.end pglAspectRatio

	/* scaleModel(float x, float y, float z) */
	.globl scaleModel
	.ent scaleModel
scaleModel:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	sb v1, SCRATCHPAD_DIRTY(v0)
	mfc1 a0, $f12
	mfc1 a1, $f13
	mfc1 a2, $f14
	vnop
	qmtc2.ni a0, $vf1
	qmtc2.ni a1, $vf2
	qmtc2.ni a2, $vf3
	vmulx.xyzw $vf28, $vf28, $vf1x
	vmulx.xyzw $vf29, $vf29, $vf2x
	jr ra
	vmulx.xyzw $vf30, $vf30, $vf3x
	.end scaleModel

	/* pglSetScale(float x, float y, float z) */
	/* Records the scale that lighting has to undo in the normals. */
	.globl pglSetScale
	.ent pglSetScale
pglSetScale:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	sb v1, SCRATCHPAD_DIRTY(v0)
	swc1 $f12, MATRIX_SCALE_X(v0)
	swc1 $f13, MATRIX_SCALE_Y(v0)
	jr ra
	swc1 $f14, MATRIX_SCALE_Z(v0)
	.end pglSetScale

	/* pglRotateX(float degrees) */
	.globl pglRotateX
	.ent pglRotateX
pglRotateX:
	addiu sp, sp, -16
	sq ra, 0(sp)
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	jal pglSinCosVector
	sb v1, SCRATCHPAD_DIRTY(v0)
	lq ra, 0(sp)
	addiu sp, sp, 16
	vsubx.x $vf2, $vf0, $vf1x
	vmulay.xyzw ACC, $vf29, $vf1y
	vmaddx.xyzw $vf3, $vf30, $vf1x
	vmulay.xyzw ACC, $vf30, $vf1y
	vmaddx.xyzw $vf30, $vf29, $vf2x
	jr ra
	vmulw.xyzw $vf29, $vf3, $vf0w
	.end pglRotateX

	/* gt2k_menu::setCameraParamFloat(float degrees), the rotation about y */
	.globl setCameraParamFloat__9gt2k_menuf
	.ent setCameraParamFloat__9gt2k_menuf
setCameraParamFloat__9gt2k_menuf:
	addiu sp, sp, -16
	sq ra, 0(sp)
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	jal pglSinCosVector
	sb v1, SCRATCHPAD_DIRTY(v0)
	lq ra, 0(sp)
	addiu sp, sp, 16
	vsubx.x $vf2, $vf0, $vf1x
	vmulax.xyzw ACC, $vf28, $vf1x
	vmaddy.xyzw $vf3, $vf30, $vf1y
	vmulay.xyzw ACC, $vf28, $vf1y
	vmaddx.xyzw $vf28, $vf30, $vf2x
	jr ra
	vmulw.xyzw $vf30, $vf3, $vf0w
	.end setCameraParamFloat__9gt2k_menuf

	/* pglRotateZ(float degrees) */
	.globl pglRotateZ
	.ent pglRotateZ
pglRotateZ:
	addiu sp, sp, -16
	sq ra, 0(sp)
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	jal pglSinCosVector
	sb v1, SCRATCHPAD_DIRTY(v0)
	lq ra, 0(sp)
	addiu sp, sp, 16
	vsubx.x $vf2, $vf0, $vf1x
	vmulay.xyzw ACC, $vf28, $vf1y
	vmaddx.xyzw $vf3, $vf29, $vf1x
	vmulay.xyzw ACC, $vf29, $vf1y
	vmaddx.xyzw $vf29, $vf28, $vf2x
	jr ra
	vmulw.xyzw $vf28, $vf3, $vf0w
	.end pglRotateZ

	/* Exchanges the rows and columns of the current matrix. */
	.globl pglTransposeMatrix
	.ent pglTransposeMatrix
pglTransposeMatrix:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	sb v1, SCRATCHPAD_DIRTY(v0)
	vnop
	qmfc2.ni t0, $vf28
	qmfc2.ni t1, $vf29
	qmfc2.ni t2, $vf30
	qmfc2.ni t3, $vf31
	pextlw a0, t1, t0
	pextuw a1, t1, t0
	pextlw a2, t3, t2
	pextuw a3, t3, t2
	pcpyld t0, a2, a0
	pcpyud t1, a0, a2
	pcpyld t2, a3, a1
	pcpyud t3, a1, a3
	qmtc2.ni t0, $vf28
	qmtc2.ni t1, $vf29
	qmtc2.ni t2, $vf30
	jr ra
	qmtc2.ni t3, $vf31
	.end pglTransposeMatrix

	/* Inverts a rotation and translation: transposes the one and turns the other back. */
	.globl pglInvertRigidMatrix
	.ent pglInvertRigidMatrix
pglInvertRigidMatrix:
	lui v0, %hi(SCRATCHPAD_BASE)
	ori v0, v0, %lo(SCRATCHPAD_BASE)
	addiu v1, zero, 1
	sb v1, SCRATCHPAD_DIRTY(v0)
	vsub.xyz $vf31, $vf0, $vf31
	qmfc2.ni t0, $vf28
	qmfc2.ni t1, $vf29
	qmfc2.ni t2, $vf30
	pextlw a0, t1, t0
	pextuw a1, t1, t0
	pextlw a2, zero, t2
	pextuw a3, zero, t2
	pcpyld t0, a2, a0
	pcpyud t1, a0, a2
	pcpyld t2, a3, a1
	qmtc2.ni t0, $vf28
	qmtc2.ni t1, $vf29
	qmtc2.ni t2, $vf30
	vmulax.xyz ACC, $vf28, $vf31x
	vmadday.xyz ACC, $vf29, $vf31y
	jr ra
	vmaddz.xyz $vf31, $vf30, $vf31z
	.end pglInvertRigidMatrix

	/* The entry below comes here for a point off a quadword boundary. */
	.globl projectUnalignedParticle
	.ent projectUnalignedParticle
projectUnalignedParticle:
	ldr t0, 0(a1)
	ldl t0, 7(a1)
	ldr t1, 8(a1)
	ldl t1, 15(a1)
	pcpyld t0, t1, t0
	b .Lproject
	qmtc2.ni t0, $vf1
	.end projectUnalignedParticle

	/* projectParticle(float *out, const float *point) */
	/* Transforms one point by the current matrix; neither end need be aligned. */
	.globl projectParticle
	.ent projectParticle
projectParticle:
	andi v0, a1, 0xf
	bne v0, zero, projectUnalignedParticle
	vnop
	lqc2 $vf1, 0(a1)
.Lproject:
	vmulax.xyzw ACC, $vf28, $vf1x
	vmadday.xyzw ACC, $vf29, $vf1y
	vmaddaz.xyzw ACC, $vf30, $vf1z
	vmaddw.xyzw $vf1, $vf31, $vf1w
	andi v0, a0, 0xf
	bnel v0, zero, .LprojectUnaligned
	qmfc2.ni t0, $vf1
	jr ra
	sqc2 $vf1, 0(a0)
.LprojectUnaligned:
	sdr t0, 0(a0)
	sdl t0, 7(a0)
	pcpyud t0, t0, t0
	sdr t0, 8(a0)
	jr ra
	sdl t0, 15(a0)
	.end projectParticle
