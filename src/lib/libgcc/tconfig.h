/* Minimal target configuration for building r5900-elf libgcc2 and frame.c. */
#ifndef LIBGCC_TCONFIG_H
#define LIBGCC_TCONFIG_H

#define IN_GCC 1
#define IN_LIBGCC2 1
#define __GCC_FLOAT_NOT_NEEDED 1
#define inhibit_libc 1

#include "gansidecl.h"

#define BITS_PER_UNIT 8
#define BITS_PER_WORD 64
#define MAX_BITS_PER_WORD 64
#define UNITS_PER_WORD 8
#define MIN_UNITS_PER_WORD 4
#define POINTER_SIZE 32
#define CHAR_TYPE_SIZE 8
#define SHORT_TYPE_SIZE 16
#define INT_TYPE_SIZE 32
#define LONG_TYPE_SIZE 64
#define LONG_LONG_TYPE_SIZE 64
#define FLOAT_TYPE_SIZE 32
#define DOUBLE_TYPE_SIZE 64
#define LONG_DOUBLE_TYPE_SIZE 64
#define LIBGCC2_WORDS_BIG_ENDIAN 0
#define LIBGCC2_LONG_DOUBLE_TYPE_SIZE 64

#define STACK_GROWS_DOWNWARD 1
#define FIRST_PSEUDO_REGISTER 79
#define FP_REG_LAST 63
#define DWARF_FRAME_RETURN_COLUMN (FP_REG_LAST + 1)
#define INCOMING_RETURN_ADDR_RTX 1
#define DWARF2_UNWIND_INFO 1
#define OBJECT_FORMAT_ELF 1
#define INVOKE__main 1
extern void _cleanup (void);
#define EXIT_BODY _cleanup ()

#endif
