/* The nodes that LLVMDIBuilder makes, by what can be asked of them: LLVM's own library says the same. */
#include <llvm-c/Core.h>
#include <llvm-c/DebugInfo.h>
#include <stdio.h>
#include <string.h>
static LLVMContextRef c;
#define S(x) x, strlen(x)
static void part(LLVMValueRef v) { unsigned n; const char *s;
  if (!v) { printf(" -"); return; }
  if (LLVMIsAMDString(v)) { s = LLVMGetMDString(v, &n); printf(" \"%.*s\"", n, s); return; }
  if (LLVMGetTypeKind(LLVMTypeOf(v)) != LLVMMetadataTypeKind) { printf(" %lld", LLVMConstIntGetSExtValue(v)); return; }
  printf(" #%d", LLVMGetMetadataKind(LLVMValueAsMetadata(v))); if (LLVMGetMetadataKind(LLVMValueAsMetadata(v)) == 4) printf("{%d}", LLVMGetNumOperands(v)); }
static LLVMMetadataRef say(const char *what, LLVMMetadataRef m) { LLVMValueRef v = LLVMMetadataAsValue(c, m); unsigned k = LLVMGetMetadataKind(m); int n = LLVMGetNumOperands(v);
  printf("%s: kind %d tag %d, %d:", what, k, k == 5 || k == 6 || k == 7 || k == 4 ? 0 : LLVMGetDINodeTag(m), k == 6 ? 0 : n);
  for (int i = 0; i < n; i++) if (!(k >= 11 && k <= 14 && (i == 3 || i == 4))) part(LLVMGetOperand(v, i));
  if (k >= 11 && k <= 14) { size_t l; const char *s = LLVMDITypeGetName(m, &l); printf(" | %.*s size %llu align %u offset %llu line %u flags %u", (int)l, s, LLVMDITypeGetSizeInBits(m), LLVMDITypeGetAlignInBits(m), LLVMDITypeGetOffsetInBits(m), LLVMDITypeGetLine(m), LLVMDITypeGetFlags(m)); }
  if (k == 24 || k == 25) printf(" | line %u file %d scope %d", LLVMDIVariableGetLine(m), LLVMDIVariableGetFile(m) != 0, LLVMDIVariableGetScope(m) != 0);
  if (k == 17) printf(" | line %u", LLVMDISubprogramGetLine(m));
  if (k == 5) printf(" | %u:%u scope %d in %d", LLVMDILocationGetLine(m), LLVMDILocationGetColumn(m), LLVMGetMetadataKind(LLVMDILocationGetScope(m)), LLVMDILocationGetInlinedAt(m) != 0);
  if (k == 6) { char *t = LLVMPrintValueToString(v); printf(" %s", t); LLVMDisposeMessage(t); }
  printf("\n"); return m; }
