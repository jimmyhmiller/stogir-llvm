/* LLVM IR to an object file, with Stogir as the optimizer and code generator. */
#ifndef STOGIR_LLVM_H
#define STOGIR_LLVM_H
#include <stddef.h>
#include <llvm-c/Types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char level;                  /* '0' '1' '2' '3' 's' 'z' */
    char ignore_stack_protector; /* compile functions that ask for one without it, not refuse them */
    char own_conventions;        /* every module with a call or a function by tailcc, preserve_nonecc or
                                    preserve_mostcc is compiled by Stogir: LLVM's code differs in these */
    int threads;
    const char *cpu;             /* as LLVM names it; NULL for the target's baseline */
    const char *features;        /* as LLVM writes them, "+lse,+crc"; NULL for the baseline */
} StogirOptions;

typedef struct {
    unsigned char *bytes;        /* the object file, NULL if there is none */
    size_t size;
    char *error;                 /* why there is none, NULL if there is one */
} StogirObject;

/* Both return 0 if there is an object. NULL options are level 2 and one thread.
 * Free what `out` has with stogir_llvm_object_free, either way. */

/* A module in memory. It is changed: only dispose of it afterwards. Its LLVM has
 * to be the libLLVM this library is linked with. */
int stogir_llvm_compile_module(LLVMModuleRef module, const StogirOptions *options, StogirObject *out);

/* Bitcode or textual IR. The caller needs no LLVM of its own for this. */
int stogir_llvm_compile_ir(const char *ir, size_t size, const StogirOptions *options, StogirObject *out);

void stogir_llvm_object_free(StogirObject *object);

#ifdef __cplusplus
}
#endif
#endif
