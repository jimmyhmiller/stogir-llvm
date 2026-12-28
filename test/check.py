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
    flags = ["-fno-exceptions"] if source.suffix == ".cpp" and "catch (" not in source.read_text() else []
    # A function's callers can be asked for only if each says where the last one's frame is.
    flags += ["-fno-omit-frame-pointer"] if "__builtin_frame_address(1)" in source.read_text() else []
    # What is about vectors of 32 bytes says so, and is run where there are some.
    flags += ["-mavx2"] if "__AVX2__" in source.read_text() and wide_registers else []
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


def shown(t, types):
    """IR that prints each value of `types` in %r, a record of type `t`."""
    lines = []
    for k, x in enumerate(types):
        lines.append(f" %e{k} = extractvalue {t} %r, {k}")
        if x == "i128":
            lines.append(f" %h{k} = lshr i128 %e{k}, 64")
        for h in "01" if x in ("<2 x i64>", "i128") else "0":
            as_word = {"i64": "add i64 0, %e", "ptr": "ptrtoint ptr %e to i64", "double": "bitcast double %e to i64", "i32": "zext i32 %e to i64", "i8": "zext i8 %e to i64",
                       "float": "fptoui float %e to i64", "<2 x i64>": f"extractelement <2 x i64> %e, i32 {h}",
                       "i128": f"trunc i128 {'%h' if h == '1' else '%e'} to i64"}[x].replace("%e", f"%e{k}").replace("%h", f"%h{k}")
            lines.append(f" %w{k}.{h} = {as_word}\n call i32 (ptr, ...) @printf(ptr @said, i64 %w{k}.{h})")
    return lines


def several():
    """Functions that give as many values as are in registers, and more, called by code of clang's, and the other way."""
    name = folder / "several"
    integers, reals = (8, 8) if arm else (3, 2)
    of = [["i64"] * n for n in range(2, integers + 1)] + [["double"] * n for n in range(2, reals + 1)]
    of += [["ptr", "i32", "double", "i8", "float"], ["<2 x i64>", "<2 x i64>", "<2 x i64>", "<2 x i64>"]]
    # On the x87 stack, in memory, and a number of two registers, whose halves an invoke has to find.
    of += [["i64"] * (integers + 1), ["double"] * (reals + 1), ["double"] * (reals + 2), ["double"] * (reals + 3), ["double"] * 9, ["i64"] * 9,
           ["float", "double", "float"], ["i64", "double", "double", "double", "i32"], ["<2 x i64>"] * 5, ["double", "i128"], ["i128", "double", "i64"], ["i128", "i128"]]
    count = 0
    given, wanted, callers, body = [], [], [], ['@said = private constant [7 x i8] c"%016lx\\00"'.replace("7 x", "8 x").replace("%016lx", "%016lx\\0A")]
    for convention in ("", "fastcc ", "preserve_mostcc "):
        for types in of + ([["double"] * 3] if convention == "fastcc " and not arm else []):
            ends = convention in ("", "fastcc ")
            count += (3 if ends else 2) * sum(2 if x in ("<2 x i64>", "i128") else 1 for x in types)
            f, t = f"f{len(wanted)}", "{ " + ", ".join(types) + " }"
            lines, last = [], "poison"
            for k, x in enumerate(types):
                arg = {"i64": "i64 %x", "ptr": "ptr %p", "double": "double %d", "float": "float %s", "i32": "i32 %i", "i8": "i8 %b", "<2 x i64>": f"<2 x i64> %q{k}", "i128": f"i128 %n{k}"}[x]
                if x[0] == "<":
                    lines.append(f"%o{k} = add i64 %x, {k}\n %n{k} = insertelement <2 x i64> <i64 {k}, i64 0>, i64 %o{k}, i32 1\n %q{k} = add <2 x i64> %n{k}, <i64 1, i64 1>")
                if x == "i128":
                    lines.append(f"%z{k} = zext i64 %x to i128\n %n{k} = mul i128 %z{k}, {(3 << 64) + 5 + k}")
                if x in ("i64", "double"):
                    lines.append(f"%m{k} = {'add i64 %x' if x == 'i64' else 'fadd double %d'}, {k if x == 'i64' else f'{k}.0'}")
                    arg = f"{x} %m{k}"
                lines.append(f"%v{k} = insertvalue {t} {last}, {arg}, {k}")
                last = f"%v{k}"
            given.append(f"define {convention}{t} @{f}(i64 %x, double %d) noinline {{\n %p = inttoptr i64 %x to ptr\n %s = fptrunc double %d to float\n"
                         f" %i = trunc i64 %x to i32\n %b = trunc i64 %x to i8\n " + "\n ".join(lines) + f"\n ret {t} {last}\n}}")
            wanted.append(f"declare {convention}{t} @{f}(i64, double)")
            if ends:
                given.append(f"define {convention}{t} @last_{f}(i64 %x, double %d) {{\n %r = musttail call {convention}{t} @{f}(i64 %x, double %d)\n ret {t} %r\n}}")
                wanted.append(f"declare {convention}{t} @last_{f}(i64, double)")
            for way in ("call", "invoke", "last")[:3 if ends else 2]:
                callers.append(f"by_{way}_{f}")
                body.append(f"define void @by_{way}_{f}() {'personality ptr @rust_eh_personality ' if way == 'invoke' else ''}{{\n %r = {'invoke' if way == 'invoke' else 'call'} "
                            f"{convention}{t} @{'last_' if way == 'last' else ''}{f}(i64 81985529216486895, double 2.5)"
                            + (" to label %on unwind label %off\noff:\n %z = landingpad { ptr, i32 } cleanup\n resume { ptr, i32 } %z\non:" if way == "invoke" else ""))
                body += shown(t, types)
                body.append(" ret void\n}")
    # What is said of an argument only where the function is declared, not at its call, as by Roc.
    f, takes = f"f{len(wanted)}", "ptr sret([3 x i64]) align 8{r}, ptr byval([4 x i64]) align 8{v}, i64{x}"
    given.append(f"define fastcc void @{f}({takes.format(r=' %r', v=' %v', x=' %x')}) noinline {{\n %a = getelementptr i64, ptr %v, i64 3\n %b = load i64, ptr %a\n"
                 " %c = add i64 %b, %x\n store i64 0, ptr %a\n %d = getelementptr i64, ptr %r, i64 2\n store i64 %c, ptr %d\n ret void\n}")
    wanted.append(f"declare fastcc void @{f}({takes.format(r='', v='', x='')})")
    body.append(f"define void @call_{f}() {{\n %r = alloca i64, i32 3, align 8\n %v = alloca [4 x i64], align 8\n %a = getelementptr i64, ptr %v, i64 3\n store i64 81985529216486895, ptr %a\n"
                f" call fastcc void @{f}(ptr %r, ptr %v, i64 4096)\n %d = getelementptr i64, ptr %r, i64 2\n %e = load i64, ptr %d\n %g = load i64, ptr %a\n"
                " call i32 (ptr, ...) @printf(ptr @said, i64 %e)\n call i32 (ptr, ...) @printf(ptr @said, i64 %g)\n ret void\n}")
    callers.append(f"call_{f}")
    count += 2
    calls = "\n ".join(f"call void @{f}()" for f in callers)
    head = f'target triple = "{here}"\n'
    Path(f"{name}.f.ll").write_text(head + "\n".join(given))
    Path(f"{name}.m.ll").write_text(head + "declare i32 @printf(ptr, ...)\ndefine i32 @rust_eh_personality() {\n ret i32 8\n}\n" + "\n".join(wanted + body) + f"\ndefine i32 @main() {{\n {calls}\n ret i32 0\n}}\n")
    # LLVM can't make every one of these a jump.
    Path(f"{name}.f.clang.ll").write_text(Path(f"{name}.f.ll").read_text().replace("musttail", "tail"))
    Path(f"{name}.m.clang.ll").write_text(Path(f"{name}.m.ll").read_text())
    for part in "fm":
        run(clang, "-w", "-O2", "-c", f"{name}.{part}.clang.ll", "-o", f"{name}.{part}.clang.o")
        for level in "02":
            # On arm64 a preserve_mostcc function of ours is LLVM's in where the result is, not in what it keeps.
            run(tool, f"-O{level}", *(["--own-conventions"] if arm else []), f"{name}.{part}.ll", "-o", f"{name}.{part}.{level}.o")
    want = None
    for f in ("clang", "0", "2"):
        for m in ("clang", "0", "2"):
            run(clang, f"{name}.f.{f}.o", f"{name}.m.{m}.o", "-o", f"{name}.{f}{m}")
            got = run(f"{name}.{f}{m}")
            want = want or got
            assert got == want and len(got.split()) == count, f"functions by {f}, calls by {m}"


