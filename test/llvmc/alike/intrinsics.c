#include <llvm-c/Core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int n, char **v) { LLVMContextRef c = LLVMGetGlobalContext(); char line[512]; FILE *f = fopen(v[1], "r");
  LLVMTypeRef i8 = LLVMInt8TypeInContext(c), i16 = LLVMInt16TypeInContext(c), i32 = LLVMInt32TypeInContext(c), i64 = LLVMInt64TypeInContext(c), f32 = LLVMFloatTypeInContext(c), p = LLVMPointerTypeInContext(c, 0);
  while (fgets(line, 512, f)) { char name[200], a[4][20]; int k = sscanf(line, "%199s %19s %19s %19s %19s", name, a[0], a[1], a[2], a[3]) - 1; LLVMTypeRef t[4];
    for (int i = 0; i < k; i++) { char *s = a[i]; int count = 0; if (*s == 'v') count = strtol(s + 1, &s, 10);
      LLVMTypeRef e = !strcmp(s, "i8") ? i8 : !strcmp(s, "i16") ? i16 : !strcmp(s, "i32") ? i32 : !strcmp(s, "i64") ? i64 : !strcmp(s, "f32") ? f32 : p; t[i] = count ? LLVMVectorType(e, count) : e; }
    unsigned id = LLVMLookupIntrinsicID(name, strlen(name)); if (!id) { printf("%s: none\n", name); continue; }
    printf("%s %d: ", name, LLVMIntrinsicIsOverloaded(id)); fflush(stdout); char *s = LLVMPrintTypeToString(LLVMIntrinsicGetType(c, id, t, k)); printf("%s", s);
    LLVMModuleRef m = LLVMModuleCreateWithName("m"); size_t l; LLVMValueRef d = LLVMGetIntrinsicDeclaration(m, id, t, k); printf(" @%s\n", LLVMGetValueName2(d, &l)); } }
