# Loader instruction comparisons

This appendix documents eight instruction subranges across six loader source units
([display_interrupt.cpp](../src/loader/display_interrupt.cpp),
[texture_set.cpp](../src/loader/texture_set.cpp),
[texture_animation.cpp](../src/loader/texture_animation.cpp),
[io.cpp](../src/loader/io.cpp), [print.cpp](../src/loader/print.cpp) and
[display.cpp](../src/loader/display.cpp)). Across the first six sections, the `PBPX_955.03`,
`SCPS_150.09` and `SCES_502.94` loaders agree word for word except for relocated symbols such as
`textState` at `+08` and `+2c` in `TextureEntry::bind()`. Addresses, lengths and offsets are
hexadecimal, with offsets measured from each routine's entry point. Unusual instruction ordering
is code-generation evidence rather than proof that a whole unit was hand-written in assembly.

CORE links counterparts of three of these routines whose instructions agree word for word apart
from relocated addresses: `pglColor()` matches `Display::setColor()`, `pglPackColor()` matches
`Display::packColor()`, and `useStripTexture()` matches `TextureEntry::bind()`.

## Display::setColor · `0100ed58 +58` (`src/loader/display_interrupt.cpp`)

- `+08 sw $a0,2912($a3)` stores the input. `+0c pextlb $a1,$zero,$a0` and
  `+20 ppacb $a1,$zero,$v0` are the R5900 MMI instructions; between them, `+10`/`+14`/`+18`
  (`dsll` by 7, `daddu` of the unshifted lanes and `dsrl` by 8) scale the color channels. Keeping
  `pextlb` through `dsrl` in one inline block prevents EE GCC from interleaving the `+1c lui`
  inside the channel shifts.
- `+1c lui $v1,0xff00`, `+24 and $a0,$a0,$v1`, `+28 nor $v1,$v1,$zero`, `+2c and $v1,$a1,$v1`,
  `+30 or $v1,$v1,$a0` mask only the alpha bits into the material path (`+40 daddu $a2,$a0,$zero`).
  EE GCC's two complement patterns either place `$zero` first or use two allocatable registers and
  do not emit `nor $v1,$v1,$zero`; placing the final `and`/`or` in C++ also moves the `+34` flag
  load ahead of `or`.

## Display::packColor · `0100edb0 +98` (`src/loader/display_interrupt.cpp`)

- `+00`/`+08`/`+10` `mul.s` scale `$f12..$f14` by `$f16`; `+18` scales `$f15` by `$f1`. Three
  `lui`/`mtc1` pairs reuse `$a1` rather than `$at`: `+04`/`+0c` (`0x4300` into `$f1`), `+1c`/`+24`
  (`0x3f00` into `$f1`) and `+2c`/`+34` (`0x437f` into `$f2`), while `+14 mtc1 $zero,$f0` loads the
  zero floor.
- `max.s` at `+20`/`+28`/`+30`/`+38`, four `add.s` at `+3c`, four `min.s` at `+4c` and four
  `cvt.w.s` at `+5c` update `$f12..$f15` in place in RGBA order, followed by four `mfc1` at
  `+6c..+78` into `$a1`, `$v1`, `$a0` and `$v0`. This interleaved constant loading and four-lane
  in-place schedule are the evidence for a hand-scheduled block; plain C++ uses `$at` and
  interleaves conversions with moves through `$f0`.
- `+7c..+94` (`sll`, `sll`, `or`, `sll`, `or`, `jr`, `or`) pack the four bytes with no MMI
  instructions.

## blendPalette · `0100b6d0 +c8` (`src/loader/texture_set.cpp`)

- `+54..+60` execute four `pextlw` instructions duplicating complementary weights across `$a2` and
  `$a0`. `+84..+90` (`pextlb`, `pextlh`, `pextlb`, `pextlh`) widen `$v1` and `$v0` against zero;
  `+94 pmulth $v1,$v1,$a2` and `+98 pmaddh $v1,$v0,$a0` share the MMI accumulator; `+9c..+a4`
  (`psrlw` by 12, `ppach`, `ppacb`) narrow back to RGBA.
- `+78..+80` (`lw $v1,-4($t0); addiu $t1,$t1,4; lw $v0,-4($t1)`) and `+ac`/`+b0`
  (`sw $v1,-4($t2); addiu $a1,$a1,-1`) each leave a free ALU slot unfilled, indicating scheduling
  barriers around the first load and the store. Placing both memory accesses in volatile inline
  assembly with pre-incremented pointers reproduces the stream; a plain first load moves after
  `lw $v0`, and a plain store moves into the branch delay slot.

## pdistd::TextureEntry::bind · `0100be10 +188` (`src/loader/texture_set.cpp`)