def cold(convention="coldcc"):
    """Functions of LLVM's coldcc, or preserve_mostcc, and calls of them, by name, by pointer, by invoke and by an alias, each side by clang and by us; by us alone on arm64, where LLVM has none.
    What is called wipes every register C lets it, and on x86-64 a caller of clang's counts on almost all being kept."""
    name = folder / convention
    ways_to_call = ("name", "pointer", "invoke", "alias")
    results = ["i64", "i32", "ptr", "void", "[5 x i64]"] + (["double", "[3 x i64]"] if convention != "coldcc" else [])
    head = f'target triple = "{here}"\n'
    given, wanted, body = ["declare void @wipe()"], [], []
    for k, t in enumerate(results):
        made = {"i64": " ret i64 %y", "i32": " %z = trunc i64 %y to i32\n ret i32 %z", "ptr": " %z = inttoptr i64 %y to ptr\n ret ptr %z",
                "void": " store i64 %y, ptr @left\n ret void",
                "[5 x i64]": " %z = insertvalue [5 x i64] zeroinitializer, i64 %y, 4\n ret [5 x i64] %z",
                "[3 x i64]": " %z = insertvalue [3 x i64] zeroinitializer, i64 %y, 2\n ret [3 x i64] %z",
                "double": " %z = sitofp i64 %y to double\n ret double %z"}[t]
        given.append(f"define {convention} {t} @f{k}(i64 %x, double %d) noinline {{\n call void @wipe()\n %i = fptosi double %d to i64\n %y = add i64 %x, %i\n{made}\n}}")
        given.append(f"@g{k} = alias {t} (i64, double), ptr @f{k}")
        wanted += [f"declare {convention} {t} @{f}{k}(i64, double)" for f in "fg"]
        for way in ways_to_call:
            live = range(12)
            lines = [f"define i64 @{way}{k}(ptr %p) personality ptr @rust_eh_personality {{"]
            lines += [f" %a{j}.p = getelementptr i64, ptr %p, i64 {j}\n %a{j} = load volatile i64, ptr %a{j}.p\n %b{j} = sitofp i64 %a{j} to double" for j in live]
            lines.append(f" %at = load volatile ptr, ptr @to{k}")
            call = f"{convention} {t} {'%at' if way == 'pointer' else f'@g{k}' if way == 'alias' else f'@f{k}'}(i64 %a3, double %b4)"
            got = "" if t == "void" else "%r = "
            if way == "invoke":
                lines.append(f" {got}invoke {call} to label %on unwind label %off\noff:\n %z = landingpad {{ ptr, i32 }} cleanup\n resume {{ ptr, i32 }} %z\non:")
            else:
                lines.append(f" {got}call {call}")
            lines.append({"i64": " %s0 = add i64 %r, 0", "i32": " %s0 = zext i32 %r to i64", "ptr": " %s0 = ptrtoint ptr %r to i64", "void": " %s0 = load i64, ptr @left",
                          "[5 x i64]": " %s0 = extractvalue [5 x i64] %r, 4", "[3 x i64]": " %s0 = extractvalue [3 x i64] %r, 2",
                          "double": " %s0 = fptosi double %r to i64"}[t])
            lines += [f" %m{j} = mul i64 %s{j}, 31\n %n{j} = add i64 %m{j}, %a{j}\n %o{j} = fptosi double %b{j} to i64\n %q{j} = mul i64 %n{j}, 31\n %s{j + 1} = add i64 %q{j}, %o{j}" for j in live]
            body.append("\n".join(lines) + f"\n ret i64 %s{len(live)}\n}}\n")
    pointers = "\n".join(f"@to{k} = global ptr @f{k}" for k in range(len(results)))
    Path(f"{name}.f.ll").write_text(head + "@left = global i64 0\n" + "\n".join(given))
    Path(f"{name}.m.ll").write_text(head + "@left = external global i64\ndeclare i32 @rust_eh_personality(...)\n" + pointers + "\n" + "\n".join(wanted + body))
    ways = [f"{way}{k}" for k in range(len(results)) for way in ways_to_call]
    registers = [f"x{n}" for n in range(18)] + [f"v{n}" for n in (*range(8), *range(16, 32))] if arm else \
        "rax rcx rdx rsi rdi r8 r9 r10 r11".split() + [f"xmm{n}" for n in range(16)]
    zero = "".join(f"mov {r}, #-1;" if r[0] == "x" else f"movi {r}.2d, #0;" for r in registers) if arm else \
        "".join(f"mov $-1, %%{r};" if r[0] == "r" else f"pcmpeqd %%{r}, %%{r};" for r in registers)
    Path(f"{name}.c").write_text("#include <stdio.h>\nint rust_eh_personality(void) { return 8; }\n"
                                 f'void wipe(void) {{ __asm__ volatile("{zero}" ::: {", ".join(chr(34) + r + chr(34) for r in registers)}); }}\n'
                                 + "".join(f"long {w}(long *);\n" for w in ways) + "int main(void) {\n  long p[12];\n  for (int k = 0; k < 12; k++) p[k] = 1000 + 77 * k;\n"
                                 + "".join(f'  printf("%lx\\n", {w}(p));\n' for w in ways) + "}\n")
    run(clang, "-O1", "-c", f"{name}.c", "-o", f"{name}.main.o")
    for part in "fm":
        if not arm:
            run(clang, "-w", "-O2", "-c", f"{name}.{part}.ll", "-o", f"{name}.{part}.clang.o")
        for level in "02":
            run(tool, f"-O{level}", f"{name}.{part}.ll", "-o", f"{name}.{part}.{level}.o")
    sides = ("0", "2") if arm else ("clang", "0", "2")
    want = None
    for f in sides:
        for m in sides:
            run(clang, f"{name}.f.{f}.o", f"{name}.m.{m}.o", f"{name}.main.o", "-o", f"{name}.{f}{m}")
            got = run(f"{name}.{f}{m}")
            want = want or got
            assert got == want and len(got.split()) == len(ways), f"functions by {f}, calls by {m}\n{want}\n{got}"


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


