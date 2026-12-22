/* The library both ways: a module built with LLVM's C API, and IR as bytes. */
#include "../include/stogir_llvm.h"
#include <llvm-c/Core.h>
#include <stdio.h>
#include <string.h>
static int save(const char *path, StogirObject *o) {
    if (o->error) { fprintf(stderr, "%s\n", o->error); return 1; }
    FILE *f = fopen(path, "wb");
    size_t n = fwrite(o->bytes, 1, o->size, f);
    int bad = fclose(f) || n != o->size;
    stogir_llvm_object_free(o);
    return bad;
}
int main(int argc, char **argv) {
    LLVMContextRef c = LLVMContextCreate();
    LLVMModuleRef m = LLVMModuleCreateWithNameInContext("sum", c);
    LLVMTypeRef i = LLVMInt32TypeInContext(c), args[] = {i, i};
    LLVMValueRef f = LLVMAddFunction(m, "add", LLVMFunctionType(i, args, 2, 0));
    LLVMBuilderRef b = LLVMCreateBuilderInContext(c);
    LLVMPositionBuilderAtEnd(b, LLVMAppendBasicBlockInContext(c, f, "entry"));
    LLVMBuildRet(b, LLVMBuildAdd(b, LLVMGetParam(f, 0), LLVMGetParam(f, 1), "sum"));
    StogirOptions options = {.level = '2', .threads = 1};
    StogirObject o;
    if (stogir_llvm_compile_module(m, &options, &o) || save(argv[1], &o)) return 1;
    LLVMDisposeBuilder(b); LLVMDisposeModule(m); LLVMContextDispose(c);
    const char *ir = "define i32 @twice(i32 %x) {\n  %y = shl i32 %x, 1\n  ret i32 %y\n}\n";
    if (stogir_llvm_compile_ir(ir, strlen(ir), NULL, &o) || save(argv[2], &o)) return 1;
    if (!stogir_llvm_compile_ir("nonsense", 8, NULL, &o) || !o.error || o.bytes) return 1;
    stogir_llvm_object_free(&o);
    return 0;
}
