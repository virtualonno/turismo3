/* PlayStation 2 Emotion Engine (R5900) hardware inline-assembly wrappers. */
#ifndef GT3_EE_HW_H
#define GT3_EE_HW_H

#include <eetypes.h>

/* Interrupts, pipeline synchronization, traps, and COP0. */

static __inline__ void ee_ei(void) {
    __asm__ volatile("ei");
}

static __inline__ void ee_di(void) {
    __asm__ __volatile__("di");
}

static __inline__ void ee_sync(void) {
    __asm__ volatile("sync");
}

static __inline__ void ee_sync_barrier(void) {
    __asm__ volatile("sync" : : : "memory");
}

static __inline__ void ee_ei_barrier(void) {
    __asm__ volatile("ei" : : : "memory");
}

static __inline__ void ee_sync_l(void) {
    __asm__ volatile("sync.l");
}

static __inline__ void ee_sync_p(void) {
    __asm__ volatile("sync.p");
}

static __inline__ unsigned int ee_mfc0_status(void) {
    unsigned int status;
    __asm__ volatile("mfc0 %0, $12" : "=r"(status));
    return status;
}

#define EE_SYSCALL(num) \
    __asm__ __volatile__("addiu $3, $0, " #num "\n\tsyscall" : : : "$3")

/* Interrupt-context GetThreadId (syscall -47): kernel returns the thread id in $v0 ($2). */
static __inline__ int ee_syscall_iget_thread_id(void) {
    /* Syscall ABI: the kernel returns the thread id in v0. */
    register int tid __asm__("$2");
    __asm__ __volatile__("addiu $3, $0, -47\n\tsyscall" : "=r"(tid) : : "$3");
    return tid;
}

static __inline__ void ee_break(void) {
    __asm__ volatile("break");
}

static __inline__ void ee_break0(void) {
    __asm__ volatile("break 0");
}

/* Poll the COP0 DMAC condition line (CP0cond) until the channel goes idle. */
static __inline__ void ee_wait_dma_idle(void) {
    __asm__ volatile("0: nop; nop; nop; nop; nop; bc0f 0b; nop");
}

/* Performance counters (COP0 register 25). */

#define EE_READ_PERF_COUNTER(index, count) \
    __asm__ volatile("mfpc %0, " #index : "=r"(count))

#define EE_TAKE_PERF_COUNTER(index, count) \
    __asm__ volatile("mfpc %0, " #index "\n\tmtpc $0, " #index "\n\tsync.p" : "=r"(count))

#define EE_RESET_PERF_COUNTERS() \
    __asm__ volatile("mtps $0, 0\n\tmtpc $0, 0\n\tmtpc $0, 1\n\tsync.p")

#define EE_RESTART_PERF_COUNTERS(mode) \
    __asm__ volatile("mtps $0, 0\n\t"  \
                     "sync.p\n\t"      \
                     "mtpc $0, 0\n\t"  \
                     "mtpc $0, 1\n\t"  \
                     "mtps %0, 0\n\t"  \
                     "sync.p" : : "r"(mode))

/* Data-cache prefetch (R5900 pref hint 0: load). */

#define EE_PREF_LOAD(address) \
    __asm__ __volatile__("pref 0, %0" : : "m"(address))

#define EE_PREF_LOAD_OFFSET(address, offset) \
    __asm__ __volatile__("pref 0, " #offset "+%0" : : "m"(address))

#define EE_PREF_REG_OFFSET(base, offset) \
    __asm__ volatile("pref 0, " #offset "(%0)" : : "r"(base))

/* Single-precision FPU (COP1) hardware instructions. */

static __inline__ float ee_sqrt_s(float x) {
    float r;
    __asm__ volatile("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}

static __inline__ float ee_sqrt_s_inplace(float x) {
    __asm__ volatile("sqrt.s %0, %0" : "+f"(x));
    return x;
}

#define EE_SQRT_S(out, x) \
    __asm__ volatile("sqrt.s %0, %1" : "=f"(out) : "f"(x))

#define EE_SQRT_S_SELF(reg) \
    __asm__ volatile("sqrt.s %0, %0" : "=f"(reg) : "0"(reg))

#define EE_SQRT_S_INPLACE(reg) \
    __asm__ volatile("sqrt.s %0, %0" : "+f"(reg))

#define EE_RSQRT_S_INPLACE(num, den) \
    __asm__ volatile("rsqrt.s %0,%0,%1" : "+f"(num) : "f"(den))

static __inline__ float ee_rsqrt_s(float num, float den) {
    float r;
    __asm__ volatile("rsqrt.s %0, %1, %2" : "=f"(r) : "f"(num), "f"(den));
    return r;
}

static __inline__ float ee_rsqrt_s_inv(float den, float num) {
    float r;
    __asm__ volatile("rsqrt.s %0, %2, %1" : "=f"(r) : "f"(den), "f"(num));
    return r;
}

static __inline__ float ee_rsqrt_s_nv(float num, float den) {
    float r;
    __asm__("rsqrt.s %0, %1, %2" : "=f"(r) : "f"(num), "f"(den));
    return r;
}

static __inline__ float ee_min_s(float a, float b) {
    float r;
    __asm__ volatile("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
}

static __inline__ float ee_max_s(float a, float b) {
    float r;
    __asm__ volatile("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
}

#define EE_CVT_W_S(out, in) \
    __asm__ volatile("cvt.w.s %0, %1" : "=f"(out) : "f"(in))

#define EE_MAX_S(out, a, b) \
    __asm__ volatile("max.s %0, %1, %2" : "=f"(out) : "f"(a), "f"(b))

#define EE_MIN_S(out, a, b) \
    __asm__ volatile("min.s %0, %1, %2" : "=f"(out) : "f"(a), "f"(b))

#define EE_MULA_S(a, b) \
    __asm__ volatile("mula.s %0, %1" : : "f"(a), "f"(b))

#define EE_MULA_S_SELF(a) \
    __asm__ volatile("mula.s %0, %0" : : "f"(a))

#define EE_MADDA_S(a, b) \
    __asm__ volatile("madda.s %0, %1" : : "f"(a), "f"(b))

#define EE_MADDA_S_SELF(a) \
    __asm__ volatile("madda.s %0, %0" : : "f"(a))

#define EE_MADD_S_SELF(out, a) \
    __asm__ volatile("madd.s %0, %1, %1" : "=f"(out) : "f"(a))

#define EE_MSUB_S(out, a, b) \
    __asm__ volatile("msub.s %0, %1, %2" : "=f"(out) : "f"(a), "f"(b))

#define EE_PLZCW_NV(out, val) \
    __asm__("plzcw %0, %1" : "=r"(out) : "r"(val))

static __inline__ unsigned int ee_mfc1_u32(float v) {
    unsigned int bits;
    __asm__ volatile("mfc1 %0, %1" : "=r"(bits) : "f"(v));
    return bits;
}

static __inline__ int ee_mfc1_s32(float v) {
    int bits;
    __asm__ volatile("mfc1 %0, %1" : "=r"(bits) : "f"(v));
    return bits;
}

static __inline__ float ee_mtc1_u32(unsigned int bits) {
    float v;
    __asm__ volatile("mtc1 %1, %0" : "=f"(v) : "r"(bits));
    return v;
}

static __inline__ float ee_mtc1_u32_nv(unsigned int bits) {
    float v;
    __asm__("mtc1 %1, %0" : "=f"(v) : "r"(bits));
    return v;
}

#define EE_MTC1_REG(out, bits) \
    __asm__ volatile("mtc1 %1, %0" : "=f"(out) : "r"(bits))

#define EE_MFC1_REG(out, val) \
    __asm__ volatile("mfc1 %0, %1" : "=r"(out) : "f"(val))

#define EE_MFC1_4(r0, r1, r2, r3, f0, f1, f2, f3) \
    __asm__ volatile("mfc1 %0, %4\n\t"            \
                     "mfc1 %1, %5\n\t"            \
                     "mfc1 %2, %6\n\t"            \
                     "mfc1 %3, %7"                \
                     : "=r"(r0), "=r"(r1), "=r"(r2), "=r"(r3) \
                     : "f"(f0), "f"(f1), "f"(f2), "f"(f3))

#define EE_DSRA32_INPLACE(reg) \
    __asm__ volatile("dsra32 %0, %0, 0" : "+r"(reg))

/* Quadword and unaligned doubleword/word transfers. */

#define EE_LQ_OFF(reg, base, offset) \
    __asm__ volatile("lq %0, " #offset "(%1)" : "=r"(reg) : "r"(base))

#define EE_SQ_OFF(reg, base, offset) \
    __asm__ volatile("sq %0, " #offset "(%1)" : : "r"(reg), "r"(base))

#define EE_SQ_MEM(reg, base) \
    __asm__ volatile("sq %0, 0(%1)" : : "r"(reg), "r"(base) : "memory")

#define EE_LDL_LDR_MEM(out, mem) \
    __asm__ volatile("ldl %0, 7+%1\n\tldr %0, %1" : "=r"(out) : "m"(mem))

#define EE_LDL_LDR_MEM_NV(out, mem) \
    __asm__("ldl %0, 7+%1\n\tldr %0, %1" : "=r"(out) : "m"(mem))

#define EE_LDL_LDR_MEM_HI(out, mem) \
    __asm__ volatile("ldl %0, 15+%1\n\tldr %0, 8+%1" : "=r"(out) : "m"(mem))

#define EE_LWL_LWR_MEM_HI(out, mem) \
    __asm__ volatile("lwl %0, 11+%1\n\tlwr %0, 8+%1" : "=r"(out) : "m"(mem))

#define EE_SDL_SDR_MEM(mem, val) \
    __asm__ volatile("sdl %1, 7+%0\n\tsdr %1, %0" : "=m"(mem) : "r"(val))

#define EE_SDL_SDR_MEM_HI(mem, val) \
    __asm__ volatile("sdl %1, 15+%0\n\tsdr %1, 8+%0" : "+m"(mem) : "r"(val))

#define EE_SWL_SWR_MEM_HI(mem, val) \
    __asm__ volatile("swl %1, 11+%0\n\tswr %1, 8+%0" : "+m"(mem) : "r"(val))

#define EE_LDR_LDL_OFF(reg, base, offset) \
    __asm__ volatile("ldr %0," #offset "(%1)\n\tldl %0," #offset "+7(%1)" \
                     : "+r"(reg) : "r"(base))

#define EE_LDL_LDR_OFF(out, base, offset) \
    __asm__ volatile("ldl %0, " #offset "+7(%1)\n\tldr %0, " #offset "(%1)" \
                     : "=&r"(out) : "r"(base))

#define EE_STORE_PPACB_ROW(base, row, zero) \
    __asm__ volatile("ppacb %0,%1,%0\n\tsd %0,0(%2)" \
                     : "+r"(row) : "r"(zero), "r"(base))

#define EE_LOAD_PEXTLB_ROW(out, base, zero) \
    __asm__ volatile("ld %0,0(%2)\n\tpextlb %0,%1,%0" \
                     : "=&r"(out) : "r"(zero), "r"(base))

#define EE_LOAD_UNALIGNED_PAIR(out, scratch, base, low, high) \
    __asm__ volatile("ldr %0," #low "(%2)\n\tldl %0," #low "+7(%2)\n\t" \
                     "ldr %1," #high "(%2)\n\tldl %1," #high "+7(%2)\n\t" \
                     "pcpyld %0,%1,%0" \
                     : "+r"(out), "+r"(scratch) : "r"(base))

#define EE_LOAD_PAIR(out, scratch, base, low, high) \
    __asm__ volatile("ld %0," #low "(%2)\n\tld %1," #high "(%2)\n\tpcpyld %0,%1,%0" \
                     : "=&r"(out), "=&r"(scratch) : "r"(base))

#define EE_LOAD_DUP_LD(out, base, offset) \
    __asm__ volatile("ld %0," #offset "(%1)\n\tpcpyld %0,%0,%0" \
                     : "=r"(out) : "r"(base))

/* 128-bit Multimedia Instructions (MMI). */

#define EE_PCPYLD(out, high, low) \
    __asm__ volatile("pcpyld %0, %1, %2" : "=r"(out) : "r"(high), "r"(low))

#define EE_PCPYLD_LH(out, low, high) \
    __asm__ volatile("pcpyld %0, %2, %1" : "=r"(out) : "r"(low), "r"(high))

#define EE_PCPYLD_INPLACE(hi, lo) \
    __asm__ volatile("pcpyld %0, %0, %1" : "+r"(hi) : "r"(lo))

#define EE_PCPYLD_DUP_INPLACE(reg) \
    __asm__ volatile("pcpyld %0, %0, %0" : "+r"(reg))

#define EE_PCPYUD(out, a, b) \
    __asm__ volatile("pcpyud %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PCPYUD_SELF(out, src) \
    __asm__ volatile("pcpyud %0, %1, %0" : "=r"(out) : "r"(src))

#define EE_PCPYUD_ZERO(out, a) \
    __asm__ volatile("pcpyud %0, %1, $0" : "=r"(out) : "r"(a))

#define EE_PCPYH_INPLACE(reg) \
    __asm__ volatile("pcpyh %0, %0" : "+r"(reg))

#define EE_PEXTLB(out, a, b) \
    __asm__ volatile("pextlb %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PEXTLB_ZERO(out, a) \
    __asm__ volatile("pextlb %0, $0, %1" : "=r"(out) : "r"(a))

#define EE_PEXTLB_DUP_INPLACE(reg) \
    __asm__ volatile("pextlb %0, %0, %0" : "+r"(reg))

#define EE_PEXTUB(out, a, b) \
    __asm__ volatile("pextub %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PEXTLH(out, a, b) \
    __asm__ volatile("pextlh %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PEXTLH_ZERO(out, a) \
    __asm__ volatile("pextlh %0, $0, %1" : "=r"(out) : "r"(a))

#define EE_PEXTLH_INPLACE(reg, lo) \
    __asm__ volatile("pextlh %0, %0, %1" : "+r"(reg) : "r"(lo))

#define EE_PEXTLH_DUP_INPLACE(reg) \
    __asm__ volatile("pextlh %0, %0, %0" : "+r"(reg))

#define EE_PEXTLW(out, a, b) \
    __asm__ volatile("pextlw %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PEXTLW_INPLACE(hi, lo) \
    __asm__ volatile("pextlw %0, %0, %1" : "+r"(hi) : "r"(lo))

#define EE_PEXTLW_ZERO_INPLACE(reg) \
    __asm__ volatile("pextlw %0, $0, %0" : "+r"(reg))

#define EE_BUILD_LINE_SKIP_W2048(out) \
    __asm__ volatile("lui %0, 0x4500\n\tdsll32 %0, %0, 0\n\tpcpyld %0, %0, $0" : "=r"(out))

#define EE_PEXTUW(out, a, b) \
    __asm__ volatile("pextuw %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PPACB(out, high, low) \
    __asm__ volatile("ppacb %0, %1, %2" : "=r"(out) : "r"(high), "r"(low))

#define EE_PPACB_ZERO(out, a) \
    __asm__ volatile("ppacb %0, $0, %1" : "=r"(out) : "r"(a))

#define EE_PPACH_ZERO(out, a) \
    __asm__ volatile("ppach %0, $0, %1" : "=r"(out) : "r"(a))

#define EE_PPACH_ZERO_INPLACE(reg) \
    __asm__ volatile("ppach %0, $0, %0" : "+r"(reg))

#define EE_PMULTH(out, a, b) \
    __asm__ volatile("pmulth %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PMADDH(out, a, b) \
    __asm__ volatile("pmaddh %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PMFLO(out) \
    __asm__ volatile("pmflo %0" : "=r"(out))

#define EE_PADDH(out, a, b) \
    __asm__ volatile("paddh %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PADDSB(out, a, b) \
    __asm__ volatile("paddsb %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PCGTH(out, a, b) \
    __asm__ volatile("pcgth %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PAND(out, a, b) \
    __asm__ volatile("pand %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PNOR(out, a, b) \
    __asm__ volatile("pnor %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PMINH(out, a, b) \
    __asm__ volatile("pminh %0, %1, %2" : "=r"(out) : "r"(a), "r"(b))

#define EE_PREVH(out, a) \
    __asm__ volatile("prevh %0, %1" : "=r"(out) : "r"(a))

#define EE_PSRLH(out, a, bits) \
    __asm__ volatile("psrlh %0, %1, " #bits : "=r"(out) : "r"(a))

#define EE_PSRLW(out, a, bits) \
    __asm__ volatile("psrlw %0, %1, " #bits : "=r"(out) : "r"(a))

#define EE_MTSAB(count) \
    __asm__ volatile("mtsab %0, 0" : : "r"(count))

#define EE_QFSRV(out, high, low) \
    __asm__ volatile("qfsrv %0, %1, %2" : "=r"(out) : "r"(high), "r"(low))

#endif /* GT3_EE_HW_H */
