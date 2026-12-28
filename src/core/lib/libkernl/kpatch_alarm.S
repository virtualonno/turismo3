/*
 * PlayStation 2 EE libkernl Timer 3 Alarm Kernel Patch
 *
 * Emits two independently addressed R5900 images into .data that kInitPatch
 * copies into kernel memory via _kCopy:
 *
 *   1. kernelPatchImage / k_patch_area_80076000 (1,856 bytes -> 0x80076000):
 *      Self-contained 64-slot sorted Timer 3 (H-blank) alarm scheduler and
 *      kernel <-> user ERET bridge, followed in kernel .bss (0x80076740..0x80076c53)
 *      by alarm_table[64] (64 x 20-byte entries) and saved kernel $ra/$sp.
 *
 *      - 0x80076000  kpatch_get_entry          Syscall 0x5b: handler lookup
 *      - 0x80076038  kpatch_wrap_time          Unfold 16-bit T3_COUNT wraparound
 *      - 0x80076058  kpatch_find_and_make_slot Sorted insertion in alarm_table
 *      - 0x80076160  kpatch_set_alarm_impl     Allocate ID, insert, arm T3_COMP
 *      - 0x800762a0  kpatch_release_alarm      Cancel alarm with T3/INTC race check
 *      - 0x80076440  kpatch_set_alarm          SetAlarm / iSetAlarm entry
 *      - 0x80076460  kpatch_arm_t3_compare     Program T3_COMP and arm T3_MODE IRQ
 *      - 0x80076488  kpatch_t3_intc_handler    Vector 0x12c: Timer 3 IRQ dispatcher
 *      - 0x80076680  kpatch_call_user_alarm    Save kernel $ra/$sp, ERET to user
 *      - 0x800766c0  kpatch_return_from_alarm  Syscall 0x08 (-8): restore kernel
 *      - 0x80076700  kpatch_alarm_count        Active alarm count (0..64)
 *      - 0x80076708  kpatch_alarm_id_bitmap    64-bit allocated alarm ID bitmask
 *      - 0x80076710  kpatch_entry_table        6 x { syscall/vector, handler addr }
 *
 *   2. kernelPatchVector / k_patch_area_00082000 (32 bytes -> 0x00082000):
 *      User-mode callback trampoline invoked via ERET from kpatch_call_user_alarm.
 *      Sets user alarm stack 0x00081fc0, calls handler($a0=id, $a1=time, $a2=arg),
 *      and traps back into kernel mode via syscall -8 (RFU008).
 *
 * SDK 2.2.2 (Japan, !GT3_SDK_224) and SDK 2.2.4 (US/Europe, GT3_SDK_224) differ
 * only in the four alarm syscall numbers in kpatch_entry_table, supplied by
 * gt3/edition_manifest.h.
 */

#include <regdef.h>
#include "gt3/edition.h"
#include "gt3/edition_manifest.h"

#define KPATCH_VEC_T3_INTC      0x012c
#define KPATCH_SC_RETURN_ALARM  0x0008

/* COP0 registers used for kernel <-> user alarm callback transitions. */
#define C0_STATUS               $12
#define C0_EPC                  $14

/* Fixed kseg0 load base and derived low-half offsets (0x80076000..0x80076fff). */
#define KPATCH_BASE             0x80076000
#define KPATCH_HI               0x8007

/* Backward-resolved kseg0 address helper (emits zero ELF relocations). */
#define KPATCH_ADDR(sym)        (KPATCH_BASE + ((sym) - kpatch_alarm_start))

/* Forward-referenced layout offsets in the 0x80076000 resident patch image. */
#define KPATCH_ARM_T3_ADDR      0x80076460
#define KPATCH_CALL_USER_ADDR   0x80076680
#define KPATCH_ALARM_COUNT_LO   0x6700
#define KPATCH_ALARM_BITMAP_LO  0x6708
#define KPATCH_ENTRY_TABLE_LO   0x6710
#define KPATCH_ALARM_TABLE_LO   0x6740
#define KPATCH_SAVED_RA_LO      0x6c40
#define KPATCH_SAVED_SP_LO      0x6c50

/* EE Timer 3 (H-blank) MMIO registers (kseg1 uncached 0xb00018xx) and INTC_STAT. */
#define T3_REG_HI               0xb000
#define T3_COUNT_LO             0x1800
#define T3_MODE_LO              0x1810
#define T3_COMP_LO              0x1820

#define INTC_REG_HI             0x1000
#define INTC_STAT_LO            0xf000
#define INTC_STAT_TIM3_BIT      0x1000

