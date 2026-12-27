#!/bin/bash
# Из корня проекта: ZIG=/путь/zig bash tools/unreal/drive_wasm.sh каталог-для-сборки
set -eu
dst="${1:?Нужен каталог сборки}"
mkdir -p "$dst"
compiler="${ZIG:-zig}"
"$compiler" c++ -std=c++20 -target wasm32-wasi -O3 -DNDEBUG -fno-exceptions -fno-rtti -fno-c++-static-destructors -c unreal/Tests/DrivePreview.cpp -o "$dst/drive.o"
"$compiler" wasm-ld --no-entry --export=__wasm_call_ctors --export=buffer --export=loadCity --export=loadBody --export=impact --export=repair --export=choose --export=drive --export=wheelPlan --export=wheelShot --export-memory --strip-all --allow-undefined "$dst/drive.o" -o "$dst/drive.wasm"