SPREAD = """
declare <4 x i32> @llvm.fshr.v4i32(<4 x i32>, <4 x i32>, <4 x i32>)
declare void @llvm.memcpy.p0.p0.i64(ptr, ptr, i64, i1)
define void @mix(ptr %p, i32 %by) {
  %a = alloca [2 x <4 x i32>], align 32
  call void @llvm.memcpy.p0.p0.i64(ptr align 32 %a, ptr align 4 %p, i64 32, i1 false)
  %x = load <4 x i32>, ptr %a
  %q = getelementptr i8, ptr %a, i64 16
  %y = load <4 x i32>, ptr %q
  %i = insertelement <4 x i32> poison, i32 16, i32 0
  %s = shufflevector <4 x i32> %i, <4 x i32> poison, <4 x i32> zeroinitializer
  %m = and <4 x i32> %s, <i32 31, i32 31, i32 31, i32 31>
  %r = call <4 x i32> @llvm.fshr.v4i32(<4 x i32> %x, <4 x i32> %x, <4 x i32> %m)
  %j = insertelement <4 x i32> poison, i32 %by, i32 0
  %t = shufflevector <4 x i32> %j, <4 x i32> poison, <4 x i32> zeroinitializer
  %n = and <4 x i32> %t, <i32 31, i32 31, i32 31, i32 31>
  %u = call <4 x i32> @llvm.fshr.v4i32(<4 x i32> %y, <4 x i32> %y, <4 x i32> %n)
  %v = add <4 x i32> %r, %u
  store <4 x i32> %v, ptr %p
  ret void
}
"""


def spread():
    """A rotate by a number spread to every lane by instructions, and one by a number not known."""
    name = folder / "spread"
    Path(f"{name}.ll").write_text(SPREAD)
    (folder / "spread-main.c").write_text(
        '#include <stdio.h>\nvoid mix(unsigned *, int);\nint main(void) {\n  for (int by = 0; by < 40; by += 7) {\n'
        '    unsigned p[8];\n    for (int k = 0; k < 8; k++) p[k] = 0x9e3779b9u * (k + 1) + by;\n'
        '    mix(p, by);\n    printf("%08x %08x %08x %08x\\n", p[0], p[1], p[2], p[3]);\n  }\n}\n')
    run(tool, "-O2", f"{name}.ll", "-o", f"{name}.o")
    run(clang, "-O2", "-c", f"{name}.ll", "-o", f"{name}-llvm.o")
    run(clang, folder / "spread-main.c", f"{name}.o", "-o", f"{name}.got")
    run(clang, folder / "spread-main.c", f"{name}-llvm.o", "-o", f"{name}.want")
    assert run(f"{name}.got") == run(f"{name}.want")
    if not arm:
        code = run(llvm / "llvm-objdump", "-d", f"{name}.o")
        assert re.search(r"psrld\s+\$0x10", code) and "0xffffffffffffffe0" not in code, code


READ_FIRST = """
declare i32 @nothing_there()
define i32 @read(ptr %p) ATTRIBUTES {
  %x = load i32, ptr %p
  %c = icmp eq ptr %p, null
  br i1 %c, label %a, label %b
a:
  %r = call i32 @nothing_there()
  ret i32 %r
b:
  ret i32 %x
}
"""


def read_first(attributes, asked):
    """What was read through is not null, unless the function says that something may be there."""
    name = folder / f"read-first{len(attributes)}"
    Path(f"{name}.ll").write_text(READ_FIRST.replace("ATTRIBUTES", attributes))
    run(tool, "-O2", f"{name}.ll", "-o", f"{name}.o")
    assert ("nothing_there" in run(llvm / "llvm-objdump", "-dr", f"{name}.o")) == asked


