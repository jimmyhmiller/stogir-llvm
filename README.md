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

As a library, [stogir_llvm.h](include/stogir_llvm.h) takes a module or its bytes
and gives the bytes of an object file.

## What it takes

Objects are for macOS on arm64 and Linux on x86-64, each built on a machine of its
kind. IR with something Stogir has no translation for is refused, and what that is
is listed; nothing is left out silently. Known to be missing:

* C++ exceptions. Rust's unwinding works.
* Stack protectors. `--ignore-stack-protector` compiles without them.
* `coldcc` calls through a pointer or to another module.
* Results of more values than there are registers to return them in: 8 integers and
  8 floating on arm64; 3 integers, 2 floating (3 for `fastcc`) and 4 vectors on x86-64.

## Tests

`python3 test/check.py` compiles C, C++, Zig and Rust programs from their
compilers' IR and compares what they print with the compilers' own builds.
