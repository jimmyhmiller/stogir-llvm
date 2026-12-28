#include <llvm-c/Core.h>
#include <llvm-c/IRReader.h>
#include <stdio.h>
int main(int n, char **v) { LLVMContextRef c = LLVMContextCreate(); LLVMMemoryBufferRef b; LLVMModuleRef m; char *e = 0;
  if (LLVMCreateMemoryBufferWithContentsOfFile(v[1], &b, &e) || LLVMParseIRInContext(c, b, &m, &e)) return puts(e), 1;
  for (LLVMValueRef g = LLVMGetFirstGlobal(m); g; g = LLVMGetNextGlobal(g)) puts(LLVMPrintValueToString(LLVMGetInitializer(g))); }