FROZEN = """
@kept = internal global i32 0
define internal i32 @next(i32 %a) alwaysinline {
  %s = add nsw i32 %a, 1
  ret i32 %s
}
define i32 @straight(i32 %a) noinline {
  %s = add nsw i32 %a, 1
  %z = freeze i32 %s
  %c = icmp sgt i32 %z, %a
  %d = icmp slt i32 %z, 0
  WHICH
}
define i32 @local(i32 %a) noinline {
  %p = alloca i32
  %s = add nsw i32 %a, 1
  store i32 %s, ptr %p
  %t = load i32, ptr %p
  %z = freeze i32 %t
  %c = icmp sgt i32 %z, %a
  %d = icmp slt i32 %z, 0
  WHICH
}
define i32 @called(i32 %a) noinline {
  %s = call i32 @next(i32 %a)
  %z = freeze i32 %s
  %c = icmp sgt i32 %z, %a
  %d = icmp slt i32 %z, 0
  WHICH
}
define i32 @stored(i32 %a) noinline {
  %s = add nsw i32 %a, 1
  store i32 %s, ptr @kept
  %t = load i32, ptr @kept
  %z = freeze i32 %t
  %c = icmp sgt i32 %z, %a
  %d = icmp slt i32 %z, 0
  WHICH
}
define i1 @room(ptr %p, ptr %q, i32 %n) noinline {
  %l = alloca i32
  %a = ptrtoint ptr %p to i64
  %b = ptrtoint ptr %q to i64
  %d = sub i64 %a, %b
  %e = sdiv exact i64 %d, 8
  %t = trunc i64 %e to i32
  store i32 %t, ptr %l
  %u = load i32, ptr %l
  %v = add i32 %u, %n
  %c = icmp ugt i32 %v, 100
  br i1 %c, label %yes, label %no
yes:
  ret i1 true
no:
  ret i1 false
}
""".replace("WHICH", "%x = zext i1 %c to i32\n  %y = select i1 %d, i32 2, i32 0\n  %r = or i32 %x, %y\n  ret i32 %r")


def frozen():
    """What is made a number of a sum that wraps, though it was said not to, is the same one for all: above what it is made of or
    below zero, never both; and a division said to leave nothing over is a shift, where what comes of it is made no number of."""
    name = folder / "frozen"
    Path(f"{name}.ll").write_text(FROZEN)
    (folder / "frozen-main.c").write_text("#include <limits.h>\n#include <stdio.h>\n" + "".join(f"int {f}(int);\n" for f in ("straight", "local", "called", "stored"))
        + "_Bool room(long *, long *, int);\nint main(void) {\n  static long a[200];\n"
        + "  int x[] = {5, -5, INT_MAX};\n  for (int k = 0; k < 3; k++) printf(\"%d %d %d %d\\n\", straight(x[k]), local(x[k]), called(x[k]), stored(x[k]));\n"
        + '  printf("%d %d %d\\n", room(a + 60, a, 40), room(a + 60, a, 41), room(a, a + 1, 0));\n}\n')
    for level in "023":
        run(tool, f"-O{level}", f"{name}.ll", "-o", f"{name}.o")
        run(clang, folder / "frozen-main.c", f"{name}.o", "-o", name)
        assert run(name) == "1 1 1 1\n3 3 3 3\n2 2 2 2\n0 1 1\n", run(name)
    code = run(llvm / "llvm-objdump", "-d", "--no-show-raw-insn", f"{name}.o")
    division = re.search(r"<_?room>:\n(.*?)(?=\n\n|\Z)", code, re.S)[1]
    assert not re.search(r"0x3f|0x3d|#63|#61|#0x7|csel|cinc", division), division


def called_last():
    """What is above a short integer that is returned is nobody's concern, so a call that gives it is the last thing done; but not if it is to be extended."""
    name = folder / "called-last"
    text = "declare i32 @word(i32)\ndeclare i1 @bit(i32)\n"
    for attribute, of, by, size in (("", "word", "last_word", "i32"), ("", "bit", "last_bit", "i1"), ("zeroext ", "bit", "extended_bit", "i1")):
        text += f"define {attribute}{size} @{by}(i32 %x) {{\n %r = call {size} @{of}(i32 %x)\n ret {size} %r\n}}\n"
    Path(f"{name}.ll").write_text(text)
    run(tool, "-O2", f"{name}.ll", "-o", f"{name}.o")
    code = run(llvm / "llvm-objdump", "-d", "--no-show-raw-insn", f"{name}.o")
    returns = {f: len(re.findall(r"\bret", part)) for f, part in re.findall(r"<_?(\w+)>:\n(.*?)(?=\n\n|\Z)", code, re.S)}
    assert returns == {"last_word": 0, "last_bit": 0, "extended_bit": 1}, code


def constant_lanes():
    """A lane taken out of a constant seen as another type, and one put in, as LLVM leaves them where a merge has them."""
    name = folder / "constant-lanes"
    data = "<" + ", ".join(f"i8 {17 * k % 251 - 125}" for k in range(16)) + ">"
    seen = lambda t: f"bitcast (<16 x i8> {data} to {t})"
    values = [("i64", f"extractelement (<2 x i64> {seen('<2 x i64>')}, i32 1)"), ("i16", f"extractelement (<8 x i16> {seen('<8 x i16>')}, i32 3)"),
              ("double", f"extractelement (<2 x double> {seen('<2 x double>')}, i32 0)"),
              ("<4 x i32>", f"insertelement (<4 x i32> {seen('<4 x i32>')}, i32 77, i32 2)")]
    Path(f"{name}.ll").write_text("".join(
        f"define void @take{k}(i1 %c, {t} %x, ptr %to) {{\n br i1 %c, label %a, label %b\na:\n br label %b\nb:\n %r = phi {t} [ {v}, %a ], [ %x, %0 ]\n store {t} %r, ptr %to\n ret void\n}}\n"
        f"define void @put{k}(ptr %to) {{\n call void @take{k}(i1 true, {t} zeroinitializer, ptr %to)\n ret void\n}}\n" for k, (t, v) in enumerate(values)).replace("i64 zeroinitializer", "i64 0").replace("i16 zeroinitializer", "i16 0").replace("double zeroinitializer", "double 0.0"))
    (folder / "constant-main.c").write_text("#include <stdio.h>\n" + "".join(f"void put{k}(void *);\n" for k in range(4)) + "int main(void) {\n"
        + "".join(f"  {{ unsigned char b[16] = {{0}}; put{k}(b); for (int i = 0; i < 16; i++) printf(\"%02x\", b[i]); puts(\"\"); }}\n" for k in range(4)) + "}\n")
    for level in "02":
        run(tool, f"-O{level}", f"{name}.ll", "-o", f"{name}.o")
        run(clang, "-w", "-c", f"{name}.ll", "-o", f"{name}-want.o")
        for kind, of in [("got", f"{name}.o"), ("want", f"{name}-want.o")]:
            run(clang, folder / "constant-main.c", of, "-o", f"{name}.{kind}")
        assert run(f"{name}.got") == run(f"{name}.want"), run(f"{name}.got") + run(f"{name}.want")


