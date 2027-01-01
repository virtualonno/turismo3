#!/bin/sh
set -eu
export MSYS_NO_PATHCONV=1
export MSYS2_ARG_CONV_EXCL='*'
usage() {
    cat <<'__USAGE_EOF__'
usage: sh build.sh [--help] [--build-dir DIR] [--only COMPONENT] [--jobs N] [--report DIR]
Env: EE_{CC,CXX,CPP,CC1,CC1PLUS,AS,LD} (or EE_<SLOT>_*), EE_{OBJCOPY,STRIP,JOBS},
     EE_RUNNER[_BIN,_ARGS], EE_VU_AS[_BIN,_ARGS], EE_KIT_{HEADERS,LIBS}, HOST_CC, <COMPONENT>_EXE
__USAGE_EOF__
}
IS_WINDOWS=0
case "$(uname -s 2>/dev/null || echo unknown)" in
    MINGW*|MSYS*|CYGWIN*) IS_WINDOWS=1 ;;
    *) [ "${OS:-}" = "Windows_NT" ] && IS_WINDOWS=1 ;;
esac

host_path() {
    if [ "$IS_WINDOWS" = "1" ] && command -v cygpath >/dev/null 2>&1; then
        cygpath -w "$1"
    else
        printf '%s\n' "$1"
    fi
}

# Resolve a directory to its physical absolute path with CDPATH suppressed so
# build, tool, header, and kit-library paths survive per-unit and link cwd changes.
resolve_physical_dir() (
    [ -n "${1:-}" ] || exit 1
    case "$1" in -*) set -- "./$1" ;; esac
    CDPATH= cd -P "$1" && pwd -P
)

file_sha256() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print tolower($1)}'
    elif command -v shasum >/dev/null 2>&1; then
        shasum -a 256 "$1" | awk '{print tolower($1)}'
    else
        echo "error: sha256sum or shasum is required" >&2
        exit 1
    fi
}
tool_path() {
    if [ "$IS_WINDOWS" = "1" ] && command -v cygpath >/dev/null 2>&1; then
        cygpath -m "$1"
    else
        printf '%s\n' "$1"
    fi
}

