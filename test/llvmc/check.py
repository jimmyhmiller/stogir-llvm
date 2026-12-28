#!/usr/bin/env python3
"""What programs that use LLVM's C API get from Stogir's own library of it, which tools/llvmc.py makes.

    python3 tools/llvmc.py --no-shared && python3 test/llvmc/check.py

Each program of alike/ is built twice, with that library and with LLVM's own ($LLVM_CONFIG), and has to print the same.
"""
import concurrent.futures as futures
import os
import platform
import subprocess
import sys
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
sdk = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else here.parents[1] / "out/llvm-c-sdk"
config = os.environ.get("LLVM_CONFIG", "llvm-config")


def run(*command):
    r = subprocess.run([str(x) for x in command], capture_output=True, text=True, timeout=120)
    if r.returncode:
        raise RuntimeError(f"{' '.join(map(str, command))}\nexit {r.returncode}\n{r.stdout[-1500:]}{r.stderr[-1500:]}")
    return r.stdout


llvm = {x: run(config, f"--{x}").strip() for x in ("bindir", "includedir", "libdir", "ldflags", "libs")}
clang = os.environ.get("CLANG", f"{llvm['bindir']}/clang")
folder = Path(tempfile.mkdtemp(prefix="stogir-llvmc-"))
system = ["-lm"] + (["-ldl", "-lpthread"] if platform.system() == "Linux" else [])


def built(source, to, *libraries):
    run(clang, "-w", f"-I{llvm['includedir']}", source, *libraries, *system, "-o", folder / to)
    return folder / to


def suite():
    run(built(here / "suite.c", "suite", sdk / "lib/libLLVM.a"), folder / "suite.o")
    run(built(here / "suite-object.c", "suite-object", folder / "suite.o"))


def alike(source):
    given = [x for x in [source.with_suffix(".txt")] if x.exists()]
    ours = built(source, f"{source.stem}-ours", sdk / "lib/libLLVM.a")
    theirs = built(source, f"{source.stem}-llvm", *llvm["ldflags"].split(), *llvm["libs"].split(), f"-Wl,-rpath,{llvm['libdir']}")
    if source.stem == "sections":
        # LLVM's own JIT compiler crashes on this on a Mac, so what it does is known here.
        called = run(ours)
        assert called == "after first: 1\nafter last: 12\n", called
        given = [folder / "sections.o"]
    got, want = run(ours, *given), run(theirs, *given)
    apart = [f"{b}\n  not {a}" for a, b in zip(got.splitlines() + ["(nothing)"], want.splitlines() + ["(nothing)"]) if a != b]
    assert want and got == want, "LLVM says " + "\n".join(apart[:10])


jobs = {"suite": (suite,), **{x.stem: (alike, x) for x in sorted((here / "alike").glob("*.c"))}}
with futures.ThreadPoolExecutor(4) as crew:
    waiting = {crew.submit(f, *more): name for name, (f, *more) in jobs.items()}
    failed = 0
    for done in futures.as_completed(waiting):
        error = done.exception()
        failed += error is not None
        print("FAIL " if error else "ok   ", waiting[done], *([f"\n{error}"] if error else []), flush=True)
print(f"{failed} of {len(jobs)} failed; what they made is in {folder}" if failed else f"all {len(jobs)} pass")
sys.exit(failed != 0)