`+ac lui $v1,0x130` and `+b0..+bc` (`lui $v0,0x1f00; dsll $v0,$v0,16; ori $v0,$v0,0x3f0; dsll $v0,$v0,16`)
construct the positive CSA/PSM mask, followed by `+c0 nor $v0,$v0,$zero` (`00401027`),
`+c4 and $t3,$t3,$v0` and `+c8 or $t3,$t3,$v1` to select `PSMT8` with zero CSA. Compiler-emitted
complements at `+38`/`+40`/`+48` place `$zero` first. Across `PBPX_955.03`, the reversed
`nor rd,rs,$zero` encoding occurs only here, in `Display::setColor()` and in assembly `strlen`.
Keeping that single `nor` in a non-volatile inline assembly statement reproduces the sequence.

## spinDelay · `0100f8d8 +3c` (`src/loader/io.cpp`)

`+00..+0c` (`dsll`, `daddu`, `dsll`, `dsubu`) compute `5 * delay` in `$v1` and `75 * delay` in
`$v0`. `+10 daddu $at,$v0,$zero` moves the counter into `$at`, `+14..+28` execute six `nop`
instructions, `+2c bgez $at,0x0100f8ec` branches on the pre-decrement signed counter, and
`+30 daddiu $at,$at,-1` decrements in the delay slot before `+34/+38 jr $ra; nop`.

Holding `$at` live across a back edge, emitting six timed no-ops and post-testing the count
distinguish `+10..+30` from a rejected pre-tested C++ loop alternative. Because the post-test
evaluates the old counter before decrementing, `spinDelay(0)` branches once at 0 and falls through
at −1, executing two trips (12 `nop` instructions), `spinDelay(1)` executes 77 trips, and any
negative input executes one trip (see
[zero-argument busy wait](findings.md#the-busy-wait-executes-twice-for-a-zero-argument)). The
loader source keeps `+10..+30` in one volatile inline-assembly block under `.set noreorder` and
`.set noat`, while CORE links standalone assembly in [spin_delay.s](../src/core/system/spin_delay.s).

## pdistd::TextureSet::stepPaletteAnims · `0100b808 +320` (`src/loader/texture_animation.cpp`)

Three `abs.s $f0,$f0` instructions appear at `+188`, `+2ac` and `+2d8`. At `+2d4..+2f8`, the
original order is `lwc1, abs.s, lui, mtc1, nop, nop, div.s, sb, lhu, sub.s`, whereas `fabsf()`
schedules `lui, mtc1` ahead of `abs.s` and moves `sb, lhu` into the two delay slots of EE GCC's
`divsf3` pattern. One inline helper containing a non-volatile `abs.s` reproduces all three sites.
In earlier codegen comparisons at equal offsets (excluding relocations), substituting `fabsf()`
shifted 181 words and making the inline `abs.s` volatile shifted 17 words; `__builtin_fabsf`
agreed only at the second site.

Keeping the null check on `anims` inside `PaletteAnimSet`'s inline member (rather than in
`TextureSet::stepPaletteAnims()`) prevents EE GCC from merging its load into the loop, and placing
the single-animation step in an inline member of `PaletteAnim` preserves indexed address formation.

## PrintFormatTargetBase::format, `%F` · `01010368 +870..+89c` (`src/loader/print.cpp`)

The `%F` formatting arm emits `lw; li 896; li 3200; dsll32; dsll32` (by 52), `sra` (by 31),
`dsll` (by 29), `movn`, `lui 0x7fe0`, `daddu`, `and`, `move` and `movn` at `+89c`. CORE's
`vformat` contains the matching block.

- The loaded word and result `n` share `$a3`. Because clearing `$a3` depends on `and`, EE GCC's
  second scheduler pass treats `lui` as a longer chain than `dsll` and `movn` and hoists `lui`
  ahead of both regardless of C++ statement order.
- EE GCC constant-folds `896 << 52`, whereas the original shifts both constants at run time.
- As a single inline assembly statement, the live range of `expChar` shrinks enough to swap `$t6`
  and `$t7` with `decimalPowers`. Splitting the 12 post-load instructions across at least six
  volatile statements (keeping the final three together) preserves register assignment and stops
  `li 896` from hoisting ahead of `lw`; historical screening over all 256 valid splits found five
  exact groupings, and the source uses the split pairing the two loads and the two shifts without
  hardcoded register names.

The subsequent bias selection and addition match in plain C++, so the binary does not identify
where an original inline block ended.

## Display::drawSprite · `0100e2a0 +164` (`src/loader/display.cpp`)

Forensic scheduling note: `+48 dsll $s3,$s3,4` and `+a4 dsll $s1,$s1,4` scale the two packed
texels ahead of or beside `flushRegisters()`, even though the source scales both texels **after**
that call. In EE GCC's first scheduling pass, one shift issues during the call cycle and the
second beside the cursor store, deferring the texel bias (`ori $t0,$t0,0x116`) and keeping the
first DMA tag word live out of `$a0`. The second scheduling pass then hoists both shifts above the
call because they use callee-saved registers, placing the second in the call's delay slot.
Writing the shifts ahead of `flushRegisters()` prevented both the `ori` placement and register
assignment in earlier trials; packing both texels before the two positions preserves `$s0` and
`$s1`.