ensure_host_tool() {
    _ht_src="$1" _ht_base="$2"
    _ht_exe="$_ht_base"
    [ "$IS_WINDOWS" = "1" ] && _ht_exe="${_ht_base}.exe"
    _ht_stamp="${_ht_exe}.sha256"
    _ht_sha=$(file_sha256 "$_ht_src")
    if [ -x "$_ht_exe" ] && [ -f "$_ht_stamp" ] && [ "$(cat "$_ht_stamp")" = "$_ht_sha" ]; then
        printf '%s\n' "$_ht_exe"
        return 0
    fi
    mkdir -p "$(dirname "$_ht_exe")"
    _ht_tsrc=$(tool_path "$_ht_src")
    _ht_tmp="${_ht_exe}.tmp$$"
    [ "$IS_WINDOWS" = "1" ] && _ht_tmp="${_ht_base}.tmp$$.exe"
    _ht_ttmp=$(tool_path "$_ht_tmp")
    _ht_ok=0
    _ht_pflag=""
    [ "$IS_WINDOWS" != "1" ] && _ht_pflag="-pthread"
    if [ -n "${HOST_CC:-}" ]; then
        # shellcheck disable=SC2086
        case "$HOST_CC" in
            *cl|*cl.exe|*CL|*CL.EXE)
                _ht_cdir="$(dirname "$_ht_exe")/cl.$$"
                mkdir -p "$_ht_cdir"
                (cd "$_ht_cdir" && $HOST_CC /nologo /O2 "/Fe:${_ht_ttmp}" "$_ht_tsrc" >&2) && _ht_ok=1
                rm -rf "$_ht_cdir"
                ;;
            *)
                _ht_hm=$($HOST_CC -dumpmachine 2>/dev/null || true)
                case "$_ht_hm" in *mingw*|*windows*) _ht_hp="" ;; *) _ht_hp="-pthread" ;; esac
                $HOST_CC -std=c99 -O2 -Wall -Wextra $_ht_hp "$_ht_tsrc" -o "$_ht_ttmp" >&2 && _ht_ok=1
                ;;
        esac
    else
        # On Windows prefer a native compiler (MinGW/Clang/Zig/cl) over
        # Cygwin/MSYS so the helper uses CreateProcess rather than emulated fork.
        for _ht_cand in cc gcc clang; do
            if command -v "$_ht_cand" >/dev/null 2>&1; then
                if [ "$IS_WINDOWS" = "1" ]; then
                    case "$("$_ht_cand" -dumpmachine 2>/dev/null || true)" in *cygwin*|*msys*) continue ;; esac
                fi
                if "$_ht_cand" -std=c99 -O2 -Wall -Wextra $_ht_pflag "$_ht_tsrc" -o "$_ht_ttmp" >&2; then
                    _ht_ok=1
                    break
                fi
            fi
        done
        if [ "$_ht_ok" = "0" ] && command -v zig >/dev/null 2>&1; then
            if zig cc -std=c99 -O2 -Wall -Wextra $_ht_pflag "$_ht_tsrc" -o "$_ht_ttmp" >&2; then
                _ht_ok=1
            fi
        fi
        if [ "$_ht_ok" = "0" ] && command -v cl >/dev/null 2>&1; then
            _ht_cdir="$(dirname "$_ht_exe")/cl.$$"
            mkdir -p "$_ht_cdir"
            if (cd "$_ht_cdir" && cl /nologo /O2 "/Fe:${_ht_ttmp}" "$_ht_tsrc" >&2); then
                _ht_ok=1
            fi
            rm -rf "$_ht_cdir"
        fi
        if [ "$_ht_ok" = "0" ] && [ "$IS_WINDOWS" = "1" ]; then
            for _ht_cand in cc gcc; do
                if command -v "$_ht_cand" >/dev/null 2>&1; then
                    if "$_ht_cand" -std=c99 -O2 -Wall -Wextra -pthread "$_ht_tsrc" -o "$_ht_ttmp" >&2; then
                        _ht_ok=1
                        break
                    fi
                fi
            done
        fi
    fi
    if [ "$_ht_ok" != "1" ] || [ ! -f "$_ht_tmp" ]; then
        rm -f "$_ht_tmp"
        echo "error: failed to compile $_ht_src (set HOST_CC to a C99 compiler such as cc, gcc, clang, 'zig cc', or cl)" >&2
        return 1
    fi
    mv "$_ht_tmp" "$_ht_exe"
    printf '%s\n' "$_ht_sha" > "$_ht_stamp"
    printf '%s\n' "$_ht_exe"
}
detect_jobs() {
    if [ -n "${JOBS:-}" ]; then
        printf '%s\n' "$JOBS"
    elif command -v nproc >/dev/null 2>&1; then
        nproc
    elif command -v sysctl >/dev/null 2>&1 && sysctl -n hw.ncpu >/dev/null 2>&1; then
        sysctl -n hw.ncpu
    elif command -v getconf >/dev/null 2>&1 && getconf _NPROCESSORS_ONLN >/dev/null 2>&1; then
        getconf _NPROCESSORS_ONLN
    elif [ -n "${NUMBER_OF_PROCESSORS:-}" ]; then
        printf '%s\n' "$NUMBER_OF_PROCESSORS"
    else
        printf '4\n'
    fi
}

