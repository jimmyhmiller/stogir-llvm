"""One function for every operation on whole vectors in LLVM IR, here and by clang: what each
gives for random vectors at every level, and how many instructions it is.

    python3 test/vector_ops.py [SEED]     the answers of all of them compared, for each of MACHINES
    python3 test/vector_ops.py --count    those that take more instructions than clang's, worst first
"""
import concurrent.futures as futures
import os
import platform
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
tool = Path(os.environ.get("STOGIR", root / "out/stogir-llvm"))
llvm = Path(subprocess.check_output([os.environ.get("LLVM_CONFIG", "llvm-config"), "--bindir"], text=True).strip())
clang = llvm / "clang"
X86 = platform.machine() in ("x86_64", "AMD64")
MACHINES = ("x86-64", "x86-64-v2", "x86-64-v3") if X86 else (None,)   # None: the target's baseline
ROUNDS = 24     # pairs of random vectors each function is given


def for_machine(cpu):
    """What says to this compiler, and to clang, which machine it is for."""
    return (["--cpu", cpu], [f"-march={cpu}"]) if cpu else ([], [])


def operations():
    """By name: the type of the answer, of %a and %b, and how %r is had from these and the lane %k."""
    ops = {}
    for n,t in ((16,'i8'),(32,'i8'),(16,'i16'),(8,'i32'),(4,'i64')):
        v=f'<{n} x {t}>'
        sp=lambda k:'<'+', '.join(f'{t} {k}' for _ in range(n))+'>'
        for o in ('lshr','shl','ashr'):
            ops[f'{o} {v} const 4']=(v,v,f'%r = {o} {v} %a, {sp(4)}')
            ops[f'{o} {v} splat var']=(v,v,f'%i = insertelement {v} poison, {t} %k, i64 0\n %s = shufflevector {v} %i, {v} poison, <{n} x i32> zeroinitializer\n %r = {o} {v} %a, %s')
            ops[f'{o} {v} var']=(v,v,f'%r = {o} {v} %a, %b')
        for o in ('mul','add','sub','and'): ops[f'{o} {v}']=(v,v,f'%r = {o} {v} %a, %b')
        for o in ('ugt','uge','slt','eq','ne'):
            ops[f'icmp {o} {v} mask']=(v,v,f'%c = icmp {o} {v} %a, %b\n %r = sext <{n} x i1> %c to {v}')
            ops[f'icmp {o} {v} bits']=(f'i{n}',v,f'%c = icmp {o} {v} %a, %b\n %r = bitcast <{n} x i1> %c to i{n}')
        for o in ('umin','umax','smin','smax'): ops[f'{o} {v}']=(v,v,f'%r = call {v} @llvm.{o}.v{n}{t}({v} %a, {v} %b)')
        if t in('i8','i16'):
            for o in ('uadd','usub','sadd','ssub'): ops[f'{o}.sat {v}']=(v,v,f'%r = call {v} @llvm.{o}.sat.v{n}{t}({v} %a, {v} %b)')
        h=n//2
        ops[f'low half {v}']=(f'<{h} x {t}>',v,f'%r = shufflevector {v} %a, {v} poison, <{h} x i32> <'+', '.join(f'i32 {i}' for i in range(h))+'>')
        ops[f'high half {v}']=(f'<{h} x {t}>',v,f'%r = shufflevector {v} %a, {v} poison, <{h} x i32> <'+', '.join(f'i32 {i+h}' for i in range(h))+'>')
        ops[f'splat {v}']=(v,v,f'%i = insertelement {v} poison, {t} %k, i64 0\n %r = shufflevector {v} %i, {v} poison, <{n} x i32> zeroinitializer')
        ops[f'across 1 {v}']=(v,v,f'%r = shufflevector {v} %a, {v} %b, <{n} x i32> <'+', '.join(f'i32 {i+1}' for i in range(n))+'>')
        ops[f'chosen by lanes made short and long {v}']=(v,v,f'%c = icmp ugt {v} %a, %b\n %z = zext <{n} x i1> %c to <{n} x i8>\n %t = trunc <{n} x i8> %z to <{n} x i1>\n %r = select <{n} x i1> %t, {v} %a, {v} %b')
    ops['zext 16i8 16i16']=('<16 x i16>','<16 x i8>','%r = zext <16 x i8> %a to <16 x i16>')
    ops['trunc 16i16 16i8']=('<16 x i8>','<16 x i16>','%r = trunc <16 x i16> %a to <16 x i8>')
    ops['copy 32 bytes']=('i64','<4 x i64>','call void @llvm.memcpy.p0.p0.i64(ptr %out, ptr %x, i64 32, i1 false)\n %r = add i64 0, 0')
    ops['copy 64 bytes']=('i64','<4 x i64>','call void @llvm.memcpy.p0.p0.i64(ptr %out, ptr %x, i64 64, i1 false)\n %r = add i64 0, 0')
    if X86:
        ops['pshufb 256']=('<32 x i8>','<32 x i8>','%r = call <32 x i8> @llvm.x86.avx2.pshuf.b(<32 x i8> %a, <32 x i8> %b)')
        ops['pshufb 128']=('<16 x i8>','<16 x i8>','%r = call <16 x i8> @llvm.x86.ssse3.pshuf.b.128(<16 x i8> %a, <16 x i8> %b)')
        ops['maddubs 256']=('<16 x i16>','<32 x i8>','%r = call <16 x i16> @llvm.x86.avx2.pmadd.ub.sw(<32 x i8> %a, <32 x i8> %b)')
        ops['maddwd 256']=('<8 x i32>','<16 x i16>','%r = call <8 x i32> @llvm.x86.avx2.pmadd.wd(<16 x i16> %a, <16 x i16> %b)')
        ops['any lane of 8 (vpermd)']=('<8 x i32>','<8 x i32>','%r = call <8 x i32> @llvm.x86.avx2.permd(<8 x i32> %a, <8 x i32> %b)')
    return ops


