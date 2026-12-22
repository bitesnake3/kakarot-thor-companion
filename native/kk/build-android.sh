#!/bin/sh
# Builds native/kk/out/010051C0134F8000.so for the AYN Thor (Android arm64) with the NDK in $NDK.
# The Eden module headers are copied into eden/ by the PC runner (kk-module mode); EDEN_SRC overrides.
set -e
cd "$(dirname "$0")"
T="$NDK/bin"; [ -d "$NDK/toolchains" ] && T="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
INC="${EDEN_SRC:+$EDEN_SRC/src}"; INC="${INC:-eden}"
B=$(mktemp -d)
"$T/aarch64-linux-android24-clang++" -O2 -std=c++20 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden \
  -Wall -Wextra -Wno-unused-function -ffile-prefix-map="$PWD"=. -I. -I"$INC" -shared -static-libstdc++ \
  -Wl,--no-undefined -Wl,--exclude-libs,ALL -o "$B/010051C0134F8000.so" \
  kk_module.cpp kk_assets.cpp third_party/bc_decoder/bc_decoder.cpp
"$T/llvm-strip" --strip-all "$B/010051C0134F8000.so"
mkdir -p out
cp "$B/010051C0134F8000.so" out/
rm -rf "$B"
echo "built out/010051C0134F8000.so"