/* T3_MODE bitfields: CLKS=3 (H-BLNK), CUE=0x80, CMPE=0x100, EQUF=0x400. */
#define T3_MODE_STOP_IRQ        0x0083	/* CLKS=3 | CUE=1 (disable CMPE) */
#define T3_MODE_CLEAR_STOP_IRQ  0x0483	/* CLKS=3 | CUE=1 | EQUF=1 (ack + disable CMPE) */
#define T3_MODE_ARM_IRQ         0x0583	/* CLKS=3 | CUE=1 | CMPE=1 | EQUF=1 (ack + arm) */

/* User-mode alarm trampoline address and user alarm stack just below it. */
#define ALARM_TRAMPOLINE_HI     0x0008
#define ALARM_TRAMPOLINE_LO     0x2000
#define ALARM_USER_STACK_HI     0x0008
#define ALARM_USER_STACK_LO     0x1fc0

/* Syscall -8 (RFU008 interrupt-context form): return from alarm callback to kernel. */
#define SC_RETURN_FROM_ALARM    -8

/* COP0 Status bitfields for kernel <-> user transitions. */
#define COP0_SR_USER_EXL        0x0012	/* KSU=User (0x10) | EXL=1 (0x02) */
#define COP0_SR_KERNEL_MASK     -28	/* ~0x1b: clear KSU (0x18), EXL (0x02), IE (0x01) */

/* Alarm queue constants. */
#define ALARM_MAX_ENTRIES       64
#define ALARM_ENTRY_SIZE        20
#define ALARM_ENTRY_TABLE_COUNT 6

	.section .data
	.set	noreorder
	.set	noat
	.set	nomacro

	.globl	kernelPatchImage
	.globl	k_patch_area_80076000
	.align	3
kernelPatchImage:
k_patch_area_80076000:
kpatch_alarm_start:

/* --------------------------------------------------------------------------
 * 0x80076000: void *kpatch_get_entry(int num)
 *
 * Installed at syscall 0x5b by kInitPatch. Searches kpatch_entry_table[0..5]
 * for syscall/vector number `num` (a0) and returns its kseg0 handler address,
 * or NULL if not found.
 * -------------------------------------------------------------------------- */
kpatch_get_entry:
	lui	v0, KPATCH_HI
	daddu	a1, zero, zero
	addiu	v1, v0, KPATCH_ENTRY_TABLE_LO
	nop
.Lget_entry_loop:
	lw	v0, 0(v1)
	bne	a0, v0, .Lget_entry_next
	addiu	a1, a1, 1
	jr	ra
	lw	v0, 4(v1)
.Lget_entry_next:
	sltiu	v0, a1, ALARM_ENTRY_TABLE_COUNT
	bne	v0, zero, .Lget_entry_loop
	addiu	v1, v1, 8
	jr	ra
	daddu	v0, zero, zero

/* --------------------------------------------------------------------------
 * 0x80076038: int kpatch_wrap_time(int base, int target)
 *
 * Unfolds a 16-bit T3_COUNT value `target` (a1) relative to `base` (a0):
 *   return (target < base) ? (target | 0x10000) : target;
 * -------------------------------------------------------------------------- */
kpatch_wrap_time:
	slt	a0, a1, a0
	beq	a0, zero, .Lwrap_no_carry
	lui	v0, 0x0001
	jr	ra
	or	v0, a1, v0
.Lwrap_no_carry:
	jr	ra
	daddu	v0, a1, zero
	nop

/* --------------------------------------------------------------------------
 * 0x80076058: int kpatch_find_and_make_slot(int now, int target)
 *
 * Finds the sorted insertion index in alarm_table[0..alarm_count-1] where
 * `target` (a1, unfolded relative to `now`) precedes an existing alarm's
 * unfolded target time, shifts trailing entries up by one 20-byte slot, and
 * returns the insertion index.
 * -------------------------------------------------------------------------- */
kpatch_find_and_make_slot:
	addiu	sp, sp, -128
	sd	s3, 48(sp)
	lui	s3, KPATCH_HI
	sd	s6, 96(sp)
	sd	s5, 80(sp)
	daddu	s6, a0, zero			/* s6 = now */
	sd	s0, 0(sp)
	daddu	s5, a1, zero			/* s5 = target */
	lw	v0, KPATCH_ALARM_COUNT_LO(s3)
	daddu	s0, zero, zero			/* s0 = i = 0 */
	sd	ra, 112(sp)
	sd	s4, 64(sp)
	sd	s2, 32(sp)
	blez	v0, .Lslot_done_s0
	sd	s1, 16(sp)
	lui	s4, KPATCH_HI
	addiu	s2, zero, ALARM_ENTRY_SIZE
	nop
