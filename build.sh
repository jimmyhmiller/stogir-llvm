#!/bin/bash
# Build out/stogir-llvm, out/libstogir_llvm.a and the shared library.
# LLVM is the one `llvm-config` on PATH is of, or LLVM_CONFIG names; 23 or newer.
set -euo pipefail
cd "$(dirname "$0")"
# The first backend that has all that translate/ asks of it: vectors of 32 bytes, shifts
# lane by lane, BMI2, and the mends of all three. One before it would build in part, and
# make wrong code. One after it is taken.
needed=b01b9c20d977b18322dd406bf832012e2249de4f
if [[ -n ${LLVM_CONFIG:-} ]]; then PATH="$(dirname "$LLVM_CONFIG"):$PATH"; export PATH; fi
refuse() { echo "build.sh: $1" >&2; exit 1; }
[[ -e backend/.git ]] || refuse "backend/ is no checkout of the backend: run 'git submodule update --init'"
has="$(git -C backend rev-parse --short HEAD)"
git -C backend cat-file -e "$needed^{commit}" 2>/dev/null ||
  refuse "the backend in backend/ ($has) is too old, or has no history: $needed or a later one is needed, and is not known there. Run 'git submodule update --init'"
git -C backend merge-base --is-ancestor "$needed" HEAD ||
  refuse "the backend in backend/ ($has) is too old: it does not contain $needed, which this translator needs. Run 'git submodule update --init'"
include="$(llvm-config --includedir)"
export CPATH="$include" C_INCLUDE_PATH="$include"
if [[ $(uname) == Darwin ]]; then ext=dylib; SDKROOT="${SDKROOT:-$(xcrun --show-sdk-path)}"; export SDKROOT; else ext=so; fi
coil="${COIL:-coil}"
mkdir -p out
pids=()
"$coil" build src/main.coil --release -o out/stogir-llvm & pids+=($!)
"$coil" build src/library.coil --release --lib -o out/libstogir_llvm.a & pids+=($!)
"$coil" build src/library.coil --release --shared -o "out/libstogir_llvm.$ext" & pids+=($!)
for pid in "${pids[@]}"; do wait "$pid"; done
