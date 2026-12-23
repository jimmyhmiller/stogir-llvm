"""Random functions on vectors of 32 bytes in LLVM IR, compiled here and by clang, and what they do
to memory compared. They read and write one buffer at places that overlap, take halves and lanes
apart, hand vectors round loops, more than there are registers for some, count and test the signs of
comparisons, and call code that keeps no vector register. Each function has the features of one of
FEATURES, so that some have AVX2 and some do without what it brings.

    python3 test/random_vectors.py COUNT [FIRST]    COUNT files of FUNCTIONS functions each
"""
import concurrent.futures as futures
import os
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
tool = Path(os.environ.get("STOGIR", root / "out/stogir-llvm"))
llvm = Path(subprocess.check_output([os.environ.get("LLVM_CONFIG", "llvm-config"), "--bindir"], text=True).strip())
clang = os.environ.get("CLANG", str(llvm / "clang"))
FUNCTIONS = 40
SIZE = 1024
WIDTHS = {8: 32, 16: 16, 32: 8, 64: 4}
AVX2 = "+avx,+avx2,+bmi,+bmi2,+cmov,+cx8,+fxsr,+lzcnt,+mmx,+popcnt,+sse,+sse2,+sse3,+sse4.1,+sse4.2,+ssse3,+x87"
SSE41 = "+cmov,+cx8,+fxsr,+mmx,+sse,+sse2,+sse3,+sse4.1,+ssse3,+x87"
FEATURES = [AVX2, AVX2, AVX2, AVX2.replace(",+popcnt", ",-popcnt"), AVX2.replace(",+bmi2", ""), SSE41, "+cx8,+fxsr,+mmx,+sse,+sse2,+x87"]

DRIVER = """
#include <stdio.h>
#include <string.h>
#include <stdint.h>
extern uint64_t (*const functions[])(unsigned char *, uint64_t); extern const int count;
static uint64_t state;
static uint64_t next(void) { state = state * 6364136223846793005u + 1442695040888963407u; return state >> 24; }
/* What a call may do to the registers it need not keep. */
void outside(unsigned char *p) {
    __asm__ volatile("pcmpeqd %%xmm0,%%xmm0\\n movdqa %%xmm0,%%xmm1\\n movdqa %%xmm0,%%xmm2\\n movdqa %%xmm0,%%xmm3\\n movdqa %%xmm0,%%xmm4\\n"
        "movdqa %%xmm0,%%xmm5\\n movdqa %%xmm0,%%xmm6\\n movdqa %%xmm0,%%xmm7\\n movdqa %%xmm0,%%xmm8\\n movdqa %%xmm0,%%xmm9\\n movdqa %%xmm0,%%xmm10\\n"
        "movdqa %%xmm0,%%xmm11\\n movdqa %%xmm0,%%xmm12\\n movdqa %%xmm0,%%xmm13\\n movdqa %%xmm0,%%xmm14\\n movdqa %%xmm0,%%xmm15"
        ::: "xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15");
    p[7] ^= 0x5a; p[40]++;
}
int main(void) {
    static unsigned char room[SIZE + 64]; unsigned char *p = room + 16;
    for (int f = 0; f < count; f++) for (int round = 0; round < 6; round++) {
        state = f * 97 + round;
        /* Bytes that are often the same, so that comparisons come out both ways. */
        for (int i = 0; i < SIZE; i++) { uint64_t r = next(); p[i] = round == 0 ? 0 : round == 1 ? 255 : r & 1 ? r >> 8 : (r >> 8) & 3; }
        uint64_t got = functions[f](p, round), sum = 0;
        for (int i = 0; i < SIZE; i++) sum = (sum ^ p[i]) * 1099511628211u + (sum >> 40);
        printf("f%d %d %016llx %016llx\\n", f, round, (unsigned long long)got, (unsigned long long)sum);
    }
    return 0;
}
""".replace("SIZE", str(SIZE))