def in_place(level):
    """Functions that always go in the place of their calls do so where nothing else is, are not there themselves, and a debugger is told of them."""
    name = folder / f"in-place-{level}"
    run(clang, "-g", f"-O{level}", "-fno-stack-protector", "-Xclang", "-disable-llvm-passes", "-emit-llvm", "-c", programs / "in-place.c", "-o", f"{name}.bc")
    run(tool, f"-O{level}", f"{name}.bc", "-o", f"{name}.o")
    names = run(llvm / "llvm-nm", f"{name}.o")
    assert "main" in names and "twice" not in names and "quad" not in names, names
    told = run(llvm / "llvm-dwarfdump", "--verify", f"{name}.o") and run(llvm / "llvm-dwarfdump", f"{name}.o")
    placed = re.findall(r'DW_TAG_inlined_subroutine\s+DW_AT_abstract_origin\s+\(0x\w+ "(\w+)"\)', told)
    # At -O1 the first of the two is found to print nothing, and nothing is left of it but a number.
    assert placed == (["quad", "twice", "twice"] if level == "0" else ["quad", "twice"]), placed


def fields_of_bits():
    """What a debugger is told of fields that are some of a word's bits is what clang tells it."""
    name = folder / "bits"
    (folder / "bits.c").write_text("""struct Flags { char kind; unsigned a : 3; unsigned b : 9; unsigned c : 20; long long far : 40; _Bool on : 1; int end; };
int look(struct Flags *f) { return f->a + f->b + (int)f->c + f->on; }\n""")
    run(clang, "-g", "-O1", "-fno-stack-protector", "-c", f"{name}.c", "-o", f"{name}.want.o")
    run(clang, "-g", "-O0", "-fno-stack-protector", "-emit-llvm", "-c", f"{name}.c", "-o", f"{name}.bc")
    run(tool, f"{name}.bc", "-o", f"{name}.o")
    told = [[int(n, 0) for n in re.findall(r"DW_AT_(?:bit_size|data_bit_offset|byte_size)\s+\((\w+)\)", run(llvm / "llvm-dwarfdump", x))] for x in (f"{name}.o", f"{name}.want.o")]
    assert len(told[0]) > 10 and sorted(told[0]) == sorted(told[1]), told


def endings():
    """What a module says is to be called after the program is, last first, and what comes before it is called first."""
    name = folder / "endings"
    lists = "\n".join(f"@llvm.global_{which} = appending global [{len(all)} x {{ i32, ptr, ptr }}] [" + ", ".join(
        f"{{ i32, ptr, ptr }} {{ i32 {number}, ptr @{f}, ptr null }}" for number, f in all) + "]"
        for which, all in (("ctors", [(65535, "a")]), ("dtors", [(65535, "b"), (65535, "c"), (101, "d")])))
    texts = "\n".join(f'@text.{x} = private constant [2 x i8] c"{x}\\00"' for x in "abcdm")
    calls = "\n".join(f"define internal void @{x}() {{\n %r = call i32 @puts(ptr @text.{x})\n ret void\n}}" for x in "abcd")
    Path(f"{name}.ll").write_text(f"{lists}\n{texts}\ndeclare i32 @puts(ptr)\n{calls}\ndefine i32 @main() {{\n %r = call i32 @puts(ptr @text.m)\n ret i32 0\n}}\n")
    run(tool, f"{name}.ll", "-o", f"{name}.o")
    run(clang, f"{name}.o", "-o", f"{name}.got")
    run(clang, "-w", f"{name}.ll", "-o", f"{name}.want")
    assert run(f"{name}.got") == run(f"{name}.want") == "a\nm\nc\nb\nd\n", run(f"{name}.got") + run(f"{name}.want")


def lanes_moved():
    """Bytes are shifted a half, a quarter and an eighth of the way, each by a bit of the count, and by a count that turns out to be known at once; and the rest that AVX2 has one instruction for."""
    name = folder / "lanes-moved"
    vector, each = "<32 x i8>", lambda k: "<" + ", ".join([f"i8 {k}"] * 32) + ">"
    head = f"(ptr %x, ptr %y, ptr %to) {{\n %a = load {vector}, ptr %x, align 1\n %b = load {vector}, ptr %y, align 1\n"
    tail = f" store {vector} %r, ptr %to, align 1\n ret void\n}}\n"
    Path(f"{name}.ll").write_text(
        f"target triple = \"x86_64-unknown-linux-gnu\"\ndefine void @unknown{head} %n = and {vector} %b, {each(7)}\n %r = lshr {vector} %a, %n\n{tail}"
        f"define void @found{head} %p = alloca {vector}\n store {vector} {each(4)}, ptr %p\n %n = load {vector}, ptr %p\n %r = lshr {vector} %a, %n\n{tail}"
        f"define void @chosen{head} %c = icmp slt {vector} %a, zeroinitializer\n %r = select <32 x i1> %c, {vector} %a, {vector} %b\n{tail}"
        f"define i32 @signs(ptr %x, ptr %y) {{\n %a = load {vector}, ptr %x, align 1\n %b = load {vector}, ptr %y, align 1\n %c = icmp ne {vector} %a, %b\n %r = bitcast <32 x i1> %c to i32\n ret i32 %r\n}}\n")
    run(tool, "-O2", "--cpu", "x86-64-v3", f"{name}.ll", "-o", f"{name}.o")
    code = run(llvm / "llvm-objdump", "-d", "--no-show-raw-insn", f"{name}.o")
    parts = dict(re.findall(r"<(\w+)>:\n(.*?)(?=\n\n|\Z)", code, re.S))
    count = lambda f, what: len(re.findall(rf"\b{what}\b", parts[f]))
    assert count("unknown", "vpblendvb") == 3 and count("found", "vpblendvb") == 0 and count("found", "vpsrlw") == 1, code
    assert count("chosen", "vpblendvb") == 1 and count("chosen", "vpcmpgtb") == 0, code
    assert count("signs", "vpmovmskb") == 1 and count("signs", "vpcmpeqb") == 1, code


WIDE_CALLEE = """
define <8 x i32> @twist(<8 x i32> %v) {
  %r = shufflevector <8 x i32> %v, <8 x i32> poison, <8 x i32> <i32 7, i32 6, i32 5, i32 4, i32 3, i32 2, i32 1, i32 0>
  %s = add <8 x i32> %r, <i32 100, i32 200, i32 300, i32 400, i32 500, i32 600, i32 700, i32 800>
  ret <8 x i32> %s
}
"""
WIDE_CALLER = """
declare <8 x i32> @twist(<8 x i32>)
define i32 @lane(i32 %x, i32 %k) #0 {
  %a = insertelement <8 x i32> poison, i32 %x, i64 0
  %b = shufflevector <8 x i32> %a, <8 x i32> poison, <8 x i32> zeroinitializer
  %c = add <8 x i32> %b, <i32 0, i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7>
  %d = call <8 x i32> @twist(<8 x i32> %c)
  %e = extractelement <8 x i32> %d, i32 %k
  ret i32 %e
}
attributes #0 = { ATTRIBUTES }
"""


