#!/bin/sh
# Seq64: GNU make is not on this box (no root to install it). This runs the same recipes as host/Makefile's
# `test` and `test-san` targets (same compiler flags, same programs, same order, same log names).
#   ds-tools/run_host_tests.sh test|test-san
set -e
cd "$(dirname "$0")/../host"
FW=../firmware/src
OUT=../build/host-tests
H="-std=c11 -Wall -Wextra -Werror -O2 -I$FW -I."
S="-std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fsanitize-trap=undefined -I$FW -I."
mkdir -p $OUT/wav $OUT/logs
case "$1" in
  test) F="$H"; X="" ;;
  test-san) F="$S"; X="_san" ;;
  *) echo "usage: $0 test|test-san"; exit 2 ;;
esac
for t in test_fcore test_voice test_nav test_safety test_env test_tune test_preset test_drumstep test_seq64; do
  gcc $F $t.c -lm -o $OUT/$t$X
done
for t in test_fcore test_voice; do $OUT/$t$X $OUT/wav | tee $OUT/logs/$t$X.log; done
for t in test_nav test_safety test_env test_tune test_preset test_drumstep test_seq64; do $OUT/$t$X | tee $OUT/logs/$t$X.log; done