def more_operations(R):
    """And counts of a shift that a copy through memory hides, choices, and lanes looked for."""
    ops = {}
    for n,t in ((16,'i8'),(32,'i8'),(16,'i16'),(8,'i16'),(8,'i32'),(4,'i64'),(2,'i64'),(4,'i32')):
        v=f'<{n} x {t}>'; w=int(t[1:])
        for o in('lshr','shl','ashr'):
            for k in sorted({0,1,w//2,w-1,R.randrange(w)}):
                c='<'+', '.join(f'{t} {k}' for _ in range(n))+'>'
                ops[f'{o} {v} memory {k}']=(v,v,f'%p = alloca {v}, align 1\n store {v} {c}, ptr %p, align 1\n %q = alloca {v}, align 1\n call void @llvm.memcpy.p0.p0.i64(ptr %q, ptr %p, i64 {n*w//8}, i1 false)\n %n = load {v}, ptr %q, align 1\n %r = {o} {v} %a, %n')
            c='<'+', '.join(f'{t} {R.randrange(w)}' for _ in range(n))+'>'
            ops[f'{o} {v} memory mixed {c}']=(v,v,f'%p = alloca {v}, align 1\n store {v} {c}, ptr %p, align 1\n %n = load {v}, ptr %p, align 1\n %r = {o} {v} %a, %n')
        for p in('eq','ne','ugt','uge','ult','ule','sgt','sge','slt','sle'):
            ops[f'select {p} {v}']=(v,v,f'%c = icmp {p} {v} %a, %b\n %r = select <{n} x i1> %c, {v} %b, {v} %a')
            ops[f'select {p} zero {v}']=(v,v,f'%c = icmp {p} {v} %a, zeroinitializer\n %r = select <{n} x i1> %c, {v} %b, {v} %a')
            ops[f'bits not {p} {v}']=(f'i{n}',v,f'%c = icmp {p} {v} %a, %b\n %m = bitcast <{n} x i1> %c to i{n}\n %r = xor i{n} %m, -1')
            ops[f'mask {p} {v}']=(v,v,f'%c = icmp {p} {v} %a, %b\n %r = sext <{n} x i1> %c to {v}')
            ops[f'bits {p} {v}']=(f'i{n}',v,f'%c = icmp {p} {v} %a, %b\n %r = bitcast <{n} x i1> %c to i{n}')
    for n,t in ((16,'i8'),(32,'i8'),(8,'i16'),(4,'i32'),(8,'i32'),(4,'i64'),(2,'i64')):
        v=f'<{n} x {t}>'
        for o in('i64','i32'):
            ops[f'cttz.elts {o} {v}']=(o,v,f'%c = icmp eq {v} %a, %b\n %r = call {o} @llvm.experimental.cttz.elts.{o}.v{n}i1(<{n} x i1> %c, i1 false)')
            ops[f'cttz.elts lanes {o} {v}']=(o,v,f'%c = sub {v} %a, %b\n %r = call {o} @llvm.experimental.cttz.elts.{o}.v{n}{t}({v} %c, i1 false)')
    return ops


def declared(body):
    for result, name, given in set(re.findall(r'(<[^>]*>|i\d+|void) (@llvm[\w.]+)\(([^)]*)\)', body)):
        yield f"declare {result} {name}(" + ", ".join(re.sub(r' (%\w+|\d+|false)$', '', a.strip()) for a in re.split(r', (?=<|i\d|ptr)', given)) + ")"


def function(name, i, answer, given, body):
    n, lane = re.search(r'(\d+) x (i\d+)', given).groups()
    width = int(lane[1:])
    shift = re.match(r'(lshr|shl|ashr)', name)   # by less than a lane, or there is no answer
    most = "<" + ", ".join([f"{lane} {width - 1}"] * int(n)) + ">"
    counts = f" %bb = and {given} %b, {most}\n %kk = and {lane} %k, {width - 1}\n" if shift else f" %bb = or {given} %b, zeroinitializer\n %kk = or {lane} %k, 0\n"
    body = re.sub(r'%b\b', '%bb', re.sub(r'%k\b', '%kk', body))
    return lane, (f"define void @f{i}(ptr %x, ptr %y, ptr %out, {lane} %k) noinline {{\n %a = load {given}, ptr %x, align 1\n"
                  f" %b = load {given}, ptr %y, align 1\n{counts} {body}\n store {answer} %r, ptr %out, align 1\n ret void\n}}\n")


def program(ops, R):
    """All of them, and a main that writes what each gives for the same vectors."""
    code, declarations, calls, data = [], set(), "", b""
    for r in range(ROUNDS):
        x = bytes(R.randrange(256) for _ in range(64))
        y = bytes(R.choice([R.randrange(256), x[j], 0, 255, 128, 127]) for j in range(64)) if r % 3 else x
        if r % 4 == 1:
            same = R.randrange(0, 64, 8)
            y = y[:same] + x[same:]
        data += x + y
    for i, (name, (answer, given, body)) in enumerate(ops.items()):
        lane, text = function(name, i, answer, given, body)
        code.append(text)
        declarations.update(declared(body))
        for r in range(ROUNDS):
            calls += (f" call void @clear(ptr @out)\n call void @f{i}(ptr getelementptr (i8, ptr @data, i64 {r * 128}), ptr getelementptr (i8, ptr @data, i64 {r * 128 + 64}), "
                      f"ptr @out, {lane} {R.randrange(120)})\n %w{i}_{r} = call i64 @write(i32 1, ptr @out, i64 64)\n")
    text = "".join(f"\\{b:02X}" for b in data)
    return "\n".join([*sorted(declarations), "declare i64 @write(i32, ptr, i64)", f'@data = constant [{len(data)} x i8] c"{text}"', "@out = global [64 x i8] zeroinitializer, align 32",
                      "define void @clear(ptr %p) noinline {\n store [64 x i8] zeroinitializer, ptr %p\n ret void\n}", *code, f"define i32 @main() {{\n{calls} ret i32 0\n}}\n"])


def compared(folder, cpu, seed):
    R = random.Random(seed)
    ops = {**operations(), **more_operations(R)}
    if cpu != "x86-64-v3":
        ops = {k: v for k, v in ops.items() if "llvm.x86" not in v[2]}
    # Not compiled yet, and said as such by --count: a lane from anywhere in 32 bytes.
    ops.pop("any lane of 8 (vpermd)", None)
    names, file = list(ops), folder / f"{cpu}.ll"
    file.write_text(program(ops, R))
    ours, clangs = for_machine(cpu)
    subprocess.run([clang, "-O1", *clangs, "-w", file, "-o", folder / f"{cpu}-clang"], check=True)
    want = subprocess.run([folder / f"{cpu}-clang"], capture_output=True, check=True).stdout
    assert len(want) == len(names) * ROUNDS * 64
    said = []
    for level in ("-O0", "-O1", "-O2", "-O3"):
        exe = folder / f"{cpu}{level}"
        subprocess.run([tool, level, *ours, file, "-o", f"{exe}.o"], check=True)
        subprocess.run([clang, f"{exe}.o", "-o", exe], check=True)
        ran = subprocess.run([exe], capture_output=True)
        wrong = {names[at // 64 // ROUNDS] for at in range(0, len(want), 64) if ran.stdout[at:at + 64] != want[at:at + 64]}
        said.append((len(wrong) + (ran.returncode != 0), f"{cpu or platform.machine()} {level}: {len(names)} operations, {len(wrong)} wrong" + "".join(f"\n  {w}" for w in sorted(wrong)[:12])
                     + (f"\n  ends with {ran.returncode}" if ran.returncode else "")))
    return said


def instructions(command, made):
    p = subprocess.run(command, capture_output=True, text=True)
    if p.returncode:
        return None
    code = subprocess.run([llvm / "llvm-objdump", "-d", "--no-show-raw-insn", made], capture_output=True, text=True, check=True).stdout
    lines = [l for l in code.splitlines() if re.match(r'\s+[0-9a-f]+:\s', l)]
    return next((k + 1 for k, l in enumerate(lines) if re.search(r'\tret', l)), len(lines))


def counted(folder):
    ours, clangs = for_machine(MACHINES[-1])
    found = []
    for name, (answer, given, body) in operations().items():
        file = folder / "one.ll"
        lane = re.search(r'x (i\d+)', given)[1]
        file.write_text("\n".join(declared(body)) + f"\ndefine void @f(ptr %x, ptr %y, ptr %out, {lane} %k) {{\n %a = load {given}, ptr %x, align 1\n %b = load {given}, ptr %y, align 1\n {body}\n store {answer} %r, ptr %out, align 1\n ret void\n}}\n")
        a = instructions([tool, "-O3", *ours, file, "-o", folder / "a.o"], folder / "a.o")
        b = instructions([clang, "-O3", *clangs, "-w", "-c", file, "-o", folder / "b.o"], folder / "b.o")
        found.append((name, a, b))
    for name, a, b in sorted(found, key=lambda f: -((f[1] or 9999) / f[2])):
        if a is None or a > b + 1:
            print(f"{'none' if a is None else a:>5} {b:>4}  {name}")


with tempfile.TemporaryDirectory() as where:
    if sys.argv[1:] == ["--count"]:
        counted(Path(where))
    else:
        with futures.ThreadPoolExecutor(len(MACHINES)) as crew:
            told = [s for said in crew.map(lambda cpu: compared(Path(where), cpu, int(sys.argv[1]) if sys.argv[1:] else 1), MACHINES) for s in said]
        print("\n".join(text for _, text in told))
        sys.exit(any(bad for bad, _ in told))
