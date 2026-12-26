"""Random functions on vectors of booleans, against clang -O0: made by comparing, joined, parted, chosen by,
widened and cut again, and asked whether all or none hold; of 2 to 32 lanes, whatever the machine it runs on.

    random_masks.py COUNT [FIRST]
"""

import concurrent.futures as cf
import os
import platform
import random
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

C = shutil.which("clang")
T = str(Path(__file__).resolve().parent.parent / "out/stogir-llvm")
D = tempfile.mkdtemp(prefix="random-masks-")
TRIPLE = "arm64-apple-macosx26.0.0" if platform.system() == "Darwin" else f"{platform.machine()}-unknown-linux-gnu"
PRED = "eq ne ugt uge ult ule sgt sge slt sle".split()


def fn(r, k):
    b = []
    n = [0]

    def v(e):
        n[0] += 1
        b.append(f"  %v{n[0]} = {e}")
        return f"%v{n[0]}"

    L = r.choice([2, 4, 8, 16, 32, 3, 6, 12])
    masks = {}

    def vec(l, w):
        x = v(f"load <{l} x i{w}>, ptr %p, align 1") if r.random() < 0.5 else v(f"load <{l} x i{w}>, ptr %q, align 1")
        return x

    def mask(l, d):
        o = r.random()
        if d == 0 or o < 0.3:
            w = r.choice([8, 16, 32, 64])
            x = vec(l, w)
            y = vec(l, w)
            return v(f"icmp {r.choice(PRED)} <{l} x i{w}> {x}, {y}")
        if o < 0.45:
            a, c = mask(l, d - 1), mask(l, d - 1)
            return v(f"{r.choice(['and', 'or', 'xor'])} <{l} x i1> {a}, {c}")
        if o < 0.6:
            a = mask(l, d - 1)
            w = r.choice([8, 16, 32])
            z = v(f"{r.choice(['zext', 'sext'])} <{l} x i1> {a} to <{l} x i{w}>")
            return v(f"trunc <{l} x i{w}> {z} to <{l} x i1>")
        if o < 0.75 and l % 2 == 0:
            a, c = mask(l // 2, d - 1), mask(l // 2, d - 1)
            s = ", ".join(f"i32 {i}" for i in range(l))
            return v(f"shufflevector <{l // 2} x i1> {a}, <{l // 2} x i1> {c}, <{l} x i32> <{s}>")
        if o < 0.9 and l <= 16:
            a = mask(2 * l, d - 1)
            f = r.choice([0, l, r.randrange(l + 1)])
            s = ", ".join(f"i32 {f + i}" for i in range(l))
            return v(f"shufflevector <{2 * l} x i1> {a}, <{2 * l} x i1> poison, <{l} x i32> <{s}>")
        a, c, e = mask(l, d - 1), mask(l, d - 1), mask(l, d - 1)
        return v(f"select <{l} x i1> {a}, <{l} x i1> {c}, <{l} x i1> {e}")

    m = mask(L, 3)
    w = r.choice([8, 16, 32, 64])
    x, y = vec(L, w), vec(L, w)
    s = v(f"select <{L} x i1> {m}, <{L} x i{w}> {x}, <{L} x i{w}> {y}")
    b.append(f"  store <{L} x i{w}> {s}, ptr %o, align 1")
    i = v(f"bitcast <{L} x i1> {m} to i{L}")
    res = v(f"icmp {r.choice(['eq', 'ne'])} i{L} {i}, {r.choice([0, -1, -1, 0, 1])}")
    z = v(f"zext i1 {res} to i64")
    z2 = v(f"zext i{L} {i} to i64")
    t = v(f"shl i64 {z2}, 1")
    q = v(f"or i64 {t}, {z}")
    use = r.random() < 0.5
    return f"define i64 @f{k}(ptr %p, ptr %q, ptr %o) {{\n" + "\n".join(b) + f"\n  ret i64 {q if use else z}\n}}\n"


N = 12
DR = (
    "#include <stdio.h>\n#include <string.h>\ntypedef unsigned char B;\n"
    + "".join(f"long f{k}(B*,B*,B*);\n" for k in range(N))
    + """static unsigned long s=88172645463325252ul; static unsigned long R(void){s^=s<<13;s^=s>>7;s^=s<<17;return s;}
int main(){ long(*F[])(B*,B*,B*)={"""
    + ",".join(f"f{k}" for k in range(N))
    + """}; B p[512],q[512],o[512];
for(int k=0;k<"""
    + str(N)
    + """;k++) for(int t=0;t<40;t++){ int how=t%5; for(int i=0;i<512;i++){p[i]=how==0?0:how==1?R():R()&1?255:0; q[i]=how<=1?R():(R()%4?p[i]:R()); if(how==0)q[i]=0; } memset(o,0,512); long r=F[k](p,q,o); unsigned long h=0; for(int i=0;i<512;i++)h=h*31+o[i]; printf("f%d %d %lx %lx\\n",k,t,r,h);} }"""
)
open(D + "/d.c", "w").write(DR)
subprocess.run([C, "-O1", "-c", D + "/d.c", "-o", D + "/d.o"], check=True)


def one(seed):
    r = random.Random(seed)
    f = f"{D}/{seed}"
    open(f + ".ll", "w").write(f'target triple = "{TRIPLE}"\n' + "".join(fn(r, k) for k in range(N)))

    def go(cmd, o):
        x = subprocess.run(cmd, capture_output=True, text=True)
        if x.returncode:
            return "ERR " + x.stderr[-300:]
        subprocess.run([C, D + "/d.o", f + o + ".o", "-o", f + o], check=True, capture_output=True)
        return subprocess.run([f + o], capture_output=True, text=True).stdout

    a = go([C, "-O0", "-Wno-everything", "-c", f + ".ll", "-o", f + "l.o"], "l")
    out = []
    for l in ("0", "1", "2"):
        b = go([T, "-O" + l, f + ".ll", "-o", f + "s.o"], "s")
        if a != b:
            out.append(
                f"{seed} -O{l}: "
                + (
                    b[:300]
                    if b.startswith("ERR")
                    else a[:200]
                    if a.startswith("ERR")
                    else " ".join(sorted({x.split()[0] for x, y in zip(a.splitlines(), b.splitlines()) if x != y}))
                )
            )
    return out


n, fst = int(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 1
bad = 0
with cf.ThreadPoolExecutor(6) as e:
    for o in e.map(one, range(fst, fst + n)):
        bad += bool(o)
        [print(x) for x in o[:1]] if bad < 8 else None
print(n, "programs,", bad, "failed", D)
sys.exit(bad > 0)
