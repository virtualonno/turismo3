#ifndef GT3_COMPILER_H
#define GT3_COMPILER_H

/*
 * Toolchain and ABI scalar width definitions for Emotion Engine (EABI64) and
 * host static-analysis compilers.
 */

#ifndef EE_SCALAR64_TYPEDEFS
#define EE_SCALAR64_TYPEDEFS
#if defined(__SIZEOF_LONG__) && __SIZEOF_LONG__ == 4
typedef unsigned long long ee_u64;
typedef long long ee_s64;
#else
typedef unsigned long ee_u64;
typedef long ee_s64;
#endif
typedef char ee_scalar64_size_check[(sizeof(ee_u64) == 8 && sizeof(ee_s64) == 8) ? 1 : -1];
#endif

#endif /* GT3_COMPILER_H */
