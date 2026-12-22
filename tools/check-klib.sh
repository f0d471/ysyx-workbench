#!/usr/bin/env bash
# Compare the same fixed inputs against libc and AM; do not link libc's
# string routines as the tested implementation.
set -euo pipefail
test "$STUDYLAB_PROJECT" = ysyx
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
flags=(-O2 -fno-builtin -ffunction-sections -Wl,--gc-sections)
gcc "${flags[@]}" -DORACLE tools/klib-check.c -o "$tmp/oracle"
"$tmp/oracle"
echo 'libc PASS'
flags+=(-Iabstract-machine/am/include -Iabstract-machine/klib/include
        '-DARCH_H="arch/native.h"' -D__ISA_NATIVE__ -D__NATIVE_USE_KLIB__)
gcc "${flags[@]}" tools/klib-check.c abstract-machine/klib/src/{string,stdio}.c -o "$tmp/am"
"$tmp/am"
echo 'klib PASS'
