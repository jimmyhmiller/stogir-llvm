"""Compile what clang, Zig and Rust say in LLVM IR, and compare what the programs
print with what each compiler's own code prints. Zig and Rust are left out, and
said to be, if they are not installed.

    python3 test/check.py
"""
import concurrent.futures as futures
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
tool = root / "out/stogir-llvm"
programs = root / "test/programs"
config = os.environ.get("LLVM_CONFIG", "llvm-config")
llvm = Path(subprocess.check_output([config, "--bindir"], text=True).strip())
# LLVM as some have it is without clang.
clang = os.environ.get("CLANG", str(llvm / "clang"))
folder = Path(tempfile.mkdtemp(prefix="stogir-llvm-"))


def run(*command, **more):
    r = subprocess.run([str(x) for x in command], capture_output=True, text=True, timeout=120, **more)
    if r.returncode:
        raise RuntimeError(f"{' '.join(map(str, command))}\n{r.stdout[-1500:]}{r.stderr[-1500:]}")
    return r.stdout


def c_like(source, level, raw):
    driver = clang + ("++" if source.suffix == ".cpp" else "")
    flags = ["-fno-exceptions"] if source.suffix == ".cpp" else []
    name = folder / f"{source.stem}{source.suffix[1:]}{level}{raw}"
    run(driver, *flags, "-O2", source, "-lm", "-o", f"{name}.want")
    run(driver, *flags, f"-O{level}", *(["-Xclang", "-disable-llvm-passes"] if raw and level != "0" else []),
        "-emit-llvm", "-S", source, "-o", f"{name}.ll")
    # With the stack probed, which Roc asks for and clang on a Mac cannot.
    text = Path(f"{name}.ll").read_text()
    Path(f"{name}.ll").write_text(re.sub(r"^(attributes #\d+ = \{)", r'\1 "probe-stack"="inline-asm" "stack-probe-size"="4096"', text, flags=re.M))
    run(tool, f"-O{level}", "--ignore-stack-protector", f"{name}.ll", "-o", f"{name}.o")
    run(driver, f"{name}.o", "-lm", "-o", f"{name}.got")
    assert run(f"{name}.got") == run(f"{name}.want")


def zig(source, level, mode):
    name = folder / f"{source.stem}{level}{mode}"
    name.mkdir()
    # Zig's object without its runtime, and libc's printf to say what came out.
    flags = ["-lc", "-O", mode, "-fstrip"]
    run("zig", "build-exe", source, *flags, f"-femit-bin={name}/want", cwd=name)
    run("zig", "build-obj", source, *flags, "-fno-emit-bin", f"-femit-llvm-bc={name}/in.bc", cwd=name)
    run(tool, f"-O{level}", "--ignore-stack-protector", name / "in.bc", "-o", name / "out.o")
    run(clang, name / "out.o", "-o", name / "got")
    assert run(name / "got") == run(name / "want")


def rust(source, level):
    name = folder / f"rust{level}"
    name.mkdir()
    flags = [source, "-Ccodegen-units=1", "-Cpanic=unwind", f"-Copt-level={level}"]
    run("rustc", *flags, "-o", name / "want", cwd=name)
    # rustc links; the crate's own object is ours in place of the one it made.
    line = run("rustc", *flags, "--print=link-args", "-Csave-temps", "-o", name / "theirs", cwd=name)
    [bitcode] = name.glob("theirs.words.*.no-opt.bc")
    [theirs] = name.glob("theirs.words.*.rcgu.o")
    run(tool, f"-O{level}", bitcode, "-o", theirs)
    command = [x for x in shlex.split(line.strip().splitlines()[-1]) if not re.match(r"^\w+=", x)]
    command[command.index("-o") + 1] = str(name / "got")
    run(*command, cwd=name)
    assert run(name / "got") == run(name / "want")


def library():
    flags = run(config, "--cflags", "--ldflags", "--libs").split()
    run(clang, root / "test/library.c", *flags, "-L", root / "out", "-lstogir_llvm", f"-Wl,-rpath,{root}/out",
        f"-Wl,-rpath,{llvm.parent}/lib", "-o", folder / "library")
    run(folder / "library", folder / "add.o", folder / "twice.o")
    (folder / "use.c").write_text("int add(int, int), twice(int);\nint main(void) { return twice(add(20, 1)) != 42; }\n")
    run(clang, folder / "use.c", folder / "add.o", folder / "twice.o", "-o", folder / "use")
    run(folder / "use")


def refused(ir, why):
    r = subprocess.run([tool, "-", "-o", folder / "refused.o"], input=ir, capture_output=True, text=True)
    assert r.returncode == 1 and why in r.stderr, r.stderr


here = run(clang, "-print-target-triple").strip()
other = "x86_64-unknown-linux-gnu" if here.startswith(("arm64", "aarch64")) else "aarch64-unknown-linux-gnu"
jobs = {"library": (library,),
        "refuses text that is no IR": (refused, "nonsense", "expected top-level entity"),
        "refuses another machine": (refused, f'target triple = "{other}"\n', "this build of Stogir is for"),
        "refuses a stack protector": (refused, "define void @f() ssp {\n ret void\n}\n", "attribute of a function")}
for source in sorted(programs.glob("*.c*")):
    for level, raw in [("0", True), ("2", True), ("2", False), ("3", True), ("s", True)]:
        jobs[f"{source.name} -O{level}{'' if raw else ' after LLVM'}"] = (c_like, source, level, raw)
if shutil.which("zig"):
    for source in sorted(programs.glob("*.zig")):
        for level, mode in [("0", "Debug"), ("2", "ReleaseSafe"), ("2", "ReleaseFast"), ("s", "ReleaseSmall")]:
            jobs[f"{source.name} {mode} -O{level}"] = (zig, source, level, mode)
else:
    print("left out: Zig is not installed")
if shutil.which("rustc"):
    for level in "02":
        jobs[f"words.rs -O{level}"] = (rust, programs / "words.rs", level)
else:
    print("left out: Rust is not installed")
bad = 0
with futures.ThreadPoolExecutor(6) as pool:
    waiting = {name: pool.submit(*job) for name, job in jobs.items()}
    for name, job in waiting.items():
        try:
            job.result()
            print(f"ok    {name}")
        except Exception as e:
            bad += 1
            print(f"FAIL  {name}\n{str(e) or 'it printed something else'}")
if bad:
    sys.exit(f"{bad} of {len(jobs)} failed; what they made is in {folder}")
shutil.rmtree(folder)
print(f"all {len(jobs)} pass")
