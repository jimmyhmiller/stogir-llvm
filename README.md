# stogir-llvm

LLVM IR in, an object file out, with [Stogir](https://github.com/jimmyhmiller/coil-stogir-declarative)
as the optimizer and code generator in place of LLVM's. For any compiler that can
write bitcode, textual IR, or has an LLVM module in memory.

```sh
git clone --recurse-submodules <this repository>
./build.sh                                  # needs Coil 0.2.1 and LLVM 23; LLVM_CONFIG picks which
out/stogir-llvm -O2 --time in.bc -o out.o   # or .ll, or - for standard input
```

LLVM is used to read the IR and to assemble inline assembly. It has to be version 23
or newer, and at least as new as the one that wrote the bitcode. Bitcode that Zig
writes itself (`-femit-llvm-bc`, `--verbose-llvm-bc`) is taken as it is.

A compiler that is linked with LLVM's own library can have Stogir's instead, with no
change to it: [src/llvmc](src/llvmc/README.md) is the LLVM C API written in Coil, on the
same rules, for ahead-of-time and in-process use. `python3 tools/llvmc.py` makes it.

As a library, [stogir_llvm.h](include/stogir_llvm.h) takes a module or its bytes
and gives the bytes of an object file.

## What it takes

Objects are for macOS on arm64 and Linux on x86-64, each built on a machine of its
kind. IR with something Stogir has no translation for is refused, and what that is
is listed; nothing is left out silently. Known to be missing:

* C++ exceptions. Rust's unwinding works.
* `tailcc` and `preserve_nonecc` between modules, and on arm64 `preserve_mostcc` functions
  that others call: LLVM's code for these differs from Stogir's. `--own-conventions` says that
  Stogir compiles every module that has them, and takes them.
* Stack protectors. `--ignore-stack-protector` compiles without them.

## Tests

`python3 test/check.py` compiles C, C++, Zig and Rust programs from their
compilers' IR and compares what they print with the compilers' own builds.

`python3 test/vector_ops.py` compares every operation on whole vectors with clang's
answers, and with `--count` how many instructions each takes.