.Lslot_scan_loop:
	addiu	s1, s4, KPATCH_ALARM_TABLE_LO
	mult	v0, s0, s2
	daddu	a0, s6, zero
	addu	v0, v0, s1
	jal	KPATCH_ADDR(kpatch_wrap_time)
	lhu	a1, 0(v0)			/* alarm_table[i].target */
	slt	v0, s5, v0
	beq	v0, zero, .Lslot_scan_next
	lw	v0, KPATCH_ALARM_COUNT_LO(s3)
	addiu	a0, v0, -1			/* j = alarm_count - 1 */
	slt	v1, a0, s0
	bne	v1, zero, .Lslot_done_s0
	mult	v0, a0, s2
	addu	v1, v0, s1			/* &alarm_table[j] */
.Lslot_shift_up_loop:
	ldl	a1, 7(v1)
	ldr	a1, 0(v1)
	ldl	a2, 15(v1)
	ldr	a2, 8(v1)
	lw	a3, 16(v1)
	sdl	a1, 27(v1)
	sdr	a1, 20(v1)
	sdl	a2, 35(v1)
	sdr	a2, 28(v1)
	sw	a3, 36(v1)
	addiu	a0, a0, -1
	addiu	v1, v1, -ALARM_ENTRY_SIZE
	slt	v0, a0, s0
	nop
	beq	v0, zero, .Lslot_shift_up_loop
	nop
	beq	zero, zero, .Lslot_epilogue
	daddu	v0, s0, zero
.Lslot_scan_next:
	addiu	s0, s0, 1
	slt	v0, s0, v0
	bne	v0, zero, .Lslot_scan_loop
	addiu	s2, zero, ALARM_ENTRY_SIZE
.Lslot_done_s0:
	daddu	v0, s0, zero
.Lslot_epilogue:
	ld	ra, 112(sp)
	ld	s6, 96(sp)
	ld	s5, 80(sp)
	ld	s4, 64(sp)
	ld	s3, 48(sp)
	ld	s2, 32(sp)
	ld	s1, 16(sp)
	ld	s0, 0(sp)
	jr	ra
	addiu	sp, sp, 128
	nop

/* --------------------------------------------------------------------------
 * 0x80076160: int kpatch_set_alarm_impl(u_short ticks, void *handler, void *arg)
 *
 * Allocates a free alarm ID (0..63) from kpatch_alarm_id_bitmap, inserts a
 * new AlarmEntry into the sorted alarm_table (capturing caller's gp),
 * re-arms Timer 3 compare for alarm_table[0].target, and returns the ID
 * (or -1 if all 64 slots are occupied).
 * -------------------------------------------------------------------------- */
kpatch_set_alarm_impl:
	addiu	sp, sp, -144
	lui	v0, T3_REG_HI
	sd	s7, 112(sp)
	ori	v0, v0, T3_COUNT_LO
	sd	s6, 96(sp)
	daddu	s7, a2, zero			/* s7 = arg */
	sd	s5, 80(sp)
	daddu	s6, a1, zero			/* s6 = handler */
	sd	s3, 48(sp)
	lui	s5, KPATCH_HI
	sd	ra, 128(sp)
	andi	s3, a0, 0xffff			/* s3 = ticks & 0xffff */
	sd	s2, 32(sp)
	sd	s1, 16(sp)
	sd	s0, 0(sp)
	sd	s4, 64(sp)
	lw	v1, KPATCH_ALARM_COUNT_LO(s5)
	lw	s4, 0(v0)			/* s4 = now = *T3_COUNT */
	slti	v1, v1, ALARM_MAX_ENTRIES
	bne	v1, zero, .Lset_alloc_id
	addu	s3, s3, s4			/* s3 = target = now + ticks */
	beq	zero, zero, .Lset_epilogue
	addiu	v0, zero, -1
.Lset_claim_bit:
	daddu	s2, v1, zero			/* s2 = id */
	dsllv	v0, v0, v1
	or	v0, a0, v0
	beq	zero, zero, .Lset_have_id
	sd	v0, KPATCH_ALARM_BITMAP_LO(a1)
.Lset_alloc_id:
	lui	a1, KPATCH_HI
	daddu	v1, zero, zero			/* bit index = 0 */
	ld	a0, KPATCH_ALARM_BITMAP_LO(a1)
	dsrlv	v0, a0, v1
