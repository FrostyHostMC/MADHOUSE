#!/bin/sh
# Builds MADDS4 for the PS5
set -e; cd "$(dirname "$0")"; C="$PS5_PAYLOAD_SDK/bin/prospero-clang"; B=${TMPDIR:-/tmp}/madds4-ps5; mkdir -p $B
for f in *.c; do $C -std=c11 -Wall -Wextra -O2 -I. -c -o $B/${f%.c}.o $f; done
$C -o madds4.elf $B/*.o -lScePad -lSceUserService -ldl; $PS5_PAYLOAD_SDK/bin/prospero-strip madds4.elf
