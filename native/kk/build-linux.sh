#!/bin/sh
# Builds native/kk/out/linux/010051C0134F8000.so for desktop Eden Duo (Linux x86_64), then loads it
# against a host without a game (test_load.cpp). EDEN_SRC is a checkout of eden-duo.
set -e
cd "$(dirname "$0")"
INC="${EDEN_SRC:+$EDEN_SRC/src}"; INC="${INC:-eden}"
CXX="${CXX:-g++}"; B=$(mktemp -d); mkdir -p out/linux
printf '{ global: eden_dsmod_get_module; eden_dsmod_get_extensions; local: *; };\n' > "$B/exports"
"$CXX" -O2 -std=c++20 -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -Wall -Wextra -Wno-unused-function \
  -ffile-prefix-map="$PWD"=. -I. -I"$INC" -shared -static-libstdc++ -static-libgcc \
  -Wl,--no-undefined -Wl,--version-script="$B/exports" -o "$B/010051C0134F8000.so" \
  kk_module.cpp kk_assets.cpp third_party/bc_decoder/bc_decoder.cpp
strip --strip-all "$B/010051C0134F8000.so"
"$CXX" -std=c++20 -I"$INC" test_load.cpp -o "$B/test" -ldl
"$B/test" "$B/010051C0134F8000.so" | tail -1
cp "$B/010051C0134F8000.so" out/linux/
rm -rf "$B"
echo "built out/linux/010051C0134F8000.so"
