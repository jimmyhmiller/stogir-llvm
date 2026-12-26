"""Random programs that work on two or four numbers at once, lane by lane: gathered from structures
and written back to them, compared, chosen between, divided where that may be done, carried round
branches, and here and there one lane read alone. What each prints has to be what clang makes of it
at -O0.

    python3 test/wide.py [FIRST] [LAST]        300 of them without any numbers; a minute for 1000

One that fails is left in out/wide.
"""
import concurrent.futures as futures
import os
import random
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
tool = os.environ.get("STOGIR_LLVM", root / "out/stogir-llvm")
llvm = subprocess.check_output([os.environ.get("LLVM_CONFIG", "llvm-config"), "--bindir"], text=True).strip()
clang = os.environ.get("CLANG", llvm + "/clang")
folder = root / "out/wide"
FIELDS = "abcdegh"


class Program:
    def __init__(self, seed):
        self.random = random.Random(seed)
        self.seed = seed
        self.type = self.random.choice(["float", "float", "float", "double"])
        self.lanes = "xyzw"[:4 if self.type == "float" else self.random.choice([2, 4])]
        self.members = self.random.randint(4, 9)
        self.lines, self.values, self.named = [], [], 0

    def say(self, line):
        self.lines.append(line)

    def each(self, text):
        return "{" + ", ".join(text(lane) for lane in self.lanes) + "}"

    def new(self, value):
        self.named += 1
        self.values.append(f"v{self.named}")
        self.say(f"V v{self.named} = {value};")

    def any(self, last=None):
        return self.random.choice(self.values[-last:] if last else self.values)

    def member(self):
        return f"c->m{self.random.randrange(self.members)}"

    def lane(self):
        return self.random.choice(self.lanes)

    def step(self, deep=0):
        r, kind = self.random, self.random.random()
        if kind < .62:
            op = r.choice(["add", "sub", "mul"] * 2 + ["most", "least", "neg"])
            self.new(f"neg({self.any()})" if op == "neg" else f"{op}({self.any(8)}, {self.any()})")
        elif kind < .72:
            self.say(f"{self.member()} = {self.any(6)};")
        elif kind < .78:
            self.say(f"sum += {self.any()}.{self.lane()};")
        elif kind < .84:
            self.say(f"if ({self.any()}.{self.lane()} > {self.any()}.{self.lane()}) {self.any()}.{self.lane()} = {self.any()}.{self.lane()};")
        elif kind < .9:
            self.new(f"over({self.any()}, {self.any()})")
        elif deep < 2:
            before, asked = len(self.values), self.any()
            self.say("if (!(" + " && ".join(f"{asked}.{lane} == 0" for lane in self.lanes) + f") || sum < {r.randint(-9, 9)}) {{")
            for _ in range(r.randint(1, 5)):
                self.step(deep + 1)
            for _ in range(r.randint(1, 2)):
                self.say(f"{r.choice(self.values[:before])} = {self.any()};")
            self.say("}")
            del self.values[before:]

    def text(self):
        r, T, V, each = self.random, self.type, len(self.lanes), self.each
        say = self.say
        say("#include <stdio.h>\n#include <string.h>\n#pragma STDC FP_CONTRACT OFF")
        say(f"typedef struct {{ {T} {', '.join(self.lanes)}; }} V;")
        say(f"typedef struct {{ {T} a, b, c; int f; {T} d, e, g, h; }} B;")
        say("typedef struct { int i[4]; V " + ", ".join(f"m{k}" for k in range(self.members)) + "; } C;")
        for name, op in ("add", "+"), ("sub", "-"), ("mul", "*"):
            say(f"static inline V {name}(V p, V q) {{ return (V){each(lambda l: f'p.{l} {op} q.{l}')}; }}")
        for name, op in ("most", ">="), ("least", "<="):
            say(f"static inline V {name}(V p, V q) {{ return (V){each(lambda l: f'p.{l} {op} q.{l} ? p.{l} : q.{l}')}; }}")
        say(f"static inline V neg(V p) {{ return (V){each(lambda l: f'-p.{l}')}; }}")
        say(f"static inline V over(V p, V q) {{ return (V){each(lambda l: f'q.{l} > 0 ? p.{l} / q.{l} : 0')}; }}")
        say(f"__attribute__((noinline)) {T} work(B *restrict bodies, C *all, int n, {T} k) {{")
        say(f"{T} sum = 0;\nfor (int j = 0; j < n; j++) {{\nC *c = all + j;")
        for _ in range(r.randint(1, 4)):
            field = r.choice(FIELDS)
            if r.random() < .5:
                self.new("{0}")
                for at, lane in enumerate(self.lanes):
                    say(f"if (c->i[{at}] >= 0) {self.values[-1]}.{lane} = bodies[c->i[{at}]].{field};")
            else:
                self.new(each(lambda l: f"bodies[c->i[{self.lanes.index(l)}] & 15].{field}"))
        for k in range(self.members):
            if r.random() < .7:
                self.new(f"c->m{k}")
        if r.random() < .6:
            self.new(each(lambda l: "k"))
        for _ in range(r.randint(8, 45)):
            self.step()
        for _ in range(r.randint(1, 5)):
            say(f"{self.member()} = {self.any(8)};")
        for _ in range(r.randint(0, 4)):
            field, value, asked = r.choice(FIELDS), self.any(8), r.random() < .6
            for at, lane in enumerate(self.lanes):
                say((f"if (c->i[{at}] >= 0) " if asked else "") + f"bodies[c->i[{at}] & 15].{field} = {value}.{lane};")
        say("}\nreturn sum;\n}")
        say(f"static unsigned seed = {self.seed}u;")
        say("static unsigned turn(void) { return seed = seed * 1103515245u + 12345u; }")
        say(f"static {T} next(void) {{ turn(); return (seed >> 28) == 3 ? 0 : ({T})((int)(seed >> 12) % 33 - 16) / 8; }}")
        # Which no-number it is, is not said by the language.
        say(f"static void tell({T} x) {{ printf(\"%a \", x == x ? (double)x : 1e300); }}")
        say("int main(void) {\nstatic B bodies[17];\nstatic C all[6];\nfor (int i = 0; i < 16; i++) {")
        say(" ".join(f"bodies[i].{f} = next();" for f in FIELDS) + "\n}\nfor (int i = 0; i < 6; i++) {")
        say("for (int j = 0; j < 4; j++) all[i].i[j] = (int)(turn() >> 20) % 16;\nif (i & 1) all[i].i[i & 3] = -1;")
        say(f"{T} *m = &all[i].m0.x;\nfor (int j = 0; j < {self.members * V}; j++) m[j] = next();\n}}")
        say("tell(work(bodies, all, 6, next()));\nfor (int i = 0; i < 16; i++) {")
        say(" ".join(f"tell(bodies[i].{f});" for f in FIELDS) + '\nprintf("%d\\n", bodies[i].f);\n}')
        say(f"for (int i = 0; i < 6; i++) {{\n{T} *m = &all[i].m0.x;\nfor (int j = 0; j < {self.members * V}; j++) tell(m[j]);\nputs(\"\");\n}}\nreturn 0;\n}}")
        return "\n".join(self.lines) + "\n"


