#!/bin/bash
# Build out/stogir-llvm, out/libstogir_llvm.a and the shared library.
# LLVM is the one `llvm-config` on PATH is of, or LLVM_CONFIG names; 21 or newer.
set -euo pipefail
cd "$(dirname "$0")"
if [[ -n ${LLVM_CONFIG:-} ]]; then PATH="$(dirname "$LLVM_CONFIG"):$PATH"; export PATH; fi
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