.Lset_scan_bitmap:
	andi	v0, v0, 0x1
	beq	v0, zero, .Lset_claim_bit
	addiu	v0, zero, 1
	addiu	v1, v1, 1
	slti	v0, v1, ALARM_MAX_ENTRIES
	bne	v0, zero, .Lset_scan_bitmap
	dsrlv	v0, a0, v1
	addiu	s2, zero, -1
.Lset_have_id:
	bltz	s2, .Lset_epilogue
	daddu	v0, s2, zero
	daddu	s1, gp, zero			/* capture caller's gp */
	daddu	a1, s3, zero			/* target */
	jal	KPATCH_ADDR(kpatch_find_and_make_slot)
	daddu	a0, s4, zero			/* now */
	addiu	a0, zero, ALARM_ENTRY_SIZE
	lui	t0, KPATCH_HI
	mult	v0, v0, a0
	addiu	v1, t0, KPATCH_ALARM_TABLE_LO
	lw	a1, KPATCH_ALARM_COUNT_LO(s5)
	addiu	s0, v1, 4			/* &alarm_table[0].id */
	addiu	a1, a1, 1
	addu	a0, v0, v1
	addu	a3, v1, v0
	addu	s0, v0, s0			/* &alarm_table[idx].id */
	sh	s4, 2(a0)			/* .start   = (u_short)now */
	sh	s3, 0(a0)			/* .target  = (u_short)target */
	daddu	a2, a3, zero
	sw	s2, 0(s0)			/* .id      = id */
	daddu	v1, a2, zero
	sw	s1, 16(a3)			/* .gp      = caller_gp */
	lhu	a0, KPATCH_ALARM_TABLE_LO(t0)	/* alarm_table[0].target */
	sw	s6, 8(a2)			/* .handler = handler */
	sw	s7, 12(v1)			/* .arg     = arg */
	jal	KPATCH_ARM_T3_ADDR
	sw	a1, KPATCH_ALARM_COUNT_LO(s5)	/* ++alarm_count */
	lw	v0, 0(s0)			/* return alarm_table[idx].id */
.Lset_epilogue:
	ld	ra, 128(sp)
	ld	s7, 112(sp)
	ld	s6, 96(sp)
	ld	s5, 80(sp)
	ld	s4, 64(sp)
	ld	s3, 48(sp)
	ld	s2, 32(sp)
	ld	s1, 16(sp)
	ld	s0, 0(sp)
	jr	ra
	addiu	sp, sp, 144
	nop

/* --------------------------------------------------------------------------
 * 0x800762a0: int kpatch_release_alarm(int id)
 *
 * Installed at GT3_KPATCH_RELEASE_ALARM_SC / GT3_KPATCH_IRELEASE_ALARM_SC.
 * Cancels the active alarm matching `id` (a0) unless it has already matched
 * T3_COMP with INTC_STAT.TIM3 pending (in which case it returns -1 to avoid
 * racing with the pending interrupt). Returns elapsed H-blank ticks since
 * SetAlarm, or -1 if not found / already triggered.
 * -------------------------------------------------------------------------- */
kpatch_release_alarm:
	addiu	sp, sp, -48
	lui	t4, KPATCH_HI
	sd	s1, 16(sp)
	daddu	t5, a0, zero			/* t5 = id */
	lw	v0, KPATCH_ALARM_COUNT_LO(t4)
	daddu	s1, t4, zero
	sd	ra, 32(sp)
	addiu	a2, zero, -1			/* default return = -1 */
	blez	v0, .Lrel_sync_return
	sd	s0, 0(sp)
	blez	v0, .Lrel_sync_return
	daddu	t0, zero, zero			/* t0 = i = 0 */
	lui	t3, KPATCH_HI
	addiu	v1, zero, ALARM_ENTRY_SIZE
.Lrel_find_loop:
	addiu	a1, t3, KPATCH_ALARM_TABLE_LO
	mult	a0, t0, v1
	addu	v0, a1, a0
	lw	v1, 4(v0)			/* alarm_table[i].id */
	bne	t5, v1, .Lrel_find_next
	lw	v0, KPATCH_ALARM_COUNT_LO(t4)
	/* Found alarm at index t0: check T3_COMP / INTC_STAT.TIM3 race guard. */
	lui	v1, T3_REG_HI
	addu	a0, a0, a1
	ori	v1, v1, T3_COMP_LO
	lhu	a1, 0(a0)			/* alarm_table[i].target */
	lw	v0, 0(v1)			/* *T3_COMP */
	bne	a1, v0, .Lrel_remove
	addiu	v1, zero, ALARM_ENTRY_SIZE
	lui	v0, INTC_REG_HI
	ori	v0, v0, INTC_STAT_LO
	lw	v1, 0(v0)			/* *INTC_STAT */
	andi	v1, v1, INTC_STAT_TIM3_BIT
	bne	v1, zero, .Lrel_epilogue	/* already fired & pending -> return -1 */
	addiu	v0, zero, -1
	addiu	v1, zero, ALARM_ENTRY_SIZE
