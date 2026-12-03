#!/bin/sh
# build one board and print its 590 score: ./score.sh fm1 | ./score.sh smk37
set -e
cd "$(dirname "$0")"
common/sync.sh
export JIELI_TOOLCHAIN=${JIELI_TOOLCHAIN:-/home/box/.jieli/jieli-linux-toolchains-20260730.1}
if [ "$1" = smk37 ]; then (cd smk37 && AC79_SDK=$PWD/sdk-blobs ./build.sh --board smk37 --model elite) ; else (cd fm1 && AC79_SDK=$PWD/sdk-blobs ./build.sh); fi | tail -8
cd "$1" && python3 ds-tools/ref_score_tb303.py build/volt.dis
