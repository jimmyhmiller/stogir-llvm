#!/usr/bin/env python3
"""Write translate/cpus.coil: the features each x86-64 CPU name has, as LLVM's own
clang says (the macros of `-march=NAME`). Run it again for a new LLVM:
  tools/cpus.py PATH/TO/llvm/bin > translate/cpus.coil"""
import re, subprocess, sys
bin = sys.argv[1]
MACROS = [('__SSE__', 'sse'), ('__SSE2__', 'sse2'), ('__SSE3__', 'sse3'), ('__SSSE3__', 'ssse3'),
          ('__SSE4_1__', 'sse4.1'), ('__SSE4_2__', 'sse4.2'), ('__POPCNT__', 'popcnt'), ('__AVX__', 'avx'),
          ('__AVX2__', 'avx2'), ('__FMA__', 'fma'), ('__F16C__', 'f16c'), ('__BMI__', 'bmi'), ('__BMI2__', 'bmi2'),
          ('__LZCNT__', 'lzcnt'), ('__MOVBE__', 'movbe'), ('__PCLMUL__', 'pclmul'), ('__AES__', 'aes'),
          ('__SHA__', 'sha'), ('__ADX__', 'adx'), ('__CRC32__', 'crc32'), ('__XSAVE__', 'xsave'),
          ('__GCC_HAVE_SYNC_COMPARE_AND_SWAP_16', 'cx16'), ('__AVX512F__', 'avx512f'), ('__AVX512BW__', 'avx512bw'),
          ('__AVX512DQ__', 'avx512dq'), ('__AVX512VL__', 'avx512vl'), ('__AVX512CD__', 'avx512cd')]
help = subprocess.run([bin + '/llc', '-mtriple=x86_64-linux-gnu', '-mcpu=help'], capture_output=True, text=True)
cpus = re.findall(r'^  (\S+)\s+- Select the', help.stdout + help.stderr, re.M)
rows = []
for cpu in cpus:
    r = subprocess.run([bin + '/clang', '--target=x86_64-linux-gnu', f'-march={cpu}', '-E', '-dM', '-x', 'c', '/dev/null'],
                       capture_output=True, text=True)
    if r.returncode: continue
    have = set(re.findall(r'^#define (\w+)', r.stdout, re.M))
    rows.append((cpu, ','.join('+' + f for m, f in MACROS if m in have)))
print(''';;; Made by tools/cpus.py from LLVM's clang: the features of each x86-64 CPU that
;;; LLVM names, as `-march=` gives them. Only the features rules can ask about.
(module stogir-llvm.cpus)

;;; The features of the CPU `name`, as LLVM writes them; "" for a name LLVM doesn't
;;; know, which LLVM takes as the oldest x86-64 as well.
(defn features [(name String)] (-> String)
  (cond''')
for cpu, fs in rows: print(f'    (= name "{cpu}") "{fs}"')
print('''    :else ""))

;;; What a feature brings with it, as LLVM's X86.td has it, for the features above.
(defn implied [(name String)] (-> String)
  (cond (= name "sse2") "+sse" (= name "sse3") "+sse2" (= name "ssse3") "+sse3"
        (= name "sse4.1") "+ssse3" (= name "sse4.2") "+sse4.1" (= name "avx") "+sse4.2"
        (= name "avx2") "+avx" (= name "fma") "+avx" (= name "f16c") "+avx"
        (= name "avx512f") "+avx2,+fma,+f16c"
        (= name "avx512bw") "+avx512f" (= name "avx512dq") "+avx512f" (= name "avx512vl") "+avx512f"
        (= name "avx512cd") "+avx512f" (= name "avx512vbmi") "+avx512bw" (= name "avx512vbmi2") "+avx512bw"
        (= name "avx512vnni") "+avx512f" (= name "avx512bitalg") "+avx512bw" (= name "avx512vpopcntdq") "+avx512f"
        (= name "avx512ifma") "+avx512f" (= name "avx512bf16") "+avx512bw" (= name "avx512fp16") "+avx512bw,+avx512dq,+avx512vl"
        (= name "avxvnni") "+avx2" (= name "avxifma") "+avx2" (= name "avxvnniint8") "+avx2" (= name "avxvnniint16") "+avx2"
        (= name "avxneconvert") "+avx2" (= name "vaes") "+aes,+avx2" (= name "vpclmulqdq") "+avx,+pclmul"
        (= name "gfni") "+sse2" (= name "aes") "+sse2" (= name "pclmul") "+sse2" (= name "sha") "+sse2"
        (= name "sse4a") "+sse3" (= name "fma4") "+avx,+sse4a" (= name "xop") "+fma4"
        (= name "xsaveopt") "+xsave" (= name "xsavec") "+xsave" (= name "xsaves") "+xsave"
        :else ""))''')
print(f';;; {len(rows)} names.', file=sys.stderr)