.Lrel_remove:
	lw	t1, KPATCH_ALARM_COUNT_LO(t4)
	mult	v1, t0, v1
	addiu	a0, t3, KPATCH_ALARM_TABLE_LO
	addiu	v0, t1, -1
	daddu	a3, t0, zero			/* j = i */
	slt	v0, t0, v0
	addu	v1, v1, a0
	beq	v0, zero, .Lrel_no_shift
	lhu	s0, 2(v1)			/* s0 = alarm_table[i].start */
	lui	t2, KPATCH_HI
.Lrel_shift_down_loop:
	addiu	v1, a3, 1
	addiu	a1, zero, ALARM_ENTRY_SIZE
	mult	v0, v1, a1
	mult	a0, a3, a1
	addiu	a2, t3, KPATCH_ALARM_TABLE_LO
	daddu	a3, v1, zero
	addu	a1, v0, a2			/* &alarm_table[j + 1] */
	addu	a0, a0, a2			/* &alarm_table[j] */
	addiu	v0, t1, -1
	ldl	v1, 7(a1)
	ldr	v1, 0(a1)
	ldl	a2, 15(a1)
	ldr	a2, 8(a1)
	lw	t6, 16(a1)
	sdl	v1, 7(a0)
	sdr	v1, 0(a0)
	sdl	a2, 15(a0)
	sdr	a2, 8(a0)
	slt	v0, a3, v0
	bne	v0, zero, .Lrel_shift_down_loop
	sw	t6, 16(a0)
	beq	zero, zero, .Lrel_update_state
	addiu	v0, zero, 1
.Lrel_no_shift:
	lui	t2, KPATCH_HI
	addiu	v0, zero, 1
.Lrel_update_state:
	lw	a0, KPATCH_ALARM_COUNT_LO(t4)
	ld	v1, KPATCH_ALARM_BITMAP_LO(t2)
	dsllv	v0, v0, t5
	nor	v0, zero, v0
	addiu	a0, a0, -1
	and	v1, v1, v0
	sw	a0, KPATCH_ALARM_COUNT_LO(t4)
	bne	t0, zero, .Lrel_check_empty
	sd	v1, KPATCH_ALARM_BITMAP_LO(t2)
	/* Removed head alarm (i == 0): re-arm T3_COMP with new head target. */
	jal	KPATCH_ARM_T3_ADDR
	lhu	a0, KPATCH_ALARM_TABLE_LO(t3)
.Lrel_check_empty:
	lw	v0, KPATCH_ALARM_COUNT_LO(s1)
	bne	v0, zero, .Lrel_elapsed
	addiu	v1, zero, T3_MODE_STOP_IRQ
	lui	v0, T3_REG_HI
	ori	v0, v0, T3_MODE_LO
	sw	v1, 0(v0)			/* *T3_MODE = 0x83 (disarm CMPE) */
.Lrel_elapsed:
	lui	v0, T3_REG_HI
	daddu	a0, s0, zero			/* start */
	ori	v0, v0, T3_COUNT_LO
	jal	KPATCH_ADDR(kpatch_wrap_time)
	lw	a1, 0(v0)			/* now = *T3_COUNT */
	beq	zero, zero, .Lrel_sync_return
	subu	a2, v0, s0			/* return wrap_time(start, now) - start */
.Lrel_find_next:
	addiu	t0, t0, 1
	slt	v0, t0, v0
	bne	v0, zero, .Lrel_find_loop
	addiu	v1, zero, ALARM_ENTRY_SIZE
.Lrel_sync_return:
	sync.l
	daddu	v0, a2, zero
.Lrel_epilogue:
	ld	ra, 32(sp)
	ld	s1, 16(sp)
	ld	s0, 0(sp)
	jr	ra
	addiu	sp, sp, 48

/* --------------------------------------------------------------------------
 * 0x80076440: int kpatch_set_alarm(u_short ticks, void *handler, void *arg)
 *
 * Installed at GT3_KPATCH_SET_ALARM_SC / GT3_KPATCH_ISET_ALARM_SC.
 * Masks `ticks` to 16 bits, delegates to kpatch_set_alarm_impl, and ensures
 * MMIO writes complete with sync.l before returning.
 * -------------------------------------------------------------------------- */