run_parallel_jobs() {
    _rp_max="$1" _rp_list="$2" _rp_fn="$3"
    case "$_rp_max" in
        ''|*[!0-9]*) _rp_max=1 ;;
    esac
    [ "$_rp_max" -ge 1 ] || _rp_max=1
    if [ "$_rp_max" -eq 1 ]; then
        while IFS= read -r _rp_item; do
            [ -n "$_rp_item" ] || continue
            "$_rp_fn" "$_rp_item" || return $?
        done < "$_rp_list"
        return 0
    fi
    _rp_pids="" _rp_count=0 _rp_fail=0
    while IFS= read -r _rp_item; do
        [ -n "$_rp_item" ] || continue
        ( "$_rp_fn" "$_rp_item" ) &
        _rp_pids="${_rp_pids:+$_rp_pids }$!"
        _rp_count=$((_rp_count + 1))
        if [ "$_rp_count" -ge "$_rp_max" ]; then
            _rp_head="${_rp_pids%% *}"
            if [ "$_rp_head" = "$_rp_pids" ]; then
                _rp_pids=""
            else
                _rp_pids="${_rp_pids#* }"
            fi
            _rp_count=$((_rp_count - 1))
            wait "$_rp_head" || _rp_fail=1
            if [ "$_rp_fail" != "0" ]; then
                for _rp_rest in $_rp_pids; do wait "$_rp_rest" || true; done
                return 1
            fi
        fi
    done < "$_rp_list"
    for _rp_rest in $_rp_pids; do
        wait "$_rp_rest" || _rp_fail=1
    done
    [ "$_rp_fail" = "0" ]
}
TAB=$(printf '\t')
sh_quote() { printf "'%s'" "$(printf '%s' "$1" | sed "s/'/'\\\\''/g")"; }
resolve_tool() {
    case "$1" in
        /*|[A-Za-z]:/*) printf '%s\n' "$1" ;;
        */*) printf '%s/%s\n' "$(tool_path "$(resolve_physical_dir "$(dirname -- "$1")")")" "$(basename -- "$1")" ;;
        *) printf '%s\n' "$1" ;;
    esac
}
slot_tool() { eval "printf '%s\n' \"\${${1}_${2}:-}\""; }
req_tool() { _rt_v=$(slot_tool "$1" "$2"); [ -n "$_rt_v" ] || { echo "error: ${1}_${2} is required" >&2; exit 1; }; printf '%s\n' "$_rt_v"; }
asm_obj() { _ao_s="$1" _ao_f="$2" _ao_in="$3" _ao_out="$4" _ao_p="$5"; [ "$_ao_p" = "1" ] && "$HOST_TOOL" prep-gcc-asm "$(tool_path "$_ao_in")"; _asb=$(req_tool "$_ao_s" AS); eval "set -- $_ao_f"; run_tool "$_asb" "$@" -o "$_ao_out" "$_ao_in"; }
ROOT=$(tool_path "$(resolve_physical_dir "$(dirname -- "$0")")")
TARGET=gt3
CONFIG_DIR="$ROOT/config/$TARGET"
LINK_DIR="$CONFIG_DIR/link"
BUILD_DIR="$ROOT/build/$TARGET"
ONLY=; REPORT_DIR=; JOBS=${EE_JOBS:-}
while [ $# -gt 0 ]; do
    case "$1" in
        --help) usage; exit 0 ;;
        --build-dir) [ $# -ge 2 ] || { usage >&2; exit 2; }; BUILD_DIR=$2; shift ;;
        --only) [ $# -ge 2 ] || { usage >&2; exit 2; }; ONLY=$2; shift ;;
        --jobs) [ $# -ge 2 ] || { usage >&2; exit 2; }; JOBS=$2; shift ;;
        --report) [ $# -ge 2 ] || { usage >&2; exit 2; }; REPORT_DIR=$2; shift ;;
        *) echo "error: unknown option $1" >&2; usage >&2; exit 2 ;;
    esac
    shift
