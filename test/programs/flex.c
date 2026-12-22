#include <stdio.h>
#include <stdlib.h>
struct I{long p,q,r;}; struct L{int n,m;struct I a[1];};
__attribute__((noinline)) long f(struct L*l){return l->a[1].p;}
__attribute__((noinline)) long g(struct L*l,long i){return l->a[i].p;}
int main(void){struct L*l=malloc(sizeof(struct L)+3*sizeof(struct I));for(int i=0;i<4;i++){l->a[i].p=100+i;l->a[i].q=200+i;l->a[i].r=300+i;}
printf("%ld %ld\n",f(l),g(l,1));return 0;}