kpatch_set_alarm:
	addiu	sp, sp, -16
	sd	ra, 0(sp)
	jal	KPATCH_ADDR(kpatch_set_alarm_impl)
	andi	a0, a0, 0xffff
	sync.l
	ld	ra, 0(sp)
	jr	ra
	addiu	sp, sp, 16

/* --------------------------------------------------------------------------
 * 0x80076460: void kpatch_arm_t3_compare(u_short comp)
 *
 * Programs T3_COMP (a0), flushes write buffer (sync.l), and writes 0x0583
 * (CLKS=H-BLNK | CUE | CMPE | EQUF clear) to T3_MODE.
 * -------------------------------------------------------------------------- */
kpatch_arm_t3_compare:
	lui	v0, T3_REG_HI
	ori	v0, v0, T3_COMP_LO
	sw	a0, 0(v0)
	sync.l
	lui	v0, T3_REG_HI
	addiu	v1, zero, T3_MODE_ARM_IRQ
	ori	v0, v0, T3_MODE_LO
	jr	ra
	sw	v1, 0(v0)
	nop

/* --------------------------------------------------------------------------
 * 0x80076488: void kpatch_t3_intc_handler(void)
 *
 * Installed at kernel interrupt vector 0x12c (Timer 3 compare match).
 *   1. Pre-arms T3_COMP with the next distinct future alarm target (if any).
 *   2. Pops every alarm sharing the fired head target, restores its saved gp,
 *      frees its bitmap bit, and invokes its user-mode callback via
 *      kpatch_call_user_alarm -> 0x00082000 -> syscall -8 -> 0x800766c0.
 *   3. Re-arms T3_COMP if alarms remain (including any added inside callbacks),
 *      otherwise clears EQUF and disables CMPE (*T3_MODE = 0x0483), then
 *      executes sync.l + ei before returning.
 * -------------------------------------------------------------------------- */
kpatch_t3_intc_handler:
	addiu	sp, sp, -176
	daddu	t0, zero, zero
	sd	ra, 160(sp)
	sd	s7, 144(sp)
	sd	s6, 128(sp)
	sd	s5, 112(sp)
	sd	s4, 96(sp)
	sd	s3, 80(sp)
	sd	s2, 64(sp)
	sd	s1, 48(sp)
	sd	s0, 32(sp)
	lui	s1, KPATCH_HI
	lui	s2, KPATCH_HI
	nop
	/* Step 1: scan for first alarm with a different target and pre-arm T3. */
.Lt3_prearm_loop:
	lw	v0, KPATCH_ALARM_COUNT_LO(s1)
	slt	v0, t0, v0
	beq	v0, zero, .Lt3_dispatch_init
	addiu	v1, zero, ALARM_ENTRY_SIZE
	addiu	a0, s2, KPATCH_ALARM_TABLE_LO
	mult	v1, t0, v1
	lhu	a1, KPATCH_ALARM_TABLE_LO(s2)	/* alarm_table[0].target */
	addu	v1, v1, a0
	lhu	v0, 0(v1)			/* alarm_table[t0].target */
	beq	a1, v0, .Lt3_prearm_loop
	addiu	t0, t0, 1
	jal	KPATCH_ADDR(kpatch_arm_t3_compare)
	daddu	a0, v0, zero
.Lt3_dispatch_init:
	lui	v0, KPATCH_HI
	daddu	s6, s1, zero
	addiu	s4, v0, KPATCH_ALARM_TABLE_LO
	addiu	s3, zero, ALARM_ENTRY_SIZE
	lui	s5, KPATCH_HI
	beq	zero, zero, .Lt3_pop_head
	addiu	s7, zero, 1
.Lt3_check_same_target:
	lhu	v0, KPATCH_ALARM_TABLE_LO(s2)
	bne	v1, v0, .Lt3_post_dispatch
	lw	v0, KPATCH_ALARM_COUNT_LO(s1)
	/* Step 2: pop alarm_table[0] into local stack copy 0(sp)..16(sp). */
.Lt3_pop_head:
	lw	v0, KPATCH_ALARM_COUNT_LO(s6)
	daddu	t0, zero, zero
	addiu	a2, s2, KPATCH_ALARM_TABLE_LO
	ldl	v1, 7(a2)
	ldr	v1, 0(a2)
	ldl	a0, 15(a2)
	ldr	a0, 8(a2)
	lw	a1, 16(a2)
	sdl	v1, 7(sp)
	sdr	v1, 0(sp)
	sdl	a0, 15(sp)
	sdr	a0, 8(sp)
	sw	a1, 16(sp)
	addiu	v0, v0, -1
	blez	v0, .Lt3_no_shift
	sw	v0, KPATCH_ALARM_COUNT_LO(s6)
	lw	t1, KPATCH_ALARM_COUNT_LO(s1)
	lw	t2, 16(sp)			/* entry.gp */
	lw	a2, 4(sp)			/* entry.id */
	lhu	a3, 0(sp)			/* entry.target */
	nop
