// Four running sums kept in an array that is cleared at once, and a sum of products that
// may be fused or not (the sum waits for the one before).
#include <stdio.h>
static inline void kernel(const float *x, const float *y, float sum[4], int len) {
  for (int j = 0; j < len; j++) {
    float t = x[j];
    sum[0] = sum[0] + t * y[j]; sum[1] = sum[1] + t * y[j + 1];
    sum[2] = sum[2] + t * y[j + 2]; sum[3] = sum[3] + t * y[j + 3];
  }
}
void corr(const float *x, const float *y, float *out, int len, int most) {
  for (int i = 0; i < most - 3; i += 4) {
    float sum[4] = {0, 0, 0, 0};
    kernel(x, y + i, sum, len);
    out[i] = sum[0]; out[i + 1] = sum[1]; out[i + 2] = sum[2]; out[i + 3] = sum[3];
  }
}

__attribute__((noinline)) static double dot(const double *x, const double *y, int n) {
  double r = 0;
  for (int i = 0; i < n; i++) r += x[i] * y[i];
  return r;
}

__attribute__((noinline)) static double less(const double *x, const double *y, int n) {
  double r = 1, s = 2;
  for (int i = 0; i < n; i++) { r -= x[i] * y[i]; s = x[i] * s + y[i]; }
  return r + s;
}

int main(void) {
  float x[64], y[96], out[32];
  double a[64], b[64];
  for (int i = 0; i < 96; i++) y[i] = (i * 37 % 19) - 9;
  for (int i = 0; i < 64; i++) { x[i] = (i * 23 % 17) - 8; a[i] = (i * 7 % 5) - 2; b[i] = i % 3; }
  for (int n = 0; n < 40; n += 3) {
    for (int i = 0; i < 32; i++) out[i] = -1;
    corr(x, y, out, n, 30);
    float h = 0;
    for (int i = 0; i < 32; i++) h = h / 2 + out[i];
    printf("%d %g %g %g %g %g\n", n, out[0], out[5], h, dot(a, b, n), less(a, b, n % 12));
  }
}
