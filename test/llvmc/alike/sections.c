/* Sections from a module's own assembly; two compiles of one module; what is called before the program. */
#include <llvm-c/Core.h>
#include <llvm-c/ExecutionEngine.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <stdio.h>
#include <string.h>
int seen; void note(int n) { seen = seen * 10 + n; }
int main(int argc, char **argv) {
  LLVMLinkInMCJIT(); LLVMInitializeNativeTarget(); LLVMInitializeNativeAsmPrinter(); LLVMInitializeNativeAsmParser(); char *e = 0; LLVMTargetRef t; char *tr = LLVMGetDefaultTargetTriple(); LLVMGetTargetFromTriple(tr, &t, &e);
  LLVMContextRef c = LLVMGetGlobalContext(); LLVMModuleRef m = LLVMModuleCreateWithName("m"); LLVMSetTarget(m, tr);
#ifdef __APPLE__
  const char *a = ".section __DATA,__said\n.byte 4, 0x10\n.ascii \"a;b#c\\n\\101\\\"\"\n.long -2\n.asciz \"end\"\n";
#else
  const char *a = ".pushsection \".debug_gdb_scripts\", \"MS\", %progbits, 1\n.byte 4\n.ascii \"a;b#c\\n\\101\\\"\"\n.byte 0\n.popsection\n";
#endif
  LLVMAppendModuleInlineAsm(m, a, strlen(a)); LLVMTypeRef v = LLVMVoidType(), i = LLVMInt32Type(), ft = LLVMFunctionType(v, 0, 0, 0), nt = LLVMFunctionType(v, &i, 1, 0), p = LLVMPointerType(i, 0);
  LLVMValueRef n = LLVMAddFunction(m, "note", nt), f[2]; LLVMBuilderRef b = LLVMCreateBuilder();
  for (int k = 0; k < 2; k++) { f[k] = LLVMAddFunction(m, k ? "second" : "first", ft); LLVMPositionBuilderAtEnd(b, LLVMAppendBasicBlock(f[k], "e")); LLVMValueRef x = LLVMConstInt(i, k + 1, 0); LLVMBuildCall2(b, nt, n, &x, 1, ""); LLVMBuildRetVoid(b); }
  LLVMTypeRef fs[3] = {i, p, p}, st = LLVMStructType(fs, 3, 0);
  for (int k = 0; k < 2; k++) { LLVMValueRef q[3] = {LLVMConstInt(i, 65535, 0), f[k], LLVMConstNull(p)}; LLVMValueRef r = LLVMConstStruct(q, 3, 0), g = LLVMAddGlobal(m, LLVMArrayType2(st, 1), k ? "llvm.global_dtors" : "llvm.global_ctors"); LLVMSetInitializer(g, LLVMConstArray2(st, &r, 1)); LLVMSetLinkage(g, LLVMAppendingLinkage); }
  LLVMTargetMachineRef tm = LLVMCreateTargetMachine(t, tr, "", "", LLVMCodeGenLevelDefault, LLVMRelocPIC, LLVMCodeModelDefault); LLVMMemoryBufferRef o[2];
  if (argc > 1) { for (int k = 0; k < 2; k++) if (LLVMTargetMachineEmitToMemoryBuffer(tm, m, LLVMObjectFile, &e, &o[k])) { printf("wrong: %s\n", e); return 1; }
    printf("twice alike: %d\n", LLVMGetBufferSize(o[0]) == LLVMGetBufferSize(o[1]) && !memcmp(LLVMGetBufferStart(o[0]), LLVMGetBufferStart(o[1]), LLVMGetBufferSize(o[0])));
    FILE *x = fopen(argv[1], "wb"); fwrite(LLVMGetBufferStart(o[0]), 1, LLVMGetBufferSize(o[0]), x); fclose(x); return 0; }
  LLVMExecutionEngineRef ee; if (LLVMCreateExecutionEngineForModule(&ee, m, &e)) { printf("%s\n", e); return 1; }
  LLVMAddGlobalMapping(ee, n, (void *)note); LLVMRunStaticConstructors(ee); printf("after first: %d\n", seen); LLVMRunStaticDestructors(ee); printf("after last: %d\n", seen);
}