.Lt3_shift_down_loop:
	mult	v1, t0, s3
	addiu	v0, t0, 1
	daddu	t0, v0, zero
	addu	a1, v1, s4			/* &alarm_table[j] */
	mult	v1, v0, s3
	addu	a0, v1, s4			/* &alarm_table[j + 1] */
	ldl	t3, 7(a0)
	ldr	t3, 0(a0)
	ldl	t4, 15(a0)
	ldr	t4, 8(a0)
	lw	t5, 16(a0)
	sdl	t3, 7(a1)
	sdr	t3, 0(a1)
	sdl	t4, 15(a1)
	sdr	t4, 8(a1)
	slt	v1, t0, t1
	bne	v1, zero, .Lt3_shift_down_loop
	sw	t5, 16(a1)
	beq	zero, zero, .Lt3_invoke_callback
	nop
.Lt3_no_shift:
	lw	t2, 16(sp)			/* entry.gp */
	lw	a2, 4(sp)			/* entry.id */
	lhu	a3, 0(sp)			/* entry.target */
.Lt3_invoke_callback:
	daddu	s0, gp, zero			/* save kernel gp */
	daddu	gp, t2, zero			/* switch to caller's gp */
	ld	v1, KPATCH_ALARM_BITMAP_LO(s5)
	dsllv	v0, s7, a2
	nor	v0, zero, v0
	lui	a0, ALARM_TRAMPOLINE_HI
	and	v1, v1, v0
	lw	a1, 8(sp)			/* entry.handler */
	lw	t0, 12(sp)			/* entry.arg */
	ori	a0, a0, ALARM_TRAMPOLINE_LO	/* 0x00082000 trampoline */
	jal	KPATCH_CALL_USER_ADDR
	sd	v1, KPATCH_ALARM_BITMAP_LO(s5)	/* release alarm ID bit */
	daddu	gp, s0, zero			/* restore kernel gp */
	lw	v0, KPATCH_ALARM_COUNT_LO(s1)
	bgtz	v0, .Lt3_check_same_target
	lhu	v1, 0(sp)			/* fired target */
	/* Step 3: re-arm T3 for remaining alarms, or clear EQUF & disarm CMPE. */
	lw	v0, KPATCH_ALARM_COUNT_LO(s1)
.Lt3_post_dispatch:
	blez	v0, .Lt3_disarm_t3
	addiu	v1, zero, T3_MODE_CLEAR_STOP_IRQ
	jal	KPATCH_ADDR(kpatch_arm_t3_compare)
	lhu	a0, KPATCH_ALARM_TABLE_LO(s2)
	beq	zero, zero, .Lt3_finish
	nop
.Lt3_disarm_t3:
	lui	v0, T3_REG_HI
	ori	v0, v0, T3_MODE_LO
	sw	v1, 0(v0)			/* *T3_MODE = 0x0483 */
.Lt3_finish:
	sync.l
	ei
	ld	ra, 160(sp)
	ld	s7, 144(sp)
	ld	s6, 128(sp)
	ld	s5, 112(sp)
	ld	s4, 96(sp)
	ld	s3, 80(sp)
	ld	s2, 64(sp)
	ld	s1, 48(sp)
	ld	s0, 32(sp)
	jr	ra
	addiu	sp, sp, 176
	/* Alignment padding to 32-byte boundary (0x80076680) before ERET bridge. */
	nop
	nop
	nop
	nop
	nop
	nop

/* --------------------------------------------------------------------------
 * 0x80076680: void kpatch_call_user_alarm(void *trampoline, void *handler,
 *                                         int id, u_short time, void *arg)
 *
 * Kernel -> user ERET bridge:
 *   - Saves kernel ra (0x80076c40) and kernel sp (0x80076c50).
 *   - Sets COP0 EPC = 0x00082000 (trampoline), moves (handler, id, time, arg)
 *     into (v1, a0, a1, a2).
 *   - Sets COP0 Status KSU=User | EXL=1 and executes ERET to enter User Mode
 *     at 0x00082000.
 * -------------------------------------------------------------------------- */