done
JOBS=$(detect_jobs)
mkdir -p "$BUILD_DIR"
BUILD_DIR=$(tool_path "$(resolve_physical_dir "$BUILD_DIR")")
mkdir -p "$BUILD_DIR/obj" "$BUILD_DIR/out" "$BUILD_DIR/generated" "$BUILD_DIR/tmp"
HOST_TOOL=$(ensure_host_tool "$CONFIG_DIR/build_tool.c" "$BUILD_DIR/tmp/build_tool")
[ -n "${EE_RUNNER_BIN:-}" ] && EE_RUNNER_BIN=$(resolve_tool "$EE_RUNNER_BIN")
[ -n "${EE_VU_AS_BIN:-}" ] && EE_VU_AS_BIN=$(resolve_tool "$EE_VU_AS_BIN")
run_vu_as() {
    if [ -n "${EE_VU_AS_BIN:-}" ]; then "$EE_VU_AS_BIN" ${EE_VU_AS_ARGS:-} "$@"
    elif [ -n "${EE_VU_AS:-}" ]; then $EE_VU_AS "$@"
    else echo "error: .vsm microcode sources require EE_VU_AS or EE_VU_AS_BIN" >&2; return 1; fi
}
ROOT_Q=$(sh_quote "$ROOT"); GEN_INC_Q=$(sh_quote "-I$BUILD_DIR/generated"); _kit_inc_q=
for _d in ${EE_KIT_HEADERS:-}; do _kit_inc_q="$_kit_inc_q $(sh_quote "-I$_d")"; done
_TOOL_RUN_CACHE='|'
is_linux_i386_tool() { [ -r "$1" ] && "$HOST_TOOL" is-linux-i386 "$(tool_path "$1")"; }
warm_tool_cache() {
    [ -n "${EE_RUNNER_BIN:-}" ] || [ -n "${EE_RUNNER:-}" ] || return 0
    for _wt in "$@"; do
        [ -n "$_wt" ] || continue
        case "$_TOOL_RUN_CACHE" in *"|$_wt="*) continue ;; esac
        if is_linux_i386_tool "$_wt"; then _TOOL_RUN_CACHE="${_TOOL_RUN_CACHE}${_wt}=R|"; else _TOOL_RUN_CACHE="${_TOOL_RUN_CACHE}${_wt}=N|"; fi
    done
}
run_tool() {
    _rt=$1; shift
    if [ -n "${EE_RUNNER_BIN:-}" ] || [ -n "${EE_RUNNER:-}" ]; then
        case "$_TOOL_RUN_CACHE" in
            *"|$_rt=R|"*) _ur=1 ;; *"|$_rt=N|"*) _ur=0 ;;
            *) if is_linux_i386_tool "$_rt"; then _ur=1; _TOOL_RUN_CACHE="${_TOOL_RUN_CACHE}${_rt}=R|"; else _ur=0; _TOOL_RUN_CACHE="${_TOOL_RUN_CACHE}${_rt}=N|"; fi ;;
        esac
        if [ "$_ur" = "1" ]; then
            if [ -n "${EE_RUNNER_BIN:-}" ]; then "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} "$_rt" "$@"; else $EE_RUNNER "$_rt" "$@"; fi; return $?
        fi
    fi
    "$_rt" "$@"
}
run_tool_seeded() {
    _rs_seed=$1 _rs_vpath=$2 _rs_tool=$3; shift 3
    is_linux_i386_tool "$_rs_tool" || { echo "error: anon_seed/anon_source_path requires a 32-bit Linux i386 compiler" >&2; return 1; }
    if [ -n "${EE_RUNNER_BIN:-}" ]; then
        if [ -n "$_rs_seed" ] && [ -n "$_rs_vpath" ]; then "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} --gcc2-anon-seed "$_rs_seed" --gcc2-source-path "$_rs_vpath" "$_rs_tool" "$@"
        elif [ -n "$_rs_seed" ]; then "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} --gcc2-anon-seed "$_rs_seed" "$_rs_tool" "$@"
        else "$EE_RUNNER_BIN" ${EE_RUNNER_ARGS:-} --gcc2-source-path "$_rs_vpath" "$_rs_tool" "$@"; fi
    elif [ -n "${EE_RUNNER:-}" ]; then
        if [ -n "$_rs_seed" ] && [ -n "$_rs_vpath" ]; then $EE_RUNNER --gcc2-anon-seed "$_rs_seed" --gcc2-source-path "$_rs_vpath" "$_rs_tool" "$@"
        elif [ -n "$_rs_seed" ]; then $EE_RUNNER --gcc2-anon-seed "$_rs_seed" "$_rs_tool" "$@"
        else $EE_RUNNER --gcc2-source-path "$_rs_vpath" "$_rs_tool" "$@"; fi
    else echo "error: anon_seed/anon_source_path requires EE_RUNNER_BIN or EE_RUNNER" >&2; return 1; fi
}
kit_lib() {
    _kl_n=$1 _kl_w=${2:-}
    _kl_lo=$(printf '%s' "$_kl_n" | tr '[:upper:]' '[:lower:]'); _kl_up=$(printf '%s' "$_kl_n" | tr '[:lower:]' '[:upper:]')
    for _kl_d in ${EE_KIT_LIBS:-}; do
        for _kl_c in "$_kl_d/$_kl_n" "$_kl_d/$_kl_lo" "$_kl_d/$_kl_up"; do
            if [ -f "$_kl_c" ] && { [ -z "$_kl_w" ] || "$HOST_TOOL" verify-sha256 "$_kl_w" "$(tool_path "$_kl_c")" >/dev/null 2>&1; }; then resolve_tool "$_kl_c"; return 0; fi
        done
    done
    return 1
}
resolve_link_inputs() {
    _rli=; [ "$1" = "-" ] && { printf '\n'; return 0; }
    eval "set -- $1"
    for _ri in "$@"; do
        case "$_ri" in
            kit:*) _rr=${_ri#kit:}; _kn=${_rr%:*}; _ks=${_rr##*:}
                _kp=$(kit_lib "$_kn" "$_ks") || { printf 'error: required SDK link input missing or wrong digest: %s\n' "$_kn" >&2; return 1; }
                _rli="${_rli:+$_rli }$(sh_quote "$_kp")" ;;
            repo:*) _rli="${_rli:+$_rli }$(sh_quote "$ROOT/${_ri#repo:}")" ;;
        esac
    done
    printf '%s\n' "$_rli"
}
program_flat_info() {
    while IFS="$TAB" read -r _pc _pv _ps _pf _prest; do
        case "$_pc" in ''|'#'*|component) continue ;; esac
        [ "$_pc" = "$1" ] && { printf '%s\t%s\n' "$_pv" "$_pf"; return 0; }
    done < "$LINK_DIR/programs.tsv"
    printf '%s_EXE\t0\n' "$1"
}
extract_assets() {
    [ -r "$CONFIG_DIR/assets.tsv" ] || return 0
    exec 3< "$CONFIG_DIR/assets.tsv"
    while IFS="$TAB" read -r _inc _sym _unit _prog _addr _size _sec _sha _fmt _layout <&3; do
        case "$_inc" in ''|'#'*|include) continue ;; esac
        [ -n "$ONLY" ] && [ "$ONLY" != "$_prog" ] && continue
        _raw="$BUILD_DIR/assets/$_inc.bin" _gen="$BUILD_DIR/generated/$_inc"
        [ -f "$_raw" ] && [ -s "$_gen" ] && "$HOST_TOOL" verify-sha256 "$_sha" "$(tool_path "$_raw")" >/dev/null 2>&1 && continue
        _fi=$(program_flat_info "$_prog"); _evar=${_fi%%"$TAB"*} _fbase=${_fi#*"$TAB"}; eval "_exe=\${${_evar}-}"
        [ -r "$_exe" ] || { exec 3<&-; echo "error: missing ${_evar} for $_inc" >&2; return 1; }
        mkdir -p "$(dirname "$_raw")" "$(dirname "$_gen")"
        "$HOST_TOOL" extract-asset "$(tool_path "$_exe")" "$_fbase" "$_addr" "$_size" "$_sha" "$_layout" "$(tool_path "$_raw")" "$(tool_path "$_gen")" || { exec 3<&-; return 1; }
    done
    exec 3<&-
}
build_vu_includes() {
    [ -r "$LINK_DIR/vu_includes.tsv" ] || return 0
    exec 3< "$LINK_DIR/vu_includes.tsv"
    while IFS="$TAB" read -r _vi _vc _vu _vm _vs _vinc _vf _vcol _vl _vsd _vmu _vad <&3; do
        case "$_vi" in ''|'#'*|idx) continue ;; esac
        [ -n "$ONLY" ] && [ "$_vc" != "-" ] && [ "$ONLY" != "$_vc" ] && continue
        _vb="$BUILD_DIR/generated/_vu_inc_${_vi}.bin" _vo="$BUILD_DIR/generated/$_vinc"; mkdir -p "$(dirname "$_vo")"
        if [ "$_vm" != "-" ]; then run_vu_as --unit "$_vu" --mpg "$_vm" -o "$_vb" "$ROOT/$_vs" || { exec 3<&-; return 1; }
        else run_vu_as --unit "$_vu" -o "$_vb" "$ROOT/$_vs" || { exec 3<&-; return 1; }; fi
        "$HOST_TOOL" vu-include "$(tool_path "$_vb")" "$(tool_path "$_vo")" "$_vf" "$_vcol" "$_vs" "$_vl" "$_vsd" "$_vmu" "$_vad" || { exec 3<&-; return 1; }
    done
    exec 3<&-
}
build_unit() {
    printf '%s\n' "$1" | {
        IFS="$TAB" read -r _no _comp _kind _slot _src _meta _cargs _incs _cc1 _as _eh
        _obj="$BUILD_DIR/obj/${_no}.o"; _ca=; [ "$_cargs" != "-" ] && _ca=$_cargs; _aa=; [ "$_as" != "-" ] && _aa=$_as; _ia=
        if [ "$_incs" != "-" ]; then
            eval "set -- $_incs"
            for _d in "$@"; do
                if [ "$_d" = "build/" ]; then _ia="$_ia $GEN_INC_Q"
                else case "$_d" in *"'"*) _ia="$_ia -I${ROOT_Q}/$(sh_quote "$_d")" ;; *) _ia="$_ia -I${ROOT_Q}/'$_d'" ;; esac; fi
            done
        fi
        case "$_kind" in
            collect2) asm_obj "$_slot" "$_aa" "$ROOT/$_src" "$_obj" 0 ;;
            vu) eval "set -- $_meta"; _vb="$BUILD_DIR/tmp/${_no}.vu.bin" _vs="$BUILD_DIR/tmp/${_no}.vu.s"
                if [ "$2" != "-" ]; then run_vu_as --unit "$1" --mpg "$2" -o "$_vb" "$ROOT/$_src"; else run_vu_as --unit "$1" -o "$_vb" "$ROOT/$_src"; fi
                "$HOST_TOOL" vu-obj-s "$(tool_path "$_vb")" "$(tool_path "$_vs")" "$3" "$4" "$5" "$6" "$7" "$8" "$9" "${10}" "${11}"
                asm_obj "$_slot" "$_aa" "$_vs" "$_obj" 0 ;;
            asm_s) eval "set -- $_meta"; _pre="$BUILD_DIR/tmp/${_no}.s"
                "$HOST_TOOL" prep-ee-asm "$1" "$2" "$(tool_path "$ROOT/$_src")" "$(tool_path "$_pre")"; asm_obj "$_slot" "$_aa" "$_pre" "$_obj" 0 ;;
            asm_S) _pre="$BUILD_DIR/tmp/${_no}.s"; _cpp=$(slot_tool "$_slot" CPP); eval "set -- $_ca $_ia $GEN_INC_Q $_kit_inc_q"
                if [ -n "$_cpp" ]; then run_tool "$_cpp" "$@" -E "$ROOT/$_src" -o "$_pre"; else run_tool "$(req_tool "$_slot" CC)" -x assembler-with-cpp "$@" -E "$ROOT/$_src" -o "$_pre"; fi
                eval "set -- $_meta"; "$HOST_TOOL" prep-ee-asm "$1" "$2" "$(tool_path "$_pre")" "$(tool_path "$_pre.tmp")" && mv "$_pre.tmp" "$_pre"
                asm_obj "$_slot" "$_aa" "$_pre" "$_obj" 0 ;;
            cc_staged) eval "set -- $_meta"; _role=$1 _fer=$2 _lx=$3 _pe=$4 _pa=$5 _sd=${6:-} _vp=${7:-}
                _ccb=$(req_tool "$_slot" "$_role") _feb=$(slot_tool "$_slot" "$_fer") _asb=$(slot_tool "$_slot" AS)
                _pre="$BUILD_DIR/tmp/${_no}.${_pe}" _asm="$BUILD_DIR/tmp/${_no}.s"; eval "set -- $_ca $_ia $GEN_INC_Q $_kit_inc_q"
                if [ -n "$_sd" ] || [ -n "$_vp" ]; then
                    if [ -n "$_asb" ]; then run_tool_seeded "$_sd" "$_vp" "$_ccb" -S -x "$_lx" "$@" "$ROOT/$_src" -o "$_asm"; asm_obj "$_slot" "$_aa" "$_asm" "$_obj" "$_pa"
                    else run_tool_seeded "$_sd" "$_vp" "$_ccb" -c -x "$_lx" "$@" "$ROOT/$_src" -o "$_obj"; fi
                elif [ -n "$_feb" ]; then
                    run_tool "$_ccb" -E -x "$_lx" "$@" "$ROOT/$_src" -o "$_pre"
                    [ "$_lx" = "c++" ] && "$HOST_TOOL" prep-cxx-ii "$(tool_path "$_pre")"
                    _c1=; [ "$_cc1" != "-" ] && _c1=$_cc1; eval "set -- $_c1"; run_tool "$_feb" "$@" "$_pre" -o "$_asm"
                    asm_obj "$_slot" "$_aa" "$_asm" "$_obj" "$_pa"
                elif [ -n "$_asb" ]; then run_tool "$_ccb" -S -x "$_lx" "$@" "$ROOT/$_src" -o "$_asm"; asm_obj "$_slot" "$_aa" "$_asm" "$_obj" "$_pa"
                else run_tool "$_ccb" -c -x "$_lx" "$@" "$ROOT/$_src" -o "$_obj"; fi ;;
            cc_direct) eval "set -- $_meta"; _role=$1 _lx=$2 _sd=${3:-} _vp=${4:-}; _ccb=$(req_tool "$_slot" "$_role"); eval "set -- $_ca $_ia $GEN_INC_Q $_kit_inc_q"
                if [ -n "$_sd" ] || [ -n "$_vp" ]; then run_tool_seeded "$_sd" "$_vp" "$_ccb" -x "$_lx" "$@" -c "$ROOT/$_src" -o "$_obj"
                else run_tool "$_ccb" -x "$_lx" "$@" -c "$ROOT/$_src" -o "$_obj"; fi ;;
            iop_asm_s) asm_obj "$_slot" "$_aa" "$ROOT/$_src" "$_obj" 0 ;;
            iop_asm_S) _pre="$BUILD_DIR/tmp/${_no}.s"; _cpp=$(slot_tool "$_slot" CPP); eval "set -- $_ca $_ia $GEN_INC_Q $_kit_inc_q"
                if [ -n "$_cpp" ]; then run_tool "$_cpp" -lang-asm -nostdinc -D__ASSEMBLY__ "$@" "$ROOT/$_src" -o "$_pre"
                else run_tool "$(req_tool "$_slot" CC)" -x assembler-with-cpp -nostdinc -D__ASSEMBLY__ "$@" -E "$ROOT/$_src" -o "$_pre"; fi
                asm_obj "$_slot" "$_aa" "$_pre" "$_obj" 0 ;;
            iop_c) _cppb=$(slot_tool "$_slot" CPP) _c1b=$(slot_tool "$_slot" CC1) _asb=$(slot_tool "$_slot" AS)
                _pre="$BUILD_DIR/tmp/${_no}.i" _asm="$BUILD_DIR/tmp/${_no}.s"; _cp=; [ "$_meta" != "-" ] && _cp=$_meta
                if [ -n "$_cppb" ] && [ -n "$_c1b" ]; then
                    _gi=; _gd="$(tool_path "$(dirname -- "$_cppb")/include")"; [ -d "$_gd" ] && _gi=$(sh_quote "-I$_gd")
                    eval "set -- -lang-c -nostdinc $_ia $GEN_INC_Q $_kit_inc_q $_gi -D__GNUC__=2 -D__GNUC_MINOR__=8 -Dmips -DMIPSEL -DR3000 -D_mips -D_MIPSEL -D__mips__ -D__MIPSEL__ -D__R3000__ -D_SOFT_FLOAT $_cp"
                    run_tool "$_cppb" "$@" "$ROOT/$_src" -o "$_pre"
                    _c1=; [ "$_cc1" != "-" ] && _c1=$_cc1; eval "set -- $_c1"
                    run_tool "$_c1b" "$_pre" "$@" -o "$_asm"
                    asm_obj "$_slot" "$_aa" "$_asm" "$_obj" 0
                else
                    _ccb=$(req_tool "$_slot" CC); eval "set -- $_ca $_ia $GEN_INC_Q $_kit_inc_q"
                    if [ -n "$_asb" ]; then run_tool "$_ccb" -S -nostdinc "$@" "$ROOT/$_src" -o "$_asm"; asm_obj "$_slot" "$_aa" "$_asm" "$_obj" 0
                    else run_tool "$_ccb" -c -nostdinc "$@" "$ROOT/$_src" -o "$_obj"; fi
                fi ;;
            *) echo "error: unknown unit kind $_kind" >&2; return 1 ;;
        esac
        if [ "$_eh" != "-" ]; then eval "set -- $_eh"; "$HOST_TOOL" omit-eh "$(tool_path "$_obj")" "$@"; fi
    }
}
warm_tool_cache "${EE_CC:-}" "${EE_CXX:-}" "${EE_CPP:-}" "${EE_CC1:-}" "${EE_CC1PLUS:-}" "${EE_AS:-}" "${EE_LD:-}" "${EE_CORE_EU_CC:-}" "${EE_CORE_EU_CXX:-}" "${EE_CORE_EU_CPP:-}" "${EE_CORE_EU_CC1:-}" "${EE_CORE_EU_CC1PLUS:-}" "${EE_CORE_EU_AS:-}" "${EE_CORE_EU_LD:-}" "${EE_CORE_JP_CC:-}" "${EE_CORE_JP_CXX:-}" "${EE_CORE_JP_CPP:-}" "${EE_CORE_JP_CC1:-}" "${EE_CORE_JP_CC1PLUS:-}" "${EE_CORE_JP_AS:-}" "${EE_CORE_JP_LD:-}" "${EE_CORE_US_CC:-}" "${EE_CORE_US_CXX:-}" "${EE_CORE_US_CPP:-}" "${EE_CORE_US_CC1:-}" "${EE_CORE_US_CC1PLUS:-}" "${EE_CORE_US_AS:-}" "${EE_CORE_US_LD:-}" "${EE_IOP_CC:-}" "${EE_IOP_CXX:-}" "${EE_IOP_CPP:-}" "${EE_IOP_CC1:-}" "${EE_IOP_CC1PLUS:-}" "${EE_IOP_AS:-}" "${EE_IOP_LD:-}" "${EE_LOADER_CC:-}" "${EE_LOADER_CXX:-}" "${EE_LOADER_CPP:-}" "${EE_LOADER_CC1:-}" "${EE_LOADER_CC1PLUS:-}" "${EE_LOADER_AS:-}" "${EE_LOADER_LD:-}" "${EE_OBJCOPY:-}" "${EE_STRIP:-}"
extract_assets
build_vu_includes
_ulist="$BUILD_DIR/tmp/units.run"
awk -F '\t' -v only="$ONLY" 'NR>1 && $1!="" && substr($1,1,1)!="#" && (only=="" || $2==only)' "$LINK_DIR/units.tsv" > "$_ulist"
run_parallel_jobs "$JOBS" "$_ulist" build_unit; rm -f "$_ulist"; VERIFIED=0
exec 3< "$LINK_DIR/programs.tsv"
while IFS="$TAB" read -r _pc _pevar _pslot _pfbase _pflat _pstrip _pcyc _psmall _pldf _pasf _pcom _plead _pobjs _parch _ptrail _pout _psha <&3; do
    case "$_pc" in ''|'#'*|component) continue ;; esac
    [ -n "$ONLY" ] && [ "$ONLY" != "$_pc" ] && continue
    _lead_q=$(resolve_link_inputs "$_plead"); _arch_q=$(resolve_link_inputs "$_parch"); _trail_q=$(resolve_link_inputs "$_ptrail")
    _objs_eff=; [ "$_pobjs" != "-" ] && _objs_eff=$_pobjs
    if [ "$_pflat" = "irx" ]; then
        _out="$BUILD_DIR/out/$_pout"; mkdir -p "$(dirname "$_out")"
        (cd "$BUILD_DIR" && eval "set -- $_lead_q $_objs_eff $_arch_q $_trail_q" && "$HOST_TOOL" link-irx "$(tool_path "$LINK_DIR/${_pc}.irx.tsv")" "$(tool_path "$_out")" "$@")
    else
    _ld_raw=$(slot_tool "$_pslot" LD); [ -n "$_ld_raw" ] || _ld_raw=${EE_LD:-}
    [ -n "$_ld_raw" ] || { exec 3<&-; echo "error: ${_pslot}_LD or EE_LD is required" >&2; exit 1; }
    _ld_bin=$(resolve_tool "$_ld_raw")
    if [ "$_pcom" != "-" ]; then
        eval "set -- $_pcom"; _cm_m=$1 _cm_c=$2 _cm_s=$3; _cm_asm="$BUILD_DIR/tmp/commons_${_pc}.s"
        (cd "$BUILD_DIR" && eval "set -- $_objs_eff $_arch_q" && "$HOST_TOOL" emit-commons-asm "$_cm_m" "$(tool_path "$LINK_DIR/${_pc}.commons.list")" "$_cm_c" "$_cm_s" "$(tool_path "$_cm_asm")" "$@")
        _asf=; [ "$_pasf" != "-" ] && _asf=$_pasf; asm_obj "$_pslot" "$_asf" "$_cm_asm" "$BUILD_DIR/obj/commons_${_pc}.o" 0
    fi
    _ld_args=; [ "$_psmall" != "-" ] && _ld_args="$_ld_args -G $_psmall"; [ "$_pldf" != "-" ] && _ld_args="$_ld_args $_pldf"
    _ld_args="$_ld_args -T $(sh_quote "$LINK_DIR/${_pc}.ld") -o $(sh_quote "out/${_pc}.elf") $_lead_q $_objs_eff"
    [ "$_pcom" != "-" ] && _ld_args="$_ld_args obj/commons_${_pc}.o"
    if [ -n "$_arch_q" ]; then
        if [ "$_pcyc" = "1" ]; then _ld_args="$_ld_args --start-group $_arch_q --end-group"; else _ld_args="$_ld_args $_arch_q"; fi
    fi
    (cd "$BUILD_DIR" && eval "set -- $_ld_args $_trail_q" && run_tool "$_ld_bin" "$@")
    _out="$BUILD_DIR/out/$_pout"; mkdir -p "$(dirname "$_out")"
    if [ "$_pflat" = "1" ]; then : "${EE_OBJCOPY:?EE_OBJCOPY is required for flat output}"; run_tool "$EE_OBJCOPY" -O binary "$BUILD_DIR/out/${_pc}.elf" "$_out"
    else cp "$BUILD_DIR/out/${_pc}.elf" "$_out"; fi
    if [ "$_pstrip" = "1" ] && [ -n "${EE_STRIP:-}" ]; then run_tool "$EE_STRIP" "$_out"; fi
    fi
    "$HOST_TOOL" verify-sha256 "$_psha" "$(tool_path "$_out")" || { exec 3<&-; echo "error: $_pc SHA-256 mismatch (expected $_psha)" >&2; exit 1; }
    VERIFIED=$((VERIFIED + 1))
done
exec 3<&-
[ "$VERIFIED" -gt 0 ] || { echo "error: no matching executable selected" >&2; exit 1; }
echo "build.sh: verified $VERIFIED executable(s)"

if [ -n "$REPORT_DIR" ]; then
    if [ "$VERIFIED" -eq 29 ]; then
        for _repstem in 'usa-v1.10' 'japan-v1.01' 'europe-v2.00'; do
            _rep="$CONFIG_DIR/reports/${_repstem}.json"
            if [ -f "$_rep" ]; then
                mkdir -p "$REPORT_DIR"
                cp "$_rep" "$REPORT_DIR/${_repstem}.json"
                echo "  committed report: $REPORT_DIR/${_repstem}.json"
            fi
        done
    else
        echo "  committed reports not copied: only $VERIFIED of 29 executables verified"
    fi
fi
