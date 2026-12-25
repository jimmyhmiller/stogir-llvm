// Lanes that are all ones or all zeros, kept as one bit of each and asked for again as a sign.
#include <stdio.h>
#include <string.h>
#define APART __attribute__((noinline))
#define KIND(T, N, TOP) \
  typedef T v##N __attribute__((vector_size(16))); \
  APART v##N whole##N(v##N a, v##N b) { return (v##N)((((a == b) & 1) << TOP) < 0); } \
  APART v##N both##N(v##N a, v##N b) { return (v##N)((((a > b) & (b != 3) & 1) << TOP) < 0) & a; } \
  APART v##N not_whole##N(v##N a, v##N b) { return (v##N)(((a & 1) << TOP) < 0) ^ b; } \
  APART v##N other_bit##N(v##N a, v##N b) { return (v##N)((((a == b) & 2) << TOP) < 0) | (v##N)((((a == b) & 5) << (TOP - 1)) < 0); } \
  APART v##N some##N(v##N a, v##N b) { v##N only = {1}; return (v##N)((((a == b) & only) << TOP) < 0); }
KIND(signed char, 8, 7) KIND(short, 16, 15) KIND(int, 32, 31) KIND(long long, 64, 63)
#define SAY(f, a, b) do { __typeof__(a) r_ = f(a, b); unsigned char c_[16]; memcpy(c_, &r_, 16); printf("%-12s", #f); for (int i_ = 0; i_ < 16; i_++) printf(" %02x", c_[i_]); puts(""); } while (0)
#define TRY(N) do { v##N a, b; memcpy(&a, x, 16); memcpy(&b, y, 16); SAY(whole##N, a, b); SAY(both##N, a, b); SAY(not_whole##N, a, b); SAY(other_bit##N, a, b); SAY(some##N, a, b); } while (0)
int main(void) {
  unsigned char x[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0x8a, 11, 12, 13, 0xee, 15, 0x7f}, y[16] = {1, 2, 3, 4, 3, 6, 9, 8, 9, 0x8a, 11, 0xc, 14, 14, 15, 3};
  for (int k = 0; k < 4; k++) { TRY(8); TRY(16); TRY(32); TRY(64); x[4 * k] ^= 0x81; y[15 - k] += 3; }
}
