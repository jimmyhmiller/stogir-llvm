# Wrapping the LLVM C API: a plan

The aim: a compiler that already makes its objects through LLVM's C API gets
Stogir's code instead, with no change to its source, or with one line.

## Where compilers hand LLVM the module

Nearly every frontend that uses the C API ends in one of two calls:

- `LLVMTargetMachineEmitToFile(tm, module, path, LLVMObjectFile, &error)`
- `LLVMTargetMachineEmitToMemoryBuffer(tm, module, LLVMObjectFile, &error, &buffer)`

Before that, most run LLVM's optimizer with `LLVMRunPasses(module, "default<O3>", tm, options)`.
The target machine comes from `LLVMCreateTargetMachine(target, triple, cpu, features, level, reloc, model)`.

Those four are the whole surface. The rest of the C API builds IR, and Stogir
reads IR already (`stogir_llvm_compile_module`).

What is known of real frontends here:
- **rustc** goes through its own C++ (`LLVMRustWriteOutputFile` in `librustc_driver`,
  calling `TargetMachine::addPassesToEmitFile` through its vtable). It never calls the
  two C functions. Rust stays on the bitcode route already in use
  (`-Csave-temps`, fat LTO, link line replayed).
- **Roc** (inkwell, the C API, LLVM linked statically) and **Zig** (its own C++
  `ZigLLVMTargetMachineEmitToFile`, LLVM static) need a relink or a source line, not a preload.
- **Blood** writes `.ll` and calls clang. It needs nothing: the IR route is already right.
- Crystal, Odin, Inko and Pony use the C API, mostly with a shared libLLVM. They are
  where a preloaded wrapper works unchanged. None of them is built here yet.

## The wrapper

One library, `libstogir_llvm_wrap`, defines the four functions above, with LLVM's
own signatures:

1. **`LLVMCreateTargetMachine`**: call the real one, and remember the level, the
   relocation model and the code model against the machine it returns. The C API
   cannot ask a machine for its level afterwards.
2. **`LLVMRunPasses`**: with `STOGIR_OPTIMIZE=stogir` (the default), run only what
   is needed to be right. Coroutine lowering (`coro-early`, `coro-split`, `coro-cleanup`)
   and `always-inline` stay. Everything else is left to Stogir, which is where the
   compile time is saved. The pass string and options skipped are remembered against
   the module, for the fallback in step 3. With `STOGIR_OPTIMIZE=llvm`, pass it all through.
3. **`LLVMTargetMachineEmitTo{File,MemoryBuffer}`** with `LLVMObjectFile`: take the
   triple, CPU and features from the machine (`LLVMGetTargetMachineTriple`,
   `...CPU`, `...FeatureString`), the level remembered in step 1, and compile with
   `stogir_llvm_compile_module`. That function changes the module, so it works on
   `LLVMCloneModule(module)`.
   - If Stogir refuses (x86_fp80, a stack protector, a triple it has no backend for),
     first run on the original module the passes step 2 skipped, with the pass string
     and options remembered for it. Then call the real function on that module.
     Otherwise an -O3 build would get LLVM's code generator on a module that was never
     optimized.
   - Every fallback says on stderr which function or module was refused and why. That
     is the default, not only under `STOGIR_VERBOSE`. A refusal is never silent.
   - Assembly output (`LLVMAssemblyFile`) always goes to LLVM.

Real functions are found with `dlsym(RTLD_NEXT, ...)` when preloaded, and through
`--wrap=` (`__real_LLVMTargetMachineEmitToFile`) when linked statically.

## Three ways in

- **Preload** (shared libLLVM): `LD_PRELOAD=libstogir_llvm_wrap.so crystal build ...`.
  Calls from the frontend into libLLVM are interposed. Calls inside libLLVM are not,
  which does not matter: no frontend's emit call starts inside libLLVM.
- **Relink** (static LLVM): link the frontend with
  `-Wl,--wrap=LLVMTargetMachineEmitToFile,--wrap=LLVMTargetMachineEmitToMemoryBuffer,...`
  and the static wrapper. For Roc this is one `RUSTFLAGS` line on its build.
- **Source**: where a frontend has its own C++ emit (Zig), one call replaced by
  `stogir_llvm_compile_module`. That is the existing library API, unchanged.

## Order of work

1. The wrapper for the emit functions, with fallback and the clone. Test it with
   a small C program that builds a module with the C API and emits it both ways,
   comparing outputs. The same program goes into `test/check.py`.
2. `LLVMCreateTargetMachine` and the level. The `LLVMRunPasses` filter, measured
   with and without: the compile-time gain is the point of the exercise.
3. Roc through `--wrap`, against the Roc IR results already gathered on the Mac.
4. One shared-libLLVM frontend (Crystal or Odin) through the preload, as the
   no-change case, measured like every other program here.

## Open questions

- Whether a frontend's own pass pipeline assumes something only LLVM's optimizer
  provides. Known so far: coroutines. To be found per frontend in step 4.
- Threads: frontends that emit modules on several threads at once (rustc does;
  Crystal can) need `stogir_llvm_compile_module` to be safe to call concurrently.
  The library's `threads` option is within one module. Concurrent calls are untested.