def wide_calls(attributes, flags):
    """A vector of 256 bits to and from a function of clang's, where AVX is had only by what a CPU's name or another feature brings."""
    name = folder / f"wide{abs(hash(attributes + ''.join(flags)))}"
    Path(f"{name}-callee.ll").write_text(WIDE_CALLEE)
    Path(f"{name}.ll").write_text(WIDE_CALLER.replace("ATTRIBUTES", attributes))
    run(clang, "-O2", "-march=x86-64-v3", "-c", "-w", f"{name}-callee.ll", "-o", f"{name}-callee.o")
    run(tool, "-O2", *flags, f"{name}.ll", "-o", f"{name}.o")
    (folder / "wide-main.c").write_text('#include <stdio.h>\nint lane(int, int);\nint main(void) {\n'
                                         '  for (int k = 0; k < 8; k++) printf("%d ", lane(10, k));\n  printf("\\n");\n}\n')
    run(clang, folder / "wide-main.c", f"{name}.o", f"{name}-callee.o", "-o", f"{name}.got")
    assert run(f"{name}.got") == "117 216 315 414 513 612 711 810 \n", run(f"{name}.got")


TABLED = """
#include <stdio.h>
template <int N> __attribute__((noinline)) unsigned machine(const unsigned char *at, unsigned x) {
  for (;;) switch (*at++) {
    case 0: return x;
    case 1: x += N; break;
    case 2: x *= 3; break;
    case 3: x ^= x >> 5; break;
    case 4: x = x << 7 | x >> 25; break;
    case 5: x -= at[0]; break;
    case 6: x = ~x; break;
    case 7: if (x & 1) at++; break;
    case 8: x *= x; break;
    default: x++;
  }
}
unsigned NAME(const unsigned char *code) { return machine<7>(code, 11) + machine<9>(code, 5); }
#ifdef MAIN
unsigned other(const unsigned char *);
int main() {
  const unsigned char code[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 4, 3, 8, 2, 7, 6, 5, 4, 0, 0};
  printf("%u %u\\n", NAME(code), other(code));
}
#endif
"""

BEGUN = """
#include <stdio.h>
extern int order;
int step(int x);
struct Set { int value; Set(int x) : value(step(x)) {} ~Set() { printf("%d ", value % 10); } };
template <int N> struct Each { inline static Set all{N}; };
inline Set shared{5};
static int use() { return Each<1>::all.value + Each<2>::all.value + shared.value; }
static Set NAME{7};
int CALLED() { return NAME.value + use(); }
#ifdef MAIN
int order;
int step(int x) { return ++order * 10 + x; }
int called2();
int main() { printf("%d %d %d\\n", order, own.value % 10, (called2() > 0) + (CALLED() > 0)); }
#endif
"""

SHARED = """
#include <stdio.h>
typedef long long wide __attribute__((vector_size(32)));
template <int N> __attribute__((noinline)) wide mixed(wide a, wide b) {
  static long long calls = 0;
  return a * N + b + ++calls;
}
wide NAME(wide x) { return mixed<3>(x, mixed<5>(x, x)); }
#ifdef MAIN
wide other(wide);
int main() {
  wide x = {1, 20, 300, 4000};
  for (int k = 0; k < 3; k++) { x = other(NAME(x)); printf("%lld %lld %lld %lld\\n", x[0], x[1], x[2], x[3]); }
}
#endif
"""


HELPERS = """
#include <immintrin.h>
static __m256i most(__m256i a, __m256i b) { return _mm256_max_epi32(_mm256_xor_si256(a, b), _mm256_slli_epi32(b, 3)); }
template <int N> __m256i shared(__m256i a, __m256i b) { return _mm256_add_epi64(_mm256_srai_epi16(a, N), most(a, b)); }
__attribute__((noinline)) static __m256i kept(__m256i a, __m256i b) { return _mm256_mul_epu32(a, most(b, a)); }
void all(__m256i *x, int n) { for (int k = 1; k < n; k++) x[k] = kept(shared<2>(x[k], x[k - 1]), shared<5>(x[k - 1], x[k])); }
"""


def within_a_file(level):
    """A function of wide vectors that is called in its own file is called as it is, by no function that LLVM makes."""
    name = folder / f"helpers{level}"
    Path(f"{name}.cpp").write_text(HELPERS)
    run(clang + "++", "-O1", "-mavx2", "-Xclang", "-disable-llvm-passes", "-c", "-emit-llvm", f"{name}.cpp", "-o", f"{name}.bc")
    run(tool, f"-O{level}", f"{name}.bc", "-o", f"{name}.o")
    called = [x for x in run(f"{llvm}/llvm-nm", f"{name}.o").splitlines() if "stogir.call" in x]
    assert not called, called


def one_of_several(level, text, *flags):
    """What two files both have, of which the linker keeps one's: a function of wide vectors is two here, and a switch has
    a table of places in its function; and what makes a variable before the program begins. All that is one function's stays together."""
    made = {}
    for part, more in [("main", ["-DNAME=own", "-DCALLED=called1", "-DMAIN"]), ("other", ["-DNAME=other", "-DCALLED=called2"])]:
        name = folder / f"several-{part}{level}{len(text)}{len(flags)}"
        Path(f"{name}.cpp").write_text(text)
        run(clang + "++", "-O1", *flags, *more, "-c", f"{name}.cpp", "-o", f"{name}.theirs.o")
        run(clang + "++", "-O1", *flags, *more, "-c", "-emit-llvm", f"{name}.cpp", "-o", f"{name}.bc")
        run(tool, f"-O{level}", f"{name}.bc", "-o", f"{name}.ours.o")
        made[part] = name
    said = {}
    for a in ("ours", "theirs"):
        for b in ("ours", "theirs"):
            for first, second in ((f"{made['main']}.{a}.o", f"{made['other']}.{b}.o"), (f"{made['other']}.{b}.o", f"{made['main']}.{a}.o")):
                exe = f"{made['main']}.{a}.{b}.{first == f'{made["main"]}.{a}.o'}"
                for linker in ([], ["-fuse-ld=lld"] if shutil.which("ld.lld", path=f"{llvm}:{os.environ['PATH']}") else []):
                    run(clang + "++", *linker, first, second, "-o", exe)
                    said[a, b, first, *linker] = run(exe)
    assert len(set(said.values())) == 1, said


