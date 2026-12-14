#!/usr/bin/env bash
# Build only. Do not treat a successful link as an ISA test.
set -euo pipefail
cd "$(dirname "$0")/../am-kernels/tests/cpu-tests"
[[ ${STUDYLAB_PROJECT:-} == ysyx && -f ${AM_HOME:-}/Makefile ]] || {
  echo 'Use the ysyx sandbox with AM_HOME set.' >&2
  exit 2
}
export CFLAGS=-ffreestanding
prefix=riscv64-unknown-elf-
"${prefix}gcc" --version | head -1
if (( $# == 0 )); then set -- dummy add wrong; fi
if [[ $1 == --all ]]; then
  set -- tests/*.c
fi
mk=$(mktemp)
trap 'rm -f "$mk"' EXIT
for test in "$@"; do
  name=${test#tests/}
  name=${name%.c}
  [[ $name =~ ^[a-zA-Z0-9_-]+$ && -f tests/$name.c ]] || {
    echo "Unknown cpu-test: $test" >&2
    exit 2
  }
  printf 'NAME = %s\nSRCS = tests/%s.c\ninclude $(AM_HOME)/Makefile\n' "$name" "$name" > "$mk"
  make -s -f "$mk" ARCH=riscv32-nemu CROSS_COMPILE="$prefix" image
  image=build/$name-riscv32-nemu
  for ext in elf bin txt; do test -s "$image.$ext"; done
  echo "BUILT $image.bin"
done