int main(void) {
  c = LLVMContextCreate(); LLVMModuleRef m = LLVMModuleCreateWithNameInContext("m", c); LLVMDIBuilderRef d = LLVMCreateDIBuilder(m);
  LLVMMetadataRef file = say("file", LLVMDIBuilderCreateFile(d, S("a.odin"), S("/src")));
  LLVMMetadataRef cu = LLVMDIBuilderCreateCompileUnit(d, LLVMDWARFSourceLanguageC99, file, S("me"), 1, "", 0, 0, "", 0, LLVMDWARFEmissionFull, 0, 0, 0, "", 0, "", 0);
  say("checksum", LLVMDIBuilderCreateFileWithChecksum(d, S("b"), S("/s"), 0, S("0123456789abcdef0123456789abcdef"), S("text")));
  LLVMMetadataRef i = say("int", LLVMDIBuilderCreateBasicType(d, S("int"), 32, 5, 0));
  LLVMMetadataRef space = say("namespace", LLVMDIBuilderCreateNameSpace(d, cu, S("n"), 0));
  say("module", LLVMDIBuilderCreateModule(d, cu, S("mod"), S("X"), S("inc"), S("")));
  LLVMMetadataRef pt = say("pointer", LLVMDIBuilderCreatePointerType(d, i, 64, 0, 0, "", 0));
  say("reference", LLVMDIBuilderCreateReferenceType(d, 0x10, i)); say("const", LLVMDIBuilderCreateQualifiedType(d, 0x26, i));
  say("null", LLVMDIBuilderCreateNullPtrType(d)); say("unspecified", LLVMDIBuilderCreateUnspecifiedType(d, S("never")));
  say("typedef", LLVMDIBuilderCreateTypedef(d, i, S("T"), file, 3, cu, 16)); say("typedef in", LLVMDIBuilderCreateTypedef(d, i, S("T"), file, 3, space, 0));
  LLVMMetadataRef mem = say("member", LLVMDIBuilderCreateMemberType(d, file, S("x"), file, 4, 32, 32, 64, 0, i));
  say("bits", LLVMDIBuilderCreateBitFieldMemberType(d, file, S("b"), file, 4, 3, 67, 64, 0, i));
  say("static", LLVMDIBuilderCreateStaticMemberType(d, file, S("s"), file, 9, i, 0, LLVMConstInt(LLVMInt32TypeInContext(c), 7, 0), 0));
  LLVMMetadataRef st = say("struct", LLVMDIBuilderCreateStructType(d, cu, S("R"), file, 5, 96, 32, 0, 0, &mem, 1, 0, 0, S("id")));
  say("empty struct", LLVMDIBuilderCreateStructType(d, cu, S("E"), file, 5, 0, 8, 0, 0, 0, 0, 0, 0, "", 0));
  say("inherits", LLVMDIBuilderCreateInheritance(d, st, st, 8, 0, 0));
  say("member pointer", LLVMDIBuilderCreateMemberPointerType(d, i, st, 64, 0, 0));
  say("union", LLVMDIBuilderCreateUnionType(d, space, S("U"), file, 6, 32, 32, 0, &mem, 1, 0, "", 0));
  say("class", LLVMDIBuilderCreateClassType(d, space, S("C"), file, 6, 32, 32, 0, 0, 0, &mem, 1, 0, 0, "", 0));
  say("object", LLVMDIBuilderCreateObjectPointerType(d, pt, 1)); say("artificial", LLVMDIBuilderCreateArtificialType(d, pt));
  LLVMMetadataRef en = say("enumerator", LLVMDIBuilderCreateEnumerator(d, S("A"), -5, 0)); uint64_t words[2] = {1, 2};
  say("large enumerator", LLVMDIBuilderCreateEnumeratorOfArbitraryPrecision(d, S("B"), 128, words, 1));
  say("enumeration", LLVMDIBuilderCreateEnumerationType(d, cu, S("K"), file, 7, 32, 32, &en, 1, i));
  LLVMMetadataRef sub = say("subrange", LLVMDIBuilderGetOrCreateSubrange(d, 0, 10));
  say("array", LLVMDIBuilderCreateArrayType(d, 320, 32, i, &sub, 1)); say("vector", LLVMDIBuilderCreateVectorType(d, 128, 128, i, &sub, 1));
  LLVMMetadataRef temp = LLVMDIBuilderCreateReplaceableCompositeType(d, 0x13, S("L"), cu, file, 8, 0, 0, 0, 0, "", 0);
  say("forward", LLVMDIBuilderCreateForwardDecl(d, 0x13, S("F"), cu, file, 8, 0, 0, 0, "", 0));
  LLVMMetadataRef tp = LLVMDIBuilderCreatePointerType(d, temp, 64, 0, 0, "", 0); LLVMMetadataReplaceAllUsesWith(temp, st); say("pointer to what came later", tp);
  LLVMMetadataRef all[] = {i, tp}; LLVMMetadataRef ft = say("function type", LLVMDIBuilderCreateSubroutineType(d, file, all, 2, 0));
  LLVMMetadataRef sp = say("function", LLVMDIBuilderCreateFunction(d, space, S("f"), S("_f"), file, 11, ft, 1, 1, 12, 0, 1));
  say("declared", LLVMDIBuilderCreateFunction(d, cu, S("g"), "", 0, file, 11, ft, 0, 0, 12, 0, 0));
  LLVMMetadataRef block = say("block", LLVMDIBuilderCreateLexicalBlock(d, sp, file, 13, 4)); say("block file", LLVMDIBuilderCreateLexicalBlockFile(d, block, file, 2));
  LLVMMetadataRef v = say("variable", LLVMDIBuilderCreateAutoVariable(d, block, S("v"), file, 14, i, 1, 0, 64)); LLVMMetadataRef a = say("argument", LLVMDIBuilderCreateParameterVariable(d, sp, S("a"), 1, file, 11, i, 0, 0));
  say("label", LLVMDIBuilderCreateLabel(d, sp, S("again"), file, 15, 0));
  uint64_t e1[] = {0x23, 8, 0x06}, e2[] = {0x1000, 0, 32}, e3[] = {0x10, 6, 0x9f};
  LLVMMetadataRef none = say("no expression", LLVMDIBuilderCreateExpression(d, 0, 0)); say("expression", LLVMDIBuilderCreateExpression(d, e1, 3)); say("fragment", LLVMDIBuilderCreateExpression(d, e2, 3)); say("value", LLVMDIBuilderCreateExpression(d, e3, 3)); say("constant", LLVMDIBuilderCreateConstantValueExpression(d, 77));
  LLVMMetadataRef gv = say("global", LLVMDIBuilderCreateGlobalVariableExpression(d, cu, S("g"), S("_g"), file, 20, i, 1, none, 0, 32)); say("its variable", LLVMDIGlobalVariableExpressionGetVariable(gv));
  say("imported", LLVMDIBuilderCreateImportedModuleFromNamespace(d, cu, space, file, 2)); say("imported as", LLVMDIBuilderCreateImportedDeclaration(d, cu, st, file, 2, S("Q"), 0, 0));
  LLVMMetadataRef out = LLVMDIBuilderCreateDebugLocation(c, 30, 1, sp, 0); say("place", out); say("place within", LLVMDIBuilderCreateDebugLocation(c, 14, 9, block, out));
  LLVMTypeRef vt = LLVMVoidTypeInContext(c); LLVMValueRef f = LLVMAddFunction(m, "f", LLVMFunctionType(vt, 0, 0, 0)); LLVMSetSubprogram(f, sp); LLVMBasicBlockRef b = LLVMAppendBasicBlockInContext(c, f, "e");
  LLVMValueRef g = LLVMAddGlobal(m, LLVMInt32TypeInContext(c), "g"); LLVMGlobalSetMetadata(g, 0, gv); size_t count; LLVMValueMetadataEntry *es = LLVMGlobalCopyAllMetadata(g, &count); printf("%zu: %u %d\n", count, LLVMValueMetadataEntriesGetKind(es, 0), LLVMValueMetadataEntriesGetMetadata(es, 0) == gv); LLVMDisposeValueMetadataEntries(es);
  LLVMBuilderRef bl = LLVMCreateBuilderInContext(c); LLVMPositionBuilderAtEnd(bl, b); LLVMSetCurrentDebugLocation2(bl, out); LLVMValueRef slot = LLVMBuildAlloca(bl, LLVMInt32TypeInContext(c), "s");
  LLVMDIBuilderInsertDeclareRecordAtEnd(d, slot, v, none, out, b); LLVMDIBuilderInsertDbgValueRecordAtEnd(d, LLVMConstInt(LLVMInt32TypeInContext(c), 3, 0), a, none, out, b);
  LLVMValueRef ret = LLVMBuildRetVoid(bl); LLVMDIBuilderInsertDeclareRecordAtEnd(d, slot, a, none, out, b); LLVMDIBuilderInsertDbgValueRecordBefore(d, slot, v, none, out, slot);
  for (LLVMValueRef x = LLVMGetFirstInstruction(b); x; x = LLVMGetNextInstruction(x)) { printf("instruction at %u:", LLVMDILocationGetLine(LLVMInstructionGetDebugLoc(x)));
    for (LLVMDbgRecordRef r = LLVMGetFirstDbgRecord(x); r; r = LLVMGetNextDbgRecord(r)) printf(" [%d %d %d %d]", LLVMDbgRecordGetKind(r), LLVMDbgVariableRecordGetVariable(r) == v, LLVMDbgVariableRecordGetValue(r, 0) == slot, LLVMDbgVariableRecordGetExpression(r) == none); printf("\n"); }
  LLVMDIBuilderFinalize(d); say("function", sp); LLVMValueRef u; LLVMGetNamedMetadataOperands(m, "llvm.dbg.cu", &u); say("unit", LLVMValueAsMetadata(u)); LLVMDisposeDIBuilder(d); }
