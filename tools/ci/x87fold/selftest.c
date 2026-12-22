/* selftest.c — folds x87_fold_check.py must find (bad_*) and code it must not flag (ok_*). */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define DEG 0x1.1df46ap-6     /* (double)(float)(pi / 180) */
#define TWOPI 0x1.921fb6p+2

float bad_div(void) { return xf32(TWOPI / (long double)9); }                       /* inexact in 64 bits: -frounding-math finds it */
float bad_mul(void) { return xf32((long double)181u * 0.017453292519943295); }     /* exact in 64 bits: only the preload does */
int bad_cmp(void) { float a = 0.1f; return (long double)a * 3 > 0.3; }              /* the fold leaves no constant behind */
double bad_branch(int n) { return n == 9 ? TWOPI / (long double)n : 0; }           /* a count known after a branch (Ernst's ring) */
void bad_unroll(double *o) { for (int i = 0; i < 4; i++) o[i] = i * 0x1.921fb54442d18p+1; }   /* a peeled loop */
float ok_exact(void) { return xf32((long double)3 * 0.25f); }
float ok_run(float x) { return xf32((long double)x * DEG); }
float ok_kept(void) { long double n = 9; __asm__("" : "+t"(n)); return xf32(TWOPI / n); }
static const float k_tab[2] = { 3.14159f / 180.0f, 1.0f };                          /* a static initializer: a literal, not code */
float ok_table(int i) { return k_tab[i]; }
