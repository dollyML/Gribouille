#!/bin/sh
# Compile le moteur pour le site. Paquets Ubuntu : clang lld wasi-libc libc++-18-dev-wasm32 libc++abi-18-dev-wasm32 libclang-rt-18-dev-wasm32
set -e
cd "$(dirname "$0")"
out="${1:-../web/src/engine/engine.wasm}"
mkdir -p "$(dirname "$out")"
clang++-18 --target=wasm32-wasi -std=c++20 -O3 -msimd128 -flto -fno-exceptions -fno-rtti -Wall -Wextra \
  -mexec-model=reactor -Wl,--strip-all -Wl,--lto-O3 \
  raster.cpp pen.cpp look.cpp pose.cpp figure.cpp head.cpp clothes.cpp props.cpp habits.cpp duo.cpp words.cpp music.cpp critter.cpp critter_draw.cpp critter_wear.cpp missions.cpp together.cpp parcel.cpp brain.cpp wasm.cpp -o "$out"