kpatch_call_user_alarm:
	lui	k0, KPATCH_HI
	sw	ra, KPATCH_SAVED_RA_LO(k0)
	lui	k0, KPATCH_HI
	sw	sp, KPATCH_SAVED_SP_LO(k0)
	mtc0	a0, C0_EPC
	sync.p
	daddu	v1, a1, zero			/* v1 = user handler */
	daddu	a0, a2, zero			/* a0 = alarm id */
	daddu	a1, a3, zero			/* a1 = target time */
	daddu	a2, t0, zero			/* a2 = user arg */
	mfc0	k0, C0_STATUS
	ori	k0, k0, COP0_SR_USER_EXL
	mtc0	k0, C0_STATUS
	sync.p
	eret
	nop

/* --------------------------------------------------------------------------
 * 0x800766c0: void kpatch_return_from_alarm(void)
 *
 * Installed at syscall 0x08 (RFU008), entered via `syscall -8` from 0x00082010:
 *   - Clears KSU, EXL, and IE in COP0 Status (back to Kernel Mode, IRQs off).
 *   - Restores kernel ra and sp and resumes kpatch_t3_intc_handler.
 * -------------------------------------------------------------------------- */
kpatch_return_from_alarm:
	mfc0	$at, C0_STATUS
	addiu	k0, zero, COP0_SR_KERNEL_MASK
	and	$at, $at, k0
	mtc0	$at, C0_STATUS
	sync.p
	lui	k0, KPATCH_HI
	lw	ra, KPATCH_SAVED_RA_LO(k0)
	lui	k0, KPATCH_HI
	jr	ra
	lw	sp, KPATCH_SAVED_SP_LO(k0)
	/* Padding to 0x80076700 where initialized patch state begins. */
	nop
	nop
	nop
	nop
	nop
	nop

/* --------------------------------------------------------------------------
 * 0x80076700..0x8007673f: Initialized Patch Data
 * -------------------------------------------------------------------------- */
kpatch_alarm_count:
	.word	0				/* 0x80076700: active alarm count */
	.word	0				/* 0x80076704: 8-byte alignment pad */
kpatch_alarm_id_bitmap:
	.word	0, 0				/* 0x80076708: 64-bit allocated ID mask */

kpatch_entry_table:
	.word	GT3_KPATCH_SET_ALARM_SC,      KPATCH_ADDR(kpatch_set_alarm)
	.word	GT3_KPATCH_ISET_ALARM_SC,     KPATCH_ADDR(kpatch_set_alarm)
	.word	GT3_KPATCH_RELEASE_ALARM_SC,  KPATCH_ADDR(kpatch_release_alarm)
	.word	GT3_KPATCH_IRELEASE_ALARM_SC, KPATCH_ADDR(kpatch_release_alarm)
	.word	KPATCH_VEC_T3_INTC,           KPATCH_ADDR(kpatch_t3_intc_handler)
	.word	KPATCH_SC_RETURN_ALARM,       KPATCH_ADDR(kpatch_return_from_alarm)
kpatch_alarm_end:

	.size	kernelPatchImage, kpatch_alarm_end - kpatch_alarm_start
	.size	k_patch_area_80076000, kpatch_alarm_end - kpatch_alarm_start

/* --------------------------------------------------------------------------
 * 0x00082000: User-Mode Alarm Callback Trampoline (32 bytes)
 *
 * Invoked via ERET from kpatch_call_user_alarm (0x80076680) in User Mode:
 *   v1 = user callback: void (*handler)(int id, u_short time, void *arg)
 *   a0 = alarm id
 *   a1 = target T3_COUNT tick value
 *   a2 = user common argument
 * -------------------------------------------------------------------------- */
	.globl	kernelPatchVector
	.globl	k_patch_area_00082000
	.align	3
kernelPatchVector:
k_patch_area_00082000:
kpatch_trampoline_start:
	lui	sp, ALARM_USER_STACK_HI		/* 0x00082000: sp = 0x00080000 */
	jalr	v1				/* 0x00082004: call handler(id, time, arg) */
	addiu	sp, sp, ALARM_USER_STACK_LO	/* 0x00082008: sp = 0x00081fc0 (delay slot) */
	addiu	v1, zero, SC_RETURN_FROM_ALARM	/* 0x0008200c: syscall -8 (RFU008) */
	syscall					/* 0x00082010: trap back to 0x800766c0 */
	nop					/* 0x00082014 */
	nop					/* 0x00082018 */
	nop					/* 0x0008201c */
kpatch_trampoline_end:

	.size	kernelPatchVector, kpatch_trampoline_end - kpatch_trampoline_start
	.size	k_patch_area_00082000, kpatch_trampoline_end - kpatch_trampoline_start
