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


def several():
    """Functions that give as many values as are in registers, called by code of clang's, and the other way."""
    name = folder / "several"
    integers, reals = (8, 8) if arm else (3, 2)
    of = [["i64"] * n for n in range(2, integers + 1)] + [["double"] * n for n in range(2, reals + 1)]
    of += [["ptr", "i32", "double", "i8", "float"], ["<2 x i64>", "<2 x i64>", "<2 x i64>", "<2 x i64>"]]
    count = 0
    given, wanted, body = [], [], ['@said = private constant [7 x i8] c"%016lx\\00"'.replace("7 x", "8 x").replace("%016lx", "%016lx\\0A")]
    for convention in ("", "fastcc ", "preserve_mostcc "):
        for types in of + ([["double"] * 3] if convention == "fastcc " and not arm else []):
            count += sum(2 if x[0] == "<" else 1 for x in types)
            f, t = f"f{len(given)}", "{ " + ", ".join(types) + " }"
            lines, last = [], "poison"
            for k, x in enumerate(types):
                arg = {"i64": "i64 %x", "ptr": "ptr %p", "double": "double %d", "float": "float %s", "i32": "i32 %i", "i8": "i8 %b", "<2 x i64>": f"<2 x i64> %q{k}"}[x]
                if x[0] == "<":
                    lines.append(f"%o{k} = add i64 %x, {k}\n %n{k} = insertelement <2 x i64> <i64 {k}, i64 0>, i64 %o{k}, i32 1\n %q{k} = add <2 x i64> %n{k}, <i64 1, i64 1>")
                if x in ("i64", "double"):
                    lines.append(f"%m{k} = {'add i64 %x' if x == 'i64' else 'fadd double %d'}, {k if x == 'i64' else f'{k}.0'}")
                    arg = f"{x} %m{k}"
                lines.append(f"%v{k} = insertvalue {t} {last}, {arg}, {k}")
                last = f"%v{k}"
            given.append(f"define {convention}{t} @{f}(i64 %x, double %d) noinline {{\n %p = inttoptr i64 %x to ptr\n %s = fptrunc double %d to float\n"
                         f" %i = trunc i64 %x to i32\n %b = trunc i64 %x to i8\n " + "\n ".join(lines) + f"\n ret {t} {last}\n}}")
            wanted.append(f"declare {convention}{t} @{f}(i64, double)")
            body.append(f"define void @call_{f}() {{\n %r = call {convention}{t} @{f}(i64 81985529216486895, double 2.5)")
            for k, x in enumerate(types):
                if x[0] == "<":
                    body.append(f" %e{k} = extractvalue {t} %r, {k}")
                    for h in "01":
                        body.append(f" %w{k}.{h} = extractelement <2 x i64> %e{k}, i32 {h}\n call i32 (ptr, ...) @printf(ptr @said, i64 %w{k}.{h})")
                    continue
                as_word = {"i64": "add i64 0, %e", "ptr": "ptrtoint ptr %e to i64", "double": "bitcast double %e to i64", "i32": "zext i32 %e to i64", "i8": "zext i8 %e to i64",
                           "float": "fptoui float %e to i64"}[x].replace("%e", f"%e{k}")
                body.append(f" %e{k} = extractvalue {t} %r, {k}\n %w{k} = {as_word}\n call i32 (ptr, ...) @printf(ptr @said, i64 %w{k})")
            body.append(" ret void\n}")
    calls = "\n ".join(f"call void @call_f{k}()" for k in range(len(given)))
    head = f'target triple = "{here}"\n'
    Path(f"{name}.f.ll").write_text(head + "\n".join(given))
    Path(f"{name}.m.ll").write_text(head + "declare i32 @printf(ptr, ...)\n" + "\n".join(wanted + body) + f"\ndefine i32 @main() {{\n {calls}\n ret i32 0\n}}\n")
    for part in "fm":
        run(clang, "-w", "-O2", "-c", f"{name}.{part}.ll", "-o", f"{name}.{part}.clang.o")
        for level in "02":
            run(tool, f"-O{level}", f"{name}.{part}.ll", "-o", f"{name}.{part}.{level}.o")
    want = None
    for f in ("clang", "0", "2"):
        for m in ("clang", "0", "2"):
            run(clang, f"{name}.f.{f}.o", f"{name}.m.{m}.o", "-o", f"{name}.{f}{m}")
            got = run(f"{name}.{f}{m}")
            want = want or got
            assert got == want and len(got.split()) == count, f"functions by {f}, calls by {m}"


def zig(source, level, mode):
    name = folder / f"{source.stem}{level}{mode}"
    name.mkdir()
    # Zig's object without its runtime, and libc's printf to say what came out.
    flags = ["-lc", "-O", mode, "-fstrip"]
    run("zig", "build-exe", source, *flags, "-fllvm", f"-femit-bin={name}/want", cwd=name)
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
arm = here.startswith(("arm64", "aarch64"))
MANY = "{ " + ", ".join(["i64"] * 9) + " }"
REALS = "{ " + ", ".join(["double"] * (9 if arm else 3)) + " }"
jobs = {"library": (library,),
        "several results": (several,),
        "refuses more results than registers": (refused, f"define {MANY} @f() {{\n ret {MANY} zeroinitializer\n}}\n", "result of more values"),
        "refuses more floating results than registers": (refused, f"define {REALS} @f() {{\n ret {REALS} zeroinitializer\n}}\n", "result of more values"),
        "refuses text that is no IR": (refused, "nonsense", "expected top-level entity"),
        "refuses another machine": (refused, f'target triple = "{other}"\n', "this build of Stogir is for"),
        "refuses a stack protector": (refused, "define void @f() ssp {\n ret void\n}\n", "attribute of a function"),
        "refuses x87's numbers": (refused, "define void @f(ptr %p) {\n %x = load x86_fp80, ptr %p\n %y = fadd x86_fp80 %x, %x\n store x86_fp80 %y, ptr %p\n ret void\n}\n", "x86_fp80"),
        "refuses records of x87's numbers": (refused, "define void @f(ptr %p, ptr %q) {\n %x = load { i64, x86_fp80 }, ptr %p\n store { i64, x86_fp80 } %x, ptr %q\n ret void\n}\n", "x86_fp80")}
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
