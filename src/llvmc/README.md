# LLVM-C Compatible Backend for Stogir (Written in Coil)

A drop-in LLVM-C (`libLLVM.a`, `libLLVM.dylib`, and `llvm-config`) implementation
written entirely in Coil on top of this repository's rules (`translate/`), which
make Stogir's code of LLVM IR, and Stogir's in-process JIT loader. The rules ask
for the IR by the same LLVM C API as LLVM's own library has, and here it is this
library that answers. Projects that compile against standard `<llvm-c/*.h>` headers can
link against this library instead of upstream LLVM for dramatically faster AOT
and JIT compile times.

## Build the SDK

```sh
python3 tools/llvmc.py --opt O1
```

This builds `out/llvm-c-sdk/`:

- `lib/libLLVM.a` (and symlink `libLLVM-C.a`)
- `lib/libLLVM.dylib` (or `.so` on Linux, plus `libLLVM-C.dylib`)
- `bin/llvm-config` — a drop-in `llvm-config` pointing to standard `<llvm-c/*.h>`
  headers and Stogir's libraries

For fast local iteration during development, pass `--opt O0 --no-shared`.

## Using with existing LLVM-C projects

Put `out/llvm-c-sdk/bin` first on `PATH` (or point `LLVM_CONFIG` to
`out/llvm-c-sdk/bin/llvm-config`):

```sh
SDK="$(pwd)/out/llvm-c-sdk"
cc -std=c11 $("$SDK/bin/llvm-config" --cflags) my_compiler.c \
   $("$SDK/bin/llvm-config" --libs --system-libs) -o my_compiler
```

Or with dynamic linking (`--link-shared`):

```sh
cc -std=c11 $("$SDK/bin/llvm-config" --cflags) my_compiler.c \
   $("$SDK/bin/llvm-config" --ldflags --libs --link-shared --system-libs) -o my_compiler
```

## Architecture

Everything lives in `src/llvmc/`, with `src/shared.coil` to put it together with the rules, and is written in Coil:

| Module | Role |
| --- | --- |
| `enums.coil` | Exact numeric values for all LLVM-C 23 enums and attribute kind IDs |
| `ir.coil` | In-memory LLVM IR model with context-interned structural types, value/use tracking, basic blocks, globals, metadata, and attributes |
| `datalayout.coil` | Full LLVM DataLayout parser and ABI/store/bit size, alignment, and struct offset engine |
| `print.coil` | Canonical textual LLVM IR printer (`LLVMPrintModuleToString`, `LLVMPrintValueToString`, `LLVMPrintTypeToString`) |
| `verify.coil` | Module and function verifier (`LLVMVerifyModule`, `LLVMVerifyFunction`) |
| `compile.coil` | Object files (`LLVMTargetMachineEmitToFile` / `EmitToMemoryBuffer`) and code in this process (MCJIT and ORC's `LLJIT`), both by `src/compile.coil`, the same as the command `stogir-llvm` |
| `process.coil` | What the rules made, put in this process: its parts, what it needs from outside, and what is called before and after it |
| `intrinsics.coil` | What intrinsics take and give, by name |
| `debug-nodes.coil` | The nodes of debugging information: tags, shapes, expressions |
| `bitcode.coil`, `parse.coil` | Readers of bitcode and of LLVM IR as text. What is not read yet is an error that says so |
| `api_core.coil` | `Core.h` context, module, type, value, constant, global, function, basic block, attribute, metadata, memory buffer, and pass manager exports |
| `api_builder.coil` | `LLVMBuild*` IRBuilder exports with constant folding and both opaque-pointer (`*2`) and legacy typed-pointer support |
| `api_target.coil` | `Target.h`, `TargetMachine.h`, `Analysis.h`, `Transforms/PassBuilder.h`, `Linker.h`, `Comdat.h`, `Error.h`, `Support.h`, `BitWriter.h`, and all 20 target initializers |
| `api_jit.coil` | `ExecutionEngine.h`, `Orc.h`, and `LLJIT.h` exports including `IRTransformLayer` callbacks, resource trackers and custom definition generators. `STOGIR_JIT_LEVEL=0\|1\|2` in the environment sets the level of everything that is JIT-compiled |
| `api_debug.coil` | `DebugInfo.h` (`DIBuilder`) exports |
| `api_compat.coil` | Extended `Core.h`, `DebugInfo.h`, `BitReader.h`, `IRReader.h`, `Orc.h`, `OrcEE.h`, `Object.h`, `Disassembler.h`, and `Remarks.h` exports completing 100% LLVM 23 C API symbol coverage |
| `lib.coil` | Library entry module exporting all symbols |

## What it does not do

- It makes code for the machine it runs on, and for no other.
- Assembly as text (`LLVMAssemblyFile`), and inline assembly with AVX or AVX-512
  instructions, are errors that say so.

## Tests

```sh
python3 tools/llvmc.py --no-shared
python3 test/llvmc/check.py                      # needs LLVM's own library as well, which has to say the same
python3 test/llvmc/switch.py LIBRARY             # the cases of a switch, asked of a shared library

# How fast it compiles: 200 functions, about 10,000 instructions
SDK="$(pwd)/out/llvm-c-sdk"
cc -O2 -std=c11 $("$SDK/bin/llvm-config" --cflags) test/llvmc/speed.c \
   $("$SDK/bin/llvm-config" --libs --system-libs) -o out/llvmc-speed
out/llvmc-speed 200
```
