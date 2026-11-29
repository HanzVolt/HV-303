#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build HV-303 for one device or both. The FM-1 and SMK-37 Elite builds are two separate images.
#   ./build.sh [fm1|smk37|all]          (default: all)
#   JIELI_TOOLCHAIN  JieLi Linux toolchain (default: ~/.jieli/toolchain; get it with fm1/tools/get_toolchain.sh)
#   AC79_SDK         directory with the three AC79 SDK files named in README.md (default: ~/fw-AC79_AIoT_SDK)
# Output: fm1/build/volt.fwsc and smk37/build/volt-smk37-elite.fwsc (plus volt.bin / volt.dis).
set -e
cd "$(dirname "$0")"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
which="${1:-all}"
case "$which" in fm1|smk37|all) ;; *) echo "usage: $0 [fm1|smk37|all]"; exit 2;; esac
common/sync.sh      # generate the shared tables and copy the shared sources into both device trees
if [ "$which" = fm1 ] || [ "$which" = all ]; then (cd fm1 && ./build.sh); fi
if [ "$which" = smk37 ] || [ "$which" = all ]; then (cd smk37 && ./build.sh --board smk37 --model elite); fi
