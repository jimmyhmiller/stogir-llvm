/* Jumps through tables of labels, as interpreters are written. */
#include <stdio.h>
static int run(const unsigned char *code) {
    static void *const table[] = {&&push, &&add, &&mul, &&dup, &&loop, &&halt, &&add};
    int stack[16], top = 0, rounds = 0;
    const unsigned char *at = code;
#define NEXT goto *table[*at++]
    NEXT;
push: stack[top++] = *at++; NEXT;
add:  top--; stack[top - 1] += stack[top]; NEXT;
mul:  top--; stack[top - 1] *= stack[top]; NEXT;
dup:  stack[top] = stack[top - 1]; top++; NEXT;
loop: if (++rounds < 4) at = code + 2; NEXT;
halt: return stack[top - 1];
}
static int pick(int k) {
    void *to = k > 2 ? &&big : k ? &&small : &&none;
    goto *to;
big:   return 300 + k;
small: return 20 + k;
none:  return 1;
}
int main(void) {
    const unsigned char a[] = {0, 3, 3, 1, 0, 1, 6, 4, 5}, b[] = {0, 7, 0, 6, 2, 5};
    printf("%d %d\n", run(a), run(b));
    for (int k = 0; k < 5; k++) printf("%d ", pick(k));
    puts("");
    return 0;
}
