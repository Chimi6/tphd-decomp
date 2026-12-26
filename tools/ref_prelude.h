// Forced in front of every reference source: what clang lacks to compile it. Changes nothing in the reference.
#pragma once
#ifdef __cplusplus
#define NULL 0  // as for the original compilers: the sources also use it as a number
extern "C" int isnan(double);
namespace std { using ::isnan; }
extern "C" inline __attribute__((always_inline)) int abs(int x) { return __builtin_abs(x); }
extern "C" inline __attribute__((always_inline)) double __fabs(double x) { return __builtin_fabs(x); }  // an instruction
// the original compiler works out the square of a constant itself
extern "C" double pow_call(double, double) __asm__("pow");
extern "C" inline __attribute__((always_inline)) double pow(double x, double y) {
    return __builtin_constant_p(x) && __builtin_constant_p(y) && y == 2.0 ? x * x : pow_call(x, y);
}
#endif