class Function:
    def __init__(self, r, number, features):
        self.r, self.number, self.features, self.text, self.names = r, number, features, [], 0
        self.vectors, self.words, self.used, self.block, self.blocks = [], ["%n"], set(), "entry", 0

    def put(self, what):
        self.names += 1
        self.text.append(f"  %v{self.names} = {what}")
        return f"%v{self.names}"

    def cast(self, v, to):
        return self.put(f"bitcast <32 x i8> {v} to {to}")

    def back(self, v, of):
        v = self.put(f"bitcast {of} {v} to <32 x i8>")
        self.vectors.append(v)
        return v

    def vector(self):
        # Mostly what was made last, so that chains grow.
        return self.r.choice(self.vectors[-6:] if self.r.random() < 0.6 else self.vectors)

    def place(self, bytes=32):
        at = self.r.randrange(0, (SIZE - bytes) // 16) * 16 + (0 if self.r.random() < 0.8 else self.r.randrange(16))
        return self.put(f"getelementptr i8, ptr %p, i64 {at}")

    def load(self):
        v = self.put(f"load <32 x i8>, ptr {self.place()}, align {self.r.choice([1, 1, 16])}".replace("align 16", "align 1"))
        self.vectors.append(v)

    def halves(self):
        # Two reads of 16, the high one first now and then, with something between them now and then.
        at = self.r.randrange(0, SIZE // 16 - 2) * 16
        got = {}
        order = [0, 16]
        self.r.shuffle(order)
        for k in order:
            a = self.put(f"getelementptr i8, ptr %p, i64 {at + k}")
            got[k] = self.put(f"load <16 x i8>, ptr {a}, align 1")
            if self.r.random() < 0.3:
                self.store(16)
        self.vectors.append(self.put(f"shufflevector <16 x i8> {got[0]}, <16 x i8> {got[16]}, <32 x i32> <{', '.join(f'i32 {i}' for i in range(32))}>"))

    def store(self, bytes=None):
        v = self.vector() if self.vectors else None
        if v is None:
            return
        if (bytes or self.r.choice([32, 32, 32, 16])) == 32:
            self.text.append(f"  store <32 x i8> {v}, ptr {self.place()}, align 1")
        else:
            first = self.r.choice([0, 16])
            h = self.put(f"shufflevector <32 x i8> {v}, <32 x i8> poison, <16 x i32> <{', '.join(f'i32 {first + i}' for i in range(16))}>")
            self.text.append(f"  store <16 x i8> {h}, ptr {self.place(16)}, align 1")

    def through_word(self):
        # A place that is only known by what was read.
        w = self.put(f"load i8, ptr {self.place(1)}, align 1")
        w = self.put(f"zext i8 {w} to i64")
        a = self.put(f"getelementptr i8, ptr %p, i64 {w}")
        if self.r.random() < 0.5:
            self.vectors.append(self.put(f"load <32 x i8>, ptr {a}, align 1"))
        else:
            self.text.append(f"  store <32 x i8> {self.vector()}, ptr {a}, align 1")

    def arithmetic(self):
        width = self.r.choice(list(WIDTHS))
        ty = f"<{WIDTHS[width]} x i{width}>"
        op = self.r.choice(["add", "sub", "xor", "and", "or", "add", "sub", "mul" if width in (16, 32) else "xor"])
        a, b = self.cast(self.vector(), ty), self.cast(self.vector(), ty)
        self.back(self.put(f"{op} {ty} {a}, {b}"), ty)

    def shift(self):
        width = self.r.choice([16, 32, 64])
        ty = f"<{WIDTHS[width]} x i{width}>"
        op = self.r.choice(["shl", "lshr", "ashr"])
        a = self.cast(self.vector(), ty)
        if self.r.random() < 0.7:
            k = self.r.randrange(1, width)
            by = f"<{', '.join(f'i{width} {k}' for _ in range(WIDTHS[width]))}>"
        else:
            b = self.cast(self.vector(), ty)
            by = self.put(f"and {ty} {b}, <{', '.join(f'i{width} {width - 1}' for _ in range(WIDTHS[width]))}>")
        self.back(self.put(f"{op} {ty} {a}, {by}"), ty)

    def least(self):
        width = self.r.choice([8, 16, 32])
        ty = f"<{WIDTHS[width]} x i{width}>"
        name = self.r.choice(["smin", "smax", "umin", "umax", "uadd.sat", "usub.sat", "sadd.sat", "ssub.sat"])
        a, b = self.cast(self.vector(), ty), self.cast(self.vector(), ty)
        full = f"@llvm.{name}.v{WIDTHS[width]}i{width}"
        self.used.add(f"declare {ty} {full}({ty}, {ty})")
        self.back(self.put(f"call {ty} {full}({ty} {a}, {ty} {b})"), ty)

    def compared(self, width=None):
        width = width or self.r.choice(list(WIDTHS))
        ty = f"<{WIDTHS[width]} x i{width}>"
        a = self.cast(self.vector(), ty)
        b = "zeroinitializer" if self.r.random() < 0.3 else self.cast(self.vector(), ty)
        return self.put(f"icmp {self.r.choice(['eq', 'eq', 'ne', 'sgt', 'slt', 'ugt', 'ule'])} {ty} {a}, {b}"), width, ty

    def chosen(self):
        m, width, ty = self.compared()
        if self.r.random() < 0.4:
            self.back(self.put(f"sext <{WIDTHS[width]} x i1> {m} to {ty}"), ty)
        else:
            a, b = self.cast(self.vector(), ty), self.cast(self.vector(), ty)
            self.back(self.put(f"select <{WIDTHS[width]} x i1> {m}, {ty} {a}, {ty} {b}"), ty)

    def signs(self):
        m, width, _ = self.compared(8 if self.r.random() < 0.7 else None)
        n = WIDTHS[width]
        w = self.put(f"bitcast <{n} x i1> {m} to i{n}")
        if n < 32:
            w = self.put(f"zext i{n} {w} to i32")
        how = self.r.randrange(6)
        if how == 0:
            w = self.put(f"zext i1 {self.put(f'icmp {self.r.choice(['eq', 'ne'])} i32 {w}, 0')} to i32")
        elif how in (1, 2):
            if self.r.random() < 0.3:
                w = self.put(f"shl i32 {w}, 16")
            self.used.add("declare i32 @llvm.ctpop.i32(i32)")
            w = self.put(f"call i32 @llvm.ctpop.i32(i32 {w})")
        elif how == 3:
            self.used.add("declare i32 @llvm.cttz.i32(i32, i1)")
            w = self.put(f"call i32 @llvm.cttz.i32(i32 {w}, i1 false)")
        other = self.put(f"trunc i64 {self.r.choice(self.words)} to i32")
        if self.r.random() < 0.5:
            # Comes round in 32 bits before it is made wider.
            self.words.append(self.put(f"zext i32 {self.put(f'add i32 {w}, {other}')} to i64"))
        else:
            o = self.put(f"zext i32 {self.put(f'add i32 {other}, -3')} to i64")
            self.words.append(self.put(f"add i64 {self.put(f'zext i32 {w} to i64')}, {o}"))

    def lanes(self):
        # Within each half alike, or of its own in each; of integers and floats.
        ty, n = self.r.choice([("i8", 32), ("i16", 16), ("i32", 8), ("i64", 4), ("float", 8), ("double", 4)])
        half, ty = n // 2, f"<{n} x {ty}>"
        a, b = self.cast(self.vector(), ty), self.cast(self.vector(), ty)
        kind = self.r.randrange(5)
        if kind == 0:      # which of two, lane by lane, the same in both halves or not
            one = [self.r.randrange(2) for _ in range(n)]
            if self.r.random() < 0.6:
                one[half:] = one[:half]
            m = [i + n * one[i] for i in range(n)]
        elif kind == 1:    # one from each of two, as shufpd and shufps
            at = [self.r.randrange(half) for _ in range(half)]
            m = [at[i % half] + (i // half) * half + (n if i % half >= half // 2 else 0) for i in range(n)]
        elif kind == 2:    # turns, as punpck
            up = self.r.choice([0, half // 2])
            m = [(i // half) * half + up + (i % half) // 2 + (n if i % 2 else 0) for i in range(n)]
        elif kind == 3:    # on by some, as palignr
            by = self.r.randrange(half)
            m = [(i // half) * half + (i % half + by if i % half + by < half else i % half + by - half + n) for i in range(n)]
        else:
            m = [self.r.randrange(2 * n) for _ in range(n)]
        self.back(self.put(f"shufflevector {ty} {a}, {ty} {b}, <{n} x i32> <{', '.join(f'i32 {i}' for i in m)}>"), ty)

    def floats(self):
        # Of small whole numbers, so that every sum and product is the same whoever makes it.
        a = [self.put(f"and <8 x i32> {self.cast(self.vector(), '<8 x i32>')}, <{', '.join(['i32 255'] * 8)}>") for _ in range(2)]
        a = [self.put(f"sitofp <8 x i32> {x} to <8 x float>") for x in a]
        x = self.put(f"{self.r.choice(['fadd', 'fsub', 'fmul'])} <8 x float> {a[0]}, {a[1]}")
        self.back(self.put(f"fptosi <8 x float> {x} to <8 x i32>"), "<8 x i32>")

    def outside(self):
        self.used.add("declare void @outside(ptr)")
        self.text.append("  call void @outside(ptr %p)")

    def label(self, name):
        self.text.append(f"{name}:")
        self.block = name

    def either(self):
        self.blocks += 1
        k, w = self.blocks, self.r.choice(self.words)
        c = self.put(f"icmp {self.r.choice(['eq', 'ult'])} i64 {self.put(f'and i64 {w}, 3')}, {self.r.randrange(1, 3)}")
        old = [self.vector() for _ in range(self.r.randrange(1, 4))]
        before = self.block
        vectors, words = list(self.vectors), list(self.words)
        self.text.append(f"  br i1 {c}, label %some{k}, label %on{k}")
        self.label(f"some{k}")
        for _ in range(self.r.randrange(1, 5)):
            self.step(False)
        new = [self.vector() for _ in old]
        after = self.block
        self.text.append(f"  br label %on{k}")
        self.label(f"on{k}")
        self.vectors, self.words = vectors, words
        for a, b in zip(old, new):
            self.vectors.append(self.put(f"phi <32 x i8> [ {a}, %{before} ], [ {b}, %{after} ]"))

    def loop(self):
        self.blocks += 1
        k, n = self.blocks, self.r.choice([1, 2, 3, 5, 9, 17, 19])
        start = [self.vector() for _ in range(n)]
        before = self.block
        self.text.append(f"  br label %round{k}")
        self.label(f"round{k}")
        at = len(self.text)
        phis = []
        for _ in range(n):
            self.names += 1
            phis.append(f"%v{self.names}")
        self.names += 1
        i = f"%v{self.names}"
        vectors, words = list(self.vectors), list(self.words)
        self.vectors.extend(phis)
        self.words.append(i)
        made = len(self.vectors)
        for _ in range(self.r.randrange(1, 7)):
            self.step(False)
        made = self.vectors[made:]
        how = self.r.random()
        if how < 0.5:       # handed round
            come = phis[1:] + [self.r.choice(made) if made else phis[0]]
        else:
            come = [self.r.choice(made) if made and self.r.random() < 0.6 else self.r.choice(phis) for _ in phis]
        j = self.put(f"add i64 {i}, 1")
        c = self.put(f"icmp ult i64 {j}, {self.r.choice(['%n', '3', '7'])}")
        after = self.block
        heads = [f"  {p} = phi <32 x i8> [ {a}, %{before} ], [ {b}, %{after} ]" for p, a, b in zip(phis, start, come)]
        self.text[at:at] = heads + [f"  {i} = phi i64 [ 0, %{before} ], [ {j}, %{after} ]"]
        self.text.append(f"  br i1 {c}, label %round{k}, label %out{k}")
        self.label(f"out{k}")
        # (What the body made is there after it, as it goes round at least once.)
        self.vectors, self.words = vectors + phis + come, words + [i]

    def step(self, outer=True):
        ways = [self.load, self.load, self.halves, self.store, self.store, self.arithmetic, self.arithmetic, self.arithmetic,
                self.shift, self.least, self.chosen, self.chosen, self.signs, self.signs, self.lanes, self.lanes, self.lanes,
                self.floats, self.through_word]
        if self.r.random() < 0.05:
            return self.outside()
        if outer and self.r.random() < 0.15:
            return self.r.choice([self.either, self.loop])()
        self.r.choice(ways)()

    def whole(self):
        for _ in range(2):
            self.load()
        for _ in range(self.r.randrange(4, 28)):
            self.step()
        for v in self.vectors[-self.r.randrange(1, 4):]:
            self.text.append(f"  store <32 x i8> {v}, ptr {self.place()}, align 1")
        got = "0"
        for w in self.words[-4:]:
            got = self.put(f"add i64 {self.put(f'mul i64 {got}, 31')}, {w}")
        return "\n".join([f"define i64 @f{self.number}(ptr %p, i64 %n) #{self.number} {{", "entry:", *self.text, f"  ret i64 {got}", "}"])


def program(seed):
    r = random.Random(seed)
    parts, used, attributes = [], set(), []
    for k in range(FUNCTIONS):
        f = Function(r, k, r.choice(FEATURES))
        parts.append(f.whole())
        used |= f.used
        attributes.append(f'attributes #{k} = {{ nounwind "target-cpu"="x86-64" "target-features"="{f.features}" }}')
    table = ", ".join(f"ptr @f{k}" for k in range(FUNCTIONS))
    return "\n".join(['target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"',
                      'target triple = "x86_64-unknown-linux-gnu"', *sorted(used),
                      f"@functions = constant [{FUNCTIONS} x ptr] [{table}]", f"@count = constant i32 {FUNCTIONS}", *parts, *attributes, ""])


def run(*command, **more):
    r = subprocess.run([str(x) for x in command], capture_output=True, text=True, timeout=300, **more)
    if r.returncode:
        raise RuntimeError(f"{' '.join(map(str, command))}: {r.returncode}\n{r.stdout[-800:]}{r.stderr[-800:]}")
    return r.stdout


def tried(seed, folder, driver):
    """What went wrong with the program of SEED, and how many of its functions have registers of 32 bytes."""
    name = folder / f"s{seed}"
    ir = Path(f"{name}.ll")
    ir.write_text(program(seed))
    try:
        run(clang, "-O1", "-c", ir, "-o", f"{name}.want.o")
        run(clang, driver, f"{name}.want.o", "-o", f"{name}.want")
        want = run(f"{name}.want").splitlines()
    except (RuntimeError, subprocess.TimeoutExpired) as e:
        return [f"seed {seed}: LLVM: {e}"], 0
    wrong, wide = [], 0
    for level in ("1", "2", "3"):
        try:
            run(tool, f"-O{level}", ir, "-o", f"{name}.o")
            run(clang, driver, f"{name}.o", "-o", f"{name}.got")
            got = run(f"{name}.got").splitlines()
            bad = sorted({a.split()[0] for a, b in zip(want, got) if a != b}, key=lambda f: int(f[1:]))
            if bad or len(want) != len(got):
                wrong.append(f"seed {seed} -O{level}: {' '.join(bad)} differ from LLVM's")
            if level == "2":
                code = run("objdump", "-d", "--no-show-raw-insn", f"{name}.o")
                wide = sum("%ymm" in f for f in re.split(r"\n\n", code))
        except (RuntimeError, subprocess.TimeoutExpired) as e:
            wrong.append(f"seed {seed} -O{level}: {e}")
    if not wrong:
        for f in folder.glob(f"s{seed}.*"):
            f.unlink()
    return wrong, wide


if __name__ == "__main__":
    count, first = int(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 1
    folder = Path(tempfile.mkdtemp(prefix="random-vectors-"))
    (folder / "driver.c").write_text(DRIVER)
    driver = folder / "driver.o"
    run(clang, "-O1", "-c", folder / "driver.c", "-o", driver)
    failed = wides = 0
    with futures.ThreadPoolExecutor(int(os.environ.get("JOBS", "4"))) as pool:
        for wrong, wide in pool.map(lambda s: tried(s, folder, driver), range(first, first + count)):
            wides += wide
            failed += bool(wrong)
            for w in wrong:
                print(w, flush=True)
    print(f"{count} programs of {FUNCTIONS} functions at 3 levels, {wides} functions with registers of 32 bytes at -O2, {failed} programs failed")
    if failed:
        print(f"what failed is in {folder}")
    sys.exit(failed > 0)
