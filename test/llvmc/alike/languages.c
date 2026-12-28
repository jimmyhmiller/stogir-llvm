#include <llvm-c/Core.h>
#include <llvm-c/DebugInfo.h>
#include <stdio.h>
#include <stdint.h>
int main(){ LLVMContextRef c=LLVMContextCreate(); LLVMModuleRef m=LLVMModuleCreateWithNameInContext("m",c); LLVMDIBuilderRef d=LLVMCreateDIBuilder(m); LLVMMetadataRef f=LLVMDIBuilderCreateFile(d,"x",1,"x",1);
#define U(l) ((uint32_t*)LLVMDIBuilderCreateCompileUnit(d,l,f,"x",1,0,"",0,0,"",0,1,0,0,0,"",0,"",0))
 uint32_t *a=U(LLVMDWARFSourceLanguageC),*b=U(LLVMDWARFSourceLanguageMips_Assembler); int at=-1; for(int i=0;i<16;i++) if(!(a[i]&0x8001)&&(b[i]&0x8001)==0x8001){at=i;break;} printf("at %s\n",at<0?"none":"some");
 if (at>=0) for(int i=0;i<=LLVMDWARFSourceLanguageBORLAND_Delphi;i++) printf("%d:%x ",i,(U(i))[at]&0xffff); printf("\n"); }