UNNAMED = """
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
typedef long long wide __attribute__((vector_size(32)));
typedef int ints __attribute__((vector_size(32)));
wide gives(int n, ...);
wide takes(int n, wide v, double d, ...);
long only(wide v, const char *kinds, ...);
void nothing(wide *to, wide v, ...);
wide copied(int a, int b, int c, int d, int e, int f, wide v, ...);
__attribute__((ms_abi)) long windows(int n, ...);
__attribute__((ms_abi)) double windows_reals(double a, int n, ...);
#ifdef CALLEE
wide gives(int n, ...) { va_list l; va_start(l, n); long long s = 0; while (n--) s = s * 7 + va_arg(l, int); va_end(l); return (wide){s, s + 1, s + 2, s + 3}; }
wide takes(int n, wide v, double d, ...) {
  va_list l; va_start(l, d); double r = d; long long s = 0;
  while (n--) { s = s * 7 + va_arg(l, long long); r = r * 3 + va_arg(l, double); }
  va_end(l); return v * s + (long long)(r * 8);
}
long only(wide v, const char *kinds, ...) {
  va_list l; va_start(l, kinds); long s = v[0] + 2 * v[3];
  for (; *kinds; kinds++) switch (*kinds) {
    case 'i': s = s * 5 + va_arg(l, int); break;
    case 'd': s = s * 5 + (long)(va_arg(l, double) * 4); break;
    case 'w': { wide w = va_arg(l, wide); s = s * 5 + w[0] + 3 * w[1] + 5 * w[2] + 7 * w[3]; }
  }
  va_end(l); return s;
}
void nothing(wide *to, wide v, ...) { *to = v + 1; }
static long summed(int n, va_list l) { long s = 0; while (n--) s = s * 3 + va_arg(l, long); return s; }
wide copied(int a, int b, int c, int d, int e, int f, wide v, ...) {
  va_list l, m; va_start(l, v); va_copy(m, l); long x = summed(a, l), y = summed(b, m); va_end(l); va_end(m);
  return v + (wide){x, y, c + d, e * f};
}
__attribute__((ms_abi)) long windows(int n, ...) { __builtin_ms_va_list l; __builtin_ms_va_start(l, n); long s = 0; while (n--) s = s * 7 + __builtin_va_arg(l, int); __builtin_ms_va_end(l); return s; }
__attribute__((ms_abi)) double windows_reals(double a, int n, ...) {
  __builtin_ms_va_list l, m; __builtin_ms_va_start(l, n); __builtin_ms_va_copy(m, l); while (n--) a = a * 3 + __builtin_va_arg(l, double);
  a = a * 3 + __builtin_va_arg(m, double); __builtin_ms_va_end(l); __builtin_ms_va_end(m); return a;
}
#else
static void say(const char *of, wide v) { printf("%s %lld %lld %lld %lld\\n", of, v[0], v[1], v[2], v[3]); }
int main(void) {
  wide v = {3, -5, 7, 11}, r;
  say("gives", gives(1, 42)); say("gives", gives(5, 1, 2, 3, 4, 5)); say("gives", gives(9, 1, 2, 3, 4, 5, 6, 7, 8, 9));
  wide (*volatile by)(int, ...) = gives; say("gives", by(7, 9, 8, 7, 6, 5, 4, 3));
  say("takes", takes(2, v, 0.5, 4ll, 1.25, 5ll, 2.5));
  say("takes", takes(9, v, 1.5, 1ll, 1.0, 2ll, 2.0, 3ll, 3.0, 4ll, 4.0, 5ll, 5.0, 6ll, 6.0, 7ll, 7.0, 8ll, 8.0, 9ll, 9.0));
  printf("only %ld %ld\\n", only(v, "idiwdw", 6, 2.5, 7, v, 3.25, v + 1), only(v, ""));
  nothing(&r, v, 1, 2.0); say("nothing", r);
  say("copied", copied(3, 2, 30, 4, 5, 6, v, 10l, 20l, 30l));
  printf("windows %ld %ld %g\\n", windows(1, 42), windows(6, 1, 2, 3, 4, 5, 6), windows_reals(0.5, 5, 1.0, 2.0, 3.0, 4.0, 5.0));
}
#endif
"""


def unnamed(level):
    """Functions of any number of arguments that give or take 256 bits, or are called Windows' way, each side ours and clang's."""
    name = folder / f"unnamed{level}"
    source = Path(f"{name}.c")
    source.write_text(UNNAMED)
    said = set()
    for part, define in (("callee", ["-DCALLEE"]), ("caller", [])):
        flags = [*define, "-mavx2", f"-O{level}", "-Wno-psabi", source]
        run(clang, *flags, "-c", "-o", f"{name}-{part}-clang.o")
        run(clang, *flags, "-S", "-emit-llvm", "-o", f"{name}-{part}.ll")
        run(tool, f"-O{level}", f"{name}-{part}.ll", "-o", f"{name}-{part}-ours.o")
    for callee, caller in (("clang", "clang"), ("ours", "clang"), ("clang", "ours"), ("ours", "ours")):
        run(clang, f"{name}-callee-{callee}.o", f"{name}-caller-{caller}.o", "-o", f"{name}.got")
        said.add(run(f"{name}.got"))
    assert len(said) == 1 and "gives 42 43 44 45" in said.copy().pop(), said


def refused(ir, why):
    r = subprocess.run([tool, "-", "-o", folder / "refused.o"], input=ir, capture_output=True, text=True)
    assert r.returncode == 1 and why in r.stderr, r.stderr


OWN_CALLEE = """
define CONVENTION i64 @other(i64 %a, i64 %b, i64 %c, i64 %d, i64 %e, i64 %f, i64 %g, i64 %h) noinline {
  %x = mul i64 %g, 10
  %y = add i64 %x, %h
  ret i64 %y
}
"""
OWN_CALLER = """
declare i32 @printf(ptr, ...)
@say = private constant [5 x i8] c"%ld\\0A\\00"
@table = internal constant [1 x ptr] [ptr @inside]
declare CONVENTION i64 @other(i64, i64, i64, i64, i64, i64, i64, i64)
define internal CONVENTION i64 @inside(i64 %a, i64 %b, i64 %c, i64 %d, i64 %e, i64 %f, i64 %g, i64 %h) noinline {
  %x = mul i64 %h, 10
  %y = add i64 %x, %g
  ret i64 %y
}
define i64 @use(i64 %k) noinline {
  %p = getelementptr [1 x ptr], ptr @table, i64 0, i64 %k
  %f = load ptr, ptr %p
  %a = call CONVENTION i64 @inside(i64 1, i64 2, i64 3, i64 4, i64 5, i64 6, i64 7, i64 8)
  %b = call CONVENTION i64 %f(i64 1, i64 2, i64 3, i64 4, i64 5, i64 6, i64 3, i64 %a)
  %c = CALLED
  %d = add i64 %b, %c
  ret i64 %d
}
define i32 @main() {
  %x = call i64 @use(i64 0)
  call i32 (ptr, ...) @printf(ptr @say, i64 %x)
  ret i32 0
}
"""


