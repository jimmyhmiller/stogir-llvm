#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
struct P{double x,y;int tag;}; struct S{char a;short b;long c;};
typedef int(*op)(int,int);
static int add(int a,int b){return a+b;} static int mul(int a,int b){return a*b;}
static op ops[]={add,mul};
static struct P mk(double x,double y,int t){struct P p={x,y,t};return p;}
static int sumv(int n,...){va_list l;va_start(l,n);int s=0;for(int i=0;i<n;i++)s+=va_arg(l,int);va_end(l);return s;}
static const char*name(int k){switch(k){case 0:return"zero";case 1:return"one";case 2:return"two";case 7:return"seven";default:return"many";}}
static int cmp(const void*a,const void*b){int x=*(int*)a,y=*(int*)b;return(x>y)-(x<y);}
int main(void){
 int v[50];unsigned s=12345;for(int i=0;i<50;i++){s=s*1103515245u+12345u;v[i]=(s>>16)%1000;}
 qsort(v,50,sizeof*v,cmp);for(int i=0;i<50;i+=7)printf("%d ",v[i]);puts("");
 struct P p=mk(1.5,2.5,3);printf("%.3f %d\n",hypot(p.x,p.y)+sqrt(p.x),p.tag);
 printf("%d %d %d\n",ops[0](3,4),ops[1](3,4),sumv(5,1,2,3,4,5));
 for(int i=0;i<9;i++)printf("%s ",name(i));puts("");
 struct S q;memset(&q,0,sizeof q);q.a=-3;q.b=-300;q.c=1L<<40;printf("%d %d %ld\n",q.a,q.b,q.c);
 __int128 w=(__int128)q.c*q.c;printf("%llx\n",(unsigned long long)(w>>70));
 printf("%d %d\n",__builtin_popcount(0xf0f0),__builtin_clz(1000));
 float f[16],t=0;for(int i=0;i<16;i++)f[i]=i*.5f;for(int i=0;i<16;i++)t+=f[i]*f[i];printf("%.2f\n",t);
 return 0;}