def run(*command):
    r = subprocess.run([str(x) for x in command], capture_output=True, text=True, timeout=30)
    if r.returncode:
        raise RuntimeError((r.stderr + r.stdout)[:400] or f"ended with {r.returncode}")
    return r.stdout


def one(seed):
    source = folder / f"{seed}.c"
    names = [source.with_suffix(end) for end in (".c", ".want", ".bc", ".o", ".got")]
    source.write_text(Program(seed).text())
    run(clang, "-O0", "-w", source, "-o", names[1])
    want = run(names[1])
    run(clang, "-O2", "-w", "-Xclang", "-disable-llvm-passes", "-emit-llvm", "-c", source, "-o", names[2])
    try:
        run(tool, "-O2", "--ignore-stack-protector", names[2], "-o", names[3])
        run(clang, names[3], "-o", names[4])
        got = run(names[4])
    except RuntimeError as e:
        return f"{seed}: {' '.join(str(e).split())}"
    if got != want:
        return f"{seed}: wrong"
    for name in names:
        name.unlink()


first = int(sys.argv[1]) if len(sys.argv) > 1 else 1
last = int(sys.argv[2]) if len(sys.argv) > 2 else first + 299
folder.mkdir(parents=True, exist_ok=True)
with futures.ThreadPoolExecutor(os.cpu_count()) as pool:
    bad = [b for b in pool.map(one, range(first, last + 1)) if b]
for b in bad[:20]:
    print(b)
print(f"{last - first + 1} programs, {len(bad)} failed")
sys.exit(bool(bad))
