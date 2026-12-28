#include <llvm-c/Core.h>
#include <stdio.h>
#include <math.h>
int main(void) { LLVMContextRef c = LLVMGetGlobalContext(); LLVMTypeRef t[] = {LLVMHalfTypeInContext(c), LLVMBFloatTypeInContext(c), LLVMFloatTypeInContext(c), LLVMFP128TypeInContext(c), LLVMX86FP80TypeInContext(c)}; int w[] = {16, 16, 32, 128, 80};
  double v[] = {0, -0.0, 1, -2.5, 0.1, 1e-300, 5e-324, 65504, 65519.999, 65520, 1e5, 6.1e-5, 6.097e-5, 5.96e-8, 2.98e-8, 2.99e-8, 1e-8, 1.00048828125, 1.00146484375, 3.4e38, 3.5e38, 1e-40, 1.0 / 3, INFINITY, -INFINITY, M_PI, 1e300};
  for (int i = 0; i < 5; i++) for (int k = 0; k < sizeof v / 8; k++) { LLVMTypeRef n = LLVMIntTypeInContext(c, w[i]); LLVMValueRef x = LLVMConstBitCast(LLVMConstReal(t[i], v[k]), n); char *s = LLVMPrintValueToString(x); printf("%d %g %s\n", i, v[k], s); }
  int bad = 0; unsigned long sum = 0;
  for (int i = 0; i < 2; i++) for (int b = 0; b < 65536; b++) { LLVMTypeRef n = LLVMInt16TypeInContext(c); LLVMValueRef f = LLVMConstBitCast(LLVMConstInt(n, b, 0), t[i]); LLVMBool l; double d = LLVMConstRealGetDouble(f, &l);
    if (d == d) { union { double d; unsigned long u; } q = {d}; sum = sum * 31 + q.u; } unsigned back = LLVMConstIntGetZExtValue(LLVMConstBitCast(f, n)); if (back != b) { if (bad++ < 3) printf("back %d %x %x\n", i, b, back); } }
  printf("bad %d sum %lx\n", bad, sum); }