def own_conventions(convention):
    """What LLVM's code does otherwise is refused between modules, unless all of it is said to be ours, and never within one."""
    name = folder / f"own-{convention}"
    callee = OWN_CALLEE.replace("CONVENTION", convention)
    caller = OWN_CALLER.replace("CALLED", "call CONVENTION i64 @other(i64 1, i64 2, i64 3, i64 4, i64 5, i64 6, i64 7, i64 %b)").replace("CONVENTION", convention)
    alone = OWN_CALLER.replace("CALLED", "add i64 1, 1").replace("CONVENTION", convention)
    refused(callee, f"{convention} function that other modules can call: define {convention} i64 @other(")
    refused(callee, "say --own-conventions")
    refused(callee.replace("define ", "define internal ") + f"@seen = alias i64 (i64, i64, i64, i64, i64, i64, i64, i64), ptr @other\n", f"{convention} function that other modules can call")
    if convention != "preserve_mostcc":
        refused(caller, f"{convention} call of what may be in another module: %c = call {convention} i64 @other(")
        refused(f"define i64 @f(ptr %p) {{\n %r = call {convention} i64 %p(i64 1)\n ret i64 %r\n}}\n", f"{convention} call of what may be in another module")
    head = f'target triple = "{here}"\n'
    for part, text in (("callee", callee), ("caller", caller), ("alone", alone)):
        Path(f"{name}-{part}.ll").write_text(head + text)
    for level in "02":
        run(tool, f"-O{level}", f"{name}-alone.ll", "-o", f"{name}-alone.o")
        run(clang, f"{name}-alone.o", "-o", f"{name}-alone")
        assert run(f"{name}-alone") == "875\n", run(f"{name}-alone")
        for part in ("callee", "caller"):
            run(tool, f"-O{level}", "--own-conventions", f"{name}-{part}.ll", "-o", f"{name}-{part}.o")
        run(clang, f"{name}-callee.o", f"{name}-caller.o", "-o", f"{name}-both")
        assert run(f"{name}-both") == "1816\n", run(f"{name}-both")


here = run(clang, "-print-target-triple").strip()
other = "x86_64-unknown-linux-gnu" if here.startswith(("arm64", "aarch64")) else "aarch64-unknown-linux-gnu"
arm = here.startswith(("arm64", "aarch64"))
wide_registers = not arm and Path("/proc/cpuinfo").exists() and " avx2 " in Path("/proc/cpuinfo").read_text()
jobs = {"library": (library,),
        "several results": (several,),
        "coldcc": (cold,),
        "a rotate by a number spread to every lane": (spread,),
        **({} if arm else {"lanes shifted and chosen": (lanes_moved,)}),
        "a lane of a constant": (constant_lanes,),
        **{f"put in the place of its calls -O{level}": (in_place, level) for level in "01"},
        "what a debugger is told of fields of bits": (fields_of_bits,),
        "what is called before and after a program": (endings,),
        "a call that gives a short integer returned": (called_last,),
        "what is promised of what is made a number of": (frozen,),
        "what was read through is not null": (read_first, "", False),
        "what was read through may be null where that is said": (read_first, "null_pointer_is_valid", True),
        "tailcc between modules": (own_conventions, "tailcc"),
        "preserve_nonecc between modules": (own_conventions, "preserve_nonecc"),
        "refuses text that is no IR": (refused, "nonsense", "expected top-level entity"),
        "refuses another machine": (refused, f'target triple = "{other}"\n', "this build of Stogir is for"),
        "refuses a stack protector": (refused, "define void @f() ssp {\n ret void\n}\n", "attribute of a function")}
# x86-64 has them.
if arm:
    jobs |= {
        "refuses x87's numbers": (refused, "define void @f(ptr %p) {\n %x = load x86_fp80, ptr %p\n %y = fadd x86_fp80 %x, %x\n store x86_fp80 %y, ptr %p\n ret void\n}\n", "x86_fp80"),
        "refuses records of x87's numbers": (refused, "define void @f(ptr %p, ptr %q) {\n %x = load { i64, x86_fp80 }, ptr %p\n store { i64, x86_fp80 } %x, ptr %q\n ret void\n}\n", "x86_fp80")}
if arm:
    jobs["preserve_mostcc between modules"] = (own_conventions, "preserve_mostcc")
if not arm:
    jobs["preserve_mostcc"] = (cold, "preserve_mostcc")
    jobs["refuses a coldcc result LLVM's functions lose"] = (refused, "define coldcc double @f(double %x) {\n ret double %x\n}\n", "result that no coldcc function called from elsewhere can give")
    jobs["a wide vector across a call, AVX from --cpu"] = (wide_calls, "nounwind", ["--cpu", "x86-64-v3"])
    jobs["a wide vector across a call, AVX from target-cpu"] = (wide_calls, '"target-cpu"="x86-64-v3"', [])
    jobs["a wide vector across a call, AVX from +avx2"] = (wide_calls, '"target-features"="+avx2"', [])
    for level in ("0", "2", "3"):
        for flags in ([], ["-ffunction-sections"]):
            jobs[f"one of several of a wide vector's -O{level} {' '.join(flags)}"] = (one_of_several, level, SHARED, "-mavx2", *flags)
            jobs[f"one of several called before the program -O{level} {' '.join(flags)}"] = (one_of_several, level, BEGUN, *flags)
            jobs[f"one of several with a table -O{level} {' '.join(flags)}"] = (one_of_several, level, TABLED, *flags)
    for level in "0123":
        jobs[f"wide vectors within a file -O{level}"] = (within_a_file, level)
    for level in ("0", "2"):
        jobs[f"unnamed arguments beside a wide vector, and Windows' -O{level}"] = (unnamed, level)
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
