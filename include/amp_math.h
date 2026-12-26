#ifndef _NANOHA_AMP_MATH_H
#define _NANOHA_AMP_MATH_H

#include <amp.h>
// <math.h> as well as <cmath>: UCRT's math.h checks _USE_MATH_DEFINES on every inclusion, so
// code that defines it before including this header gets the M_* constants even though <amp.h>
// has already pulled in <cmath> through <future>.
#include <math.h>
#include <cmath>
#include <numbers>

// precise_math is evaluated as written: the device pass lets the driver fuse and reorder
// other floating-point arithmetic (contract), but the ported libm relies on exact rounding
// (error-free transformations, the order of scaling).
#pragma float_control(push)
#pragma clang fp contract(off)
// Under /fp:fast too: the device pass compiles them with NaNs and infinities
// (nanoha's clang/lib/CodeGen/CGAMP.cpp).
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wnan-infinity-disabled"
#include <nanoha_libm_extra.h>
#include <nanoha_libm_fast.h>
#pragma clang diagnostic pop
#pragma float_control(pop)

extern "C" {
// NOLINTNEXTLINE(readability-redundant-declaration)
__attribute__((const)) float __cdecl __nanoha_dxbc_rsq(float x) restrict(amp);
}

namespace Concurrency {

namespace details {
inline unsigned int __bits(float x) restrict(amp) {
  return __builtin_bit_cast(unsigned int, x);
}
inline float __float(unsigned int u) restrict(amp) {
  return __builtin_bit_cast(float, u);
}
inline int __is_nan(float x) restrict(amp) {
  return static_cast<int>((__bits(x) & 0x7fffffffu) > 0x7f800000u);
}
inline int __is_inf(float x) restrict(amp) {
  return static_cast<int>((__bits(x) & 0x7fffffffu) == 0x7f800000u);
}
inline int __is_finite(float x) restrict(amp) {
  return static_cast<int>((__bits(x) & 0x7f800000u) != 0x7f800000u);
}
inline int __sign_bit(float x) restrict(amp) {
  return static_cast<int>(__bits(x) >> 31u);
}
inline float __copysign(float x, float y) restrict(amp) {
  return __float((__bits(x) & 0x7fffffffu) | (__bits(y) & 0x80000000u));
}
// The polynomials of MSVC's fast_math (fxc's expansions of the HLSL intrinsics), evaluated as there:
// each product and each sum rounded by itself, a selected term added where a branch would be. Marked
// for the device pass as fast_math's expansions below.
#pragma float_control(push)
#pragma clang fp contract(off)
#pragma clang attribute push(__attribute__((annotate("nanoha.refactorable"))), apply_to = function)
inline float __atan01(float t) restrict(amp) {
  const float s = t * t;
  float p = s * 0x1.555cbep-6f;
  p = p + -0x1.5cb46cp-4f;
  p = s * p;
  p = p + 0x1.70edc4p-3f;
  p = s * p;
  p = p + -0x1.523a08p-2f;
  p = s * p;
  p = p + 0x1.ffee7p-1f;
  return p * t;
}
inline float __atan_ratio(float lo, float hi, bool turned) restrict(amp) {
  const float r = __atan01((1.0f / hi) * lo);
  return r + (turned ? (r * -2.0f) + 0x1.921fb6p+0f : 0.0f);
}
inline float __acos(float x) restrict(amp) {
  const float a = __builtin_fabsf(x);
  float p = a * -0x1.32dc6p-6f;
  p = p + 0x1.302c4ep-4f;
  p = a * p;
  p = p + -0x1.b26908p-3f;
  p = a * p;
  p = p + 0x1.921b48p+0f;
  const float r = __builtin_elementwise_sqrt(1.0f - a) * p;
  return r + (x < -x ? (r * -2.0f) + std::numbers::pi_v<float> : 0.0f);
}
#pragma clang attribute pop
#pragma float_control(pop)
}  // namespace details

namespace fast_math {

inline float fabsf(float x) restrict(amp) {
  return __builtin_fabsf(x);
}
inline float fabs(float x) restrict(amp) {
  return fabsf(x);
}
inline float floorf(float x) restrict(amp) {
  return __builtin_elementwise_floor(x);
}
inline float floor(float x) restrict(amp) {
  return floorf(x);
}
inline float ceilf(float x) restrict(amp) {
  return __builtin_elementwise_ceil(x);
}
inline float ceil(float x) restrict(amp) {
  return ceilf(x);
}
inline float truncf(float x) restrict(amp) {
  return __builtin_elementwise_trunc(x);
}
inline float trunc(float x) restrict(amp) {
  return truncf(x);
}
// Halfway cases round to even, as MSVC's (HLSL round).
inline float roundf(float x) restrict(amp) {
  return __builtin_elementwise_roundeven(x);
}
inline float round(float x) restrict(amp) {
  return roundf(x);
}
// The operands in the order of MSVC's (max y, x): which one a driver returns for a NaN and a subnormal
// or for two zeros can depend on it.
inline float fmaxf(float x, float y) restrict(amp) {
  return __builtin_fmaxf(y, x);
}
inline float fmax(float x, float y) restrict(amp) {
  return fmaxf(x, y);
}
inline float fminf(float x, float y) restrict(amp) {
  return __builtin_fminf(y, x);
}
inline float fmin(float x, float y) restrict(amp) {
  return fminf(x, y);
}

inline float sqrtf(float x) restrict(amp) {
  return __builtin_elementwise_sqrt(x);
}
inline float sqrt(float x) restrict(amp) {
  return sqrtf(x);
}
inline float rsqrtf(float x) restrict(amp) {
  return __nanoha_dxbc_rsq(x);
}
inline float rsqrt(float x) restrict(amp) {
  return rsqrtf(x);
}

inline float exp2f(float x) restrict(amp) {
  return __builtin_elementwise_exp2(x);
}
inline float exp2(float x) restrict(amp) {
  return exp2f(x);
}
inline float log2f(float x) restrict(amp) {
  return __builtin_elementwise_log2(x);
}
inline float log2(float x) restrict(amp) {
  return log2f(x);
}

inline float sinf(float x) restrict(amp) {
  return __builtin_elementwise_sin(x);
}
inline float sin(float x) restrict(amp) {
  return sinf(x);
}
inline float cosf(float x) restrict(amp) {
  return __builtin_elementwise_cos(x);
}
inline float cos(float x) restrict(amp) {
  return cosf(x);
}
inline void sincosf(float x, float* s, float* c) restrict(amp) {
  *s = sinf(x);
  *c = cosf(x);
}
inline void sincos(float x, float* s, float* c) restrict(amp) {
  sincosf(x, s, c);
}

// MSVC's expansions of more than one operation: every operation rounded by itself, as there
// (precise), so that the driver fuses none of them with another or with the caller's arithmetic.
// The mark lets the driver refactor the rest of the kernel (refactoringAllowed), as MSVC's DXBC
// does; precise_math's operations, unmarked, keep it from that.
#pragma float_control(push)
#pragma clang fp contract(off)
#pragma clang attribute push(__attribute__((annotate("nanoha.refactorable"))), apply_to = function)
inline float expf(float x) restrict(amp) {
  return exp2f(x * std::numbers::log2e_v<float>);
}
inline float exp(float x) restrict(amp) {
  return expf(x);
}
// NaN for negative x, as HLSL pow.
inline float powf(float x, float y) restrict(amp) {
  return exp2f(y * log2f(x));
}
inline float pow(float x, float y) restrict(amp) {
  return powf(x, y);
}
// The quotient's bits or the bit of 2 in cos x's, which is clear for finite x (sincos gives [-1, 1])
// and set only where the quotient is NaN: a driver may compute a division together
// with an imprecise addition that reads it, and the caller's sum then differs from MSVC's.
inline float tanf(float x) restrict(amp) {
  const float c = cosf(x);
  const float q = sinf(x) / c;
  return __builtin_bit_cast(float, __builtin_bit_cast(unsigned, q) | (__builtin_bit_cast(unsigned, c) & 0x40000000u));
}
inline float tan(float x) restrict(amp) {
  return tanf(x);
}

// As MSVC's: not exact for small integers (fmod(7, 3) = 1.00000048). x - y trunc(x / y), kept in
// the range, is exact there but slower.
inline float fmodf(float x, float y) restrict(amp) {
  const float q = x / y;
  const float a = fabsf(q);
  const float f = a - floorf(a);
  return (q >= -q ? f : -f) * y;
}
inline float fmod(float x, float y) restrict(amp) {
  return fmodf(x, y);
}

inline float logf(float x) restrict(amp) {
  return log2f(x) * std::numbers::ln2_v<float>;
}
inline float log(float x) restrict(amp) {
  return logf(x);
}
inline float log10f(float x) restrict(amp) {
  return log2f(x) * 0.301029996f;
}
inline float log10(float x) restrict(amp) {
  return log10f(x);
}

inline float ldexpf(float x, int e) restrict(amp) {
  return x * exp2f(static_cast<float>(e));
}
inline float ldexp(float x, int e) restrict(amp) {
  return ldexpf(x, e);
}

// As MSVC's (details::__atan01). Where its atan2 has no value in [-pi, pi], both arguments zero or
// both infinite, the quadrant follows their signs as in C.
inline float asinf(float x) restrict(amp) {
  return 0x1.921fb6p+0f - details::__acos(x);
}
inline float asin(float x) restrict(amp) {
  return asinf(x);
}
inline float acosf(float x) restrict(amp) {
  return details::__acos(x);
}
inline float acos(float x) restrict(amp) {
  return acosf(x);
}
inline float atanf(float x) restrict(amp) {
  const float a = fabsf(x);
  const float r = details::__atan_ratio(__builtin_fminf(a, 1.0f), __builtin_fmaxf(a, 1.0f), 1.0f < a);
  const float m = __builtin_fminf(x, 1.0f);
  return m < -m ? -r : r;
}
inline float atan(float x) restrict(amp) {
  return atanf(x);
}
inline float atan2f(float y, float x) restrict(amp) {
  const float ax = fabsf(x);
  const float ay = fabsf(y);
  const float hi = __builtin_fmaxf(ax, ay);
  float r = details::__atan_ratio(__builtin_fminf(ax, ay), hi, ax < ay);
  r = r + (x < -x ? -std::numbers::pi_v<float> : 0.0f);
  const float lo_xy = __builtin_fminf(x, y);
  const float hi_xy = __builtin_fmaxf(x, y);
  r = lo_xy < -lo_xy && hi_xy >= -hi_xy ? -r : r;
  if(r != r && x == x && y == y)
    // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
    r = details::__copysign((details::__sign_bit(x) != 0) ? (hi == 0.0f ? std::numbers::pi_v<float> : 0x1.2d97c8p+1f) : (hi == 0.0f ? 0.0f : 0x1.921fb6p-1f), y);
  return r;
}
inline float atan2(float y, float x) restrict(amp) {
  return atan2f(y, x);
}

// As MSVC's: tanh is infinite over infinite (NaN) above about |x| = 89.
inline float sinhf(float x) restrict(amp) {
  const float t = x * std::numbers::log2e_v<float>;
  const float a = exp2f(t);
  const float b = exp2f(-t);
  return (a - b) * 0.5f;
}
inline float sinh(float x) restrict(amp) {
  return sinhf(x);
}
inline float coshf(float x) restrict(amp) {
  const float t = x * std::numbers::log2e_v<float>;
  const float a = exp2f(t);
  const float b = exp2f(-t);
  return (b + a) * 0.5f;
}
inline float cosh(float x) restrict(amp) {
  return coshf(x);
}
inline float tanhf(float x) restrict(amp) {
  const float t = x * std::numbers::log2e_v<float>;
  const float a = exp2f(t);
  const float b = exp2f(-t);
  return (1.0f / (b + a)) * (a - b);
}
inline float tanh(float x) restrict(amp) {
  return tanhf(x);
}

// The fraction has the sign of x (x - trunc(x) is +0 for a negative integer).
inline float modff(float x, float* ip) restrict(amp) {
  *ip = truncf(x);
  return details::__copysign((details::__is_inf(x) != 0) ? 0.0f : x - *ip, x);
}
inline float modf(float x, float* ip) restrict(amp) {
  return modff(x, ip);
}
#pragma clang attribute pop
#pragma float_control(pop)

inline int isfinite(float x) restrict(amp) {
  return details::__is_finite(x);
}
inline int isinf(float x) restrict(amp) {
  return details::__is_inf(x);
}
inline int isnan(float x) restrict(amp) {
  return details::__is_nan(x);
}
inline int signbitf(float x) restrict(amp) {
  return details::__sign_bit(x);
}
inline int signbit(float x) restrict(amp) {
  return signbitf(x);
}

// As MSVC's, from the fields of x: the exponent field less 126 and the fraction field in [0.5, 1)
// (for a subnormal x, 2^-127 times 1.fraction), 0 and x for zero.
inline float frexpf(float x, int* e) restrict(amp) {
  const unsigned int b = details::__bits(x);
  const bool nonzero = x != 0.0f;
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  *e = nonzero ? static_cast<int>((b & 0x7f800000u) + 0xc1000000u) >> 23 : 0;
  return details::__float((b & 0x80000000u) | (nonzero ? (b & 0x007fffffu) | 0x3f000000u : 0u));
}
inline float frexp(float x, int* e) restrict(amp) {
  return frexpf(x, e);
}

using std::acosf;
using std::asinf;
using std::atanf;
using std::atan2f;
using std::ceilf;
using std::cosf;
using std::coshf;
using std::expf;
using std::exp2f;
using std::fabsf;
using std::floorf;
using std::fmaxf;
using std::fminf;
using std::fmodf;
using std::frexpf;
using std::ldexpf;
using std::logf;
using std::log10f;
using std::log2f;
using std::modff;
using std::powf;
using std::roundf;
using std::sinf;
using std::sinhf;
using std::sqrtf;
using std::tanf;
using std::tanhf;
using std::truncf;
using std::acos;
using std::asin;
using std::atan;
using std::atan2;
using std::ceil;
using std::cos;
using std::cosh;
using std::exp;
using std::exp2;
using std::fabs;
using std::floor;
using std::fmax;
using std::fmin;
using std::fmod;
using std::frexp;
using std::ldexp;
using std::log;
using std::log10;
using std::log2;
using std::modf;
using std::pow;
using std::round;
using std::sin;
using std::sinh;
using std::sqrt;
using std::tan;
using std::tanh;
using std::trunc;

}  // namespace fast_math

#pragma float_control(push)
#pragma clang fp contract(off)
namespace precise_math {

// The float functions use no double outside the variant of a kernel for emulated accelerators, so
// that they run on accelerators without double precision too (the specification lets them require
// it). The fast double functions that use dfma (NANOHA_DFMA) are musl's in the variant of a kernel
// for emulated accelerators (WARP), where dfma is slow.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define NANOHA_DFMA(F, ...) (__nanoha_dxbc_emulated() ? details::__libm::F(__VA_ARGS__) : details::__fast::F(__VA_ARGS__))
#define NANOHA_P1F(N, F) \
  inline float N##f(float x) restrict(amp) { \
    return details::__fast::F##f(x); \
  } \
  inline float N(float x) restrict(amp) { \
    return details::__fast::F##f(x); \
  }
#define NANOHA_P1(N, F) \
  NANOHA_P1F(N, F) \
  inline double N(double x) restrict(amp) { \
    return details::__fast::F(x); \
  }
#define NANOHA_P1D(N, F) \
  NANOHA_P1F(N, F) \
  inline double N(double x) restrict(amp) { \
    return NANOHA_DFMA(F, x); \
  }
#define NANOHA_E(N, ...) (__nanoha_dxbc_emulated() ? details::__fast::__##N##f_e(__VA_ARGS__) : details::__fast::N##f(__VA_ARGS__))
#define NANOHA_DE(N, ...) (__nanoha_dxbc_emulated() ? details::__fast::__##N##_e(__VA_ARGS__) : details::__fast::N(__VA_ARGS__))
#define NANOHA_P1E(N) \
  inline float N##f(float x) restrict(amp) { \
    return NANOHA_E(N, x); \
  } \
  inline float N(float x) restrict(amp) { \
    return NANOHA_E(N, x); \
  } \
  inline double N(double x) restrict(amp) { \
    return NANOHA_DE(N, x); \
  }
#define NANOHA_P2(N) \
  inline float N##f(float x, float y) restrict(amp) { \
    return details::__fast::N##f(x, y); \
  } \
  inline float N(float x, float y) restrict(amp) { \
    return details::__fast::N##f(x, y); \
  } \
  inline double N(double x, double y) restrict(amp) { \
    return details::__fast::N(x, y); \
  }
NANOHA_P1D(acos, acos)
NANOHA_P1F(acosh, acosh)
inline double acosh(double x) restrict(amp) {
  return NANOHA_DE(acosh, x);
}
NANOHA_P1D(asin, asin)
NANOHA_P1D(asinh, asinh)
NANOHA_P1D(atan, atan)
NANOHA_P1D(atanh, atanh)
NANOHA_P1D(cbrt, cbrt)
NANOHA_P1(ceil, ceil)
NANOHA_P1E(cos)
inline float coshf(float x) restrict(amp) {
  return NANOHA_E(cosh, x);
}
inline float cosh(float x) restrict(amp) {
  return NANOHA_E(cosh, x);
}
inline double cosh(double x) restrict(amp) {
  return NANOHA_DFMA(cosh, x);
}
NANOHA_P1D(erf, erf)
NANOHA_P1D(erfc, erfc)
NANOHA_P1D(exp, exp)
inline float exp10f(float x) restrict(amp) {
  return details::__fast::exp10f(x);
}
inline float exp10(float x) restrict(amp) {
  return details::__fast::exp10f(x);
}
inline double exp10(double x) restrict(amp) {
  return NANOHA_DE(exp10, x);
}
NANOHA_P1D(exp2, exp2)
inline float expm1f(float x) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__expm1f_e(x) : details::__fast::expm1f(x);
}
inline float expm1(float x) restrict(amp) {
  return expm1f(x);
}
inline double expm1(double x) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__expm1_e(x) : details::__fast::expm1(x);
}
NANOHA_P1(fabs, fabs)
NANOHA_P1(floor, floor)
NANOHA_P1D(log, log)
NANOHA_P1D(log10, log10)
NANOHA_P1D(log1p, log1p)
NANOHA_P1D(log2, log2)
NANOHA_P1(logb, logb)
NANOHA_P1(nearbyint, rint)
NANOHA_P1(round, round)
NANOHA_P1E(sin)
inline float sinhf(float x) restrict(amp) {
  return NANOHA_E(sinh, x);
}
inline float sinh(float x) restrict(amp) {
  return NANOHA_E(sinh, x);
}
inline double sinh(double x) restrict(amp) {
  return NANOHA_DFMA(sinh, x);
}
NANOHA_P1(sqrt, sqrt)
NANOHA_P1E(tan)
inline float tanhf(float x) restrict(amp) {
  return details::__fast::tanhf(x);
}
inline float tanh(float x) restrict(amp) {
  return details::__fast::tanhf(x);
}
inline double tanh(double x) restrict(amp) {
  return NANOHA_DE(tanh, x);
}
inline float tgammaf(float x) restrict(amp) {
  return details::__fast::tgammaf(x);
}
inline float tgamma(float x) restrict(amp) {
  return details::__fast::tgammaf(x);
}
inline double tgamma(double x) restrict(amp) {
  return NANOHA_DE(tgamma, x);
}
NANOHA_P1(trunc, trunc)
inline float atan2f(float y, float x) restrict(amp) {
  return details::__fast::atan2f(y, x);
}
inline float atan2(float y, float x) restrict(amp) {
  return details::__fast::atan2f(y, x);
}
inline double atan2(double y, double x) restrict(amp) {
  return NANOHA_DFMA(atan2, y, x);
}
NANOHA_P2(copysign)
inline float fmodf(float x, float y) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__fmodf_e(x, y) : details::__fast::fmodf(x, y);
}
inline float fmod(float x, float y) restrict(amp) {
  return fmodf(x, y);
}
inline double fmod(double x, double y) restrict(amp) {
  return details::__fast::fmod(x, y);
}
inline float hypotf(float x, float y) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__hypotf_e(x, y) : details::__fast::hypotf(x, y);
}
inline float hypot(float x, float y) restrict(amp) {
  return hypotf(x, y);
}
inline double hypot(double x, double y) restrict(amp) {
  return NANOHA_DFMA(hypot, x, y);
}
NANOHA_P2(nextafter)
inline float powf(float x, float y) restrict(amp) {
  return details::__fast::powf(x, y);
}
inline float pow(float x, float y) restrict(amp) {
  return details::__fast::powf(x, y);
}
inline double pow(double x, double y) restrict(amp) {
  return NANOHA_DFMA(pow, x, y);
}
inline float remainderf(float x, float y) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__remainderf_e(x, y) : details::__fast::remainderf(x, y);
}
inline float remainder(float x, float y) restrict(amp) {
  return remainderf(x, y);
}
inline double remainder(double x, double y) restrict(amp) {
  return details::__fast::remainder(x, y);
}
NANOHA_P2(scalb)
#undef NANOHA_P2
#undef NANOHA_P1D
#undef NANOHA_P1
#undef NANOHA_P1F

// fmax and fmin order -0 below +0. They and fdim choose among their cases without branches, which
// cost more. The float ones (details::__fast) compare the bits, as float comparisons read
// subnormals as zero.
template<typename _Tp>
_Tp __nanoha_fmax(_Tp x, _Tp y) restrict(amp) {
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  return (x < y) | (x != x) | ((x == y) & (details::__fast::__signbit(x) != 0)) ? y : x;
}
template<typename _Tp>
_Tp __nanoha_fmin(_Tp x, _Tp y) restrict(amp) {
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  return (y < x) | (x != x) | ((x == y) & (details::__fast::__signbit(y) != 0)) ? y : x;
}
// fdim: a NaN operand makes x <= y false and passes through x - y.
template<typename _Tp>
_Tp __nanoha_fdim(_Tp x, _Tp y) restrict(amp) {
  return x <= y ? _Tp(0) : x - y;
}
inline float fmaxf(float x, float y) restrict(amp) {
  return details::__fast::fmaxf(x, y);
}
inline float fmax(float x, float y) restrict(amp) {
  return details::__fast::fmaxf(x, y);
}
inline double fmax(double x, double y) restrict(amp) {
  return __nanoha_fmax(x, y);
}
inline float fminf(float x, float y) restrict(amp) {
  return details::__fast::fminf(x, y);
}
inline float fmin(float x, float y) restrict(amp) {
  return details::__fast::fminf(x, y);
}
inline double fmin(double x, double y) restrict(amp) {
  return __nanoha_fmin(x, y);
}
inline float fdimf(float x, float y) restrict(amp) {
  return details::__fast::fdimf(x, y);
}
inline float fdim(float x, float y) restrict(amp) {
  return details::__fast::fdimf(x, y);
}
inline double fdim(double x, double y) restrict(amp) {
  return __nanoha_fdim(x, y);
}
inline float fmaf(float x, float y, float z) restrict(amp) {
  return NANOHA_E(fma, x, y, z);
}
inline float fma(float x, float y, float z) restrict(amp) {
  return fmaf(x, y, z);
}
inline double fma(double x, double y, double z) restrict(amp) {
  return NANOHA_DFMA(fma, x, y, z);
}
inline float frexpf(float x, int* e) restrict(amp) {
  return details::__fast::frexpf(x, e);
}
inline float frexp(float x, int* e) restrict(amp) {
  return frexpf(x, e);
}
inline double frexp(double x, int* e) restrict(amp) {
  return details::__fast::frexp(x, e);
}
inline float scalbnf(float x, int e) restrict(amp) {
  return details::__fast::scalbnf(x, e);
}
inline float scalbn(float x, int e) restrict(amp) {
  return scalbnf(x, e);
}
inline double scalbn(double x, int e) restrict(amp) {
  return details::__fast::scalbn(x, e);
}
inline float ldexpf(float x, int e) restrict(amp) {
  return scalbnf(x, e);
}
inline float ldexp(float x, int e) restrict(amp) {
  return scalbnf(x, e);
}
inline double ldexp(double x, int e) restrict(amp) {
  return scalbn(x, e);
}
inline int ilogbf(float x) restrict(amp) {
  return details::__fast::ilogbf(x);
}
inline int ilogb(float x) restrict(amp) {
  return ilogbf(x);
}
inline int ilogb(double x) restrict(amp) {
  return details::__fast::ilogb(x);
}
inline float lgammaf(float x, int* sign) restrict(amp) {
  return details::__fast::__lgammaf_r(x, sign);
}
inline float lgamma(float x, int* sign) restrict(amp) {
  return lgammaf(x, sign);
}
inline double lgamma(double x, int* sign) restrict(amp) {
  return details::__fast::__lgamma_d(x, sign, __nanoha_dxbc_emulated());
}
inline float modff(float x, float* ip) restrict(amp) {
  return details::__fast::modff(x, ip);
}
inline float modf(float x, float* ip) restrict(amp) {
  return modff(x, ip);
}
inline double modf(double x, double* ip) restrict(amp) {
  return details::__fast::modf(x, ip);
}
inline float remquof(float x, float y, int* quo) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__remquof_e(x, y, quo) : details::__fast::remquof(x, y, quo);
}
inline float remquo(float x, float y, int* quo) restrict(amp) {
  return remquof(x, y, quo);
}
inline double remquo(double x, double y, int* quo) restrict(amp) {
  return details::__fast::remquo(x, y, quo);
}
inline void sincosf(float x, float* s, float* c) restrict(amp) {
  NANOHA_E(sincos, x, s, c);
}
inline void sincos(float x, float* s, float* c) restrict(amp) {
  sincosf(x, s, c);
}
inline void sincos(double x, double* s, double* c) restrict(amp) {
  NANOHA_DE(sincos, x, s, c);
}
inline float nanf(int) restrict(amp) {
  return details::__fast::asfloat(0x7fc00000u);
}
inline double nan(int) restrict(amp) {
  return details::__fast::__dmake(0, 0x7ff80000u);
}
inline int isfinite(float x) restrict(amp) {
  return details::__fast::__isfinite(x);
}
inline int isfinite(double x) restrict(amp) {
  return details::__fast::__isfinite(x);
}
inline int isinf(float x) restrict(amp) {
  return details::__fast::__isinf(x);
}
inline int isinf(double x) restrict(amp) {
  return details::__fast::__isinf(x);
}
inline int isnan(float x) restrict(amp) {
  return details::__fast::__isnan(x);
}
inline int isnan(double x) restrict(amp) {
  return details::__fast::__isnan(x);
}
inline int signbitf(float x) restrict(amp) {
  return details::__fast::__signbit(x);
}
inline int signbit(float x) restrict(amp) {
  return signbitf(x);
}
inline int signbit(double x) restrict(amp) {
  return details::__fast::__signbit(x);
}
inline int isnormal(float x) restrict(amp) {
  const unsigned e = details::__fast::asuint(x) >> 23u & 0xffu;
  return static_cast<int>(e != 0 && e != 0xff);
}
inline int isnormal(double x) restrict(amp) {
  const unsigned e = details::__fast::__dhi(x) >> 20u & 0x7ffu;
  return static_cast<int>(e != 0 && e != 0x7ff);
}
// FP_NAN, FP_INFINITE, FP_ZERO, FP_SUBNORMAL, FP_NORMAL as in <math.h>: FP_NORMAL plus, for the
// one class that holds, its difference from it (integer arithmetic, no branches).
inline int fpclassify(float x) restrict(amp) {
  const unsigned u = details::__fast::asuint(x) & 0x7fffffffu;
  return FP_NORMAL + (static_cast<int>(u > 0x7f800000u) * (FP_NAN - FP_NORMAL)) + (static_cast<int>(u == 0x7f800000u) * (FP_INFINITE - FP_NORMAL)) +
         (static_cast<int>(u == 0u) * (FP_ZERO - FP_NORMAL)) + (static_cast<int>(u - 1u < 0x007fffffu) * (FP_SUBNORMAL - FP_NORMAL));
}
inline int fpclassify(double x) restrict(amp) {
  const unsigned h = details::__fast::__dhi(x) & 0x7fffffffu;
  const unsigned l = details::__fast::__dlo(x);
  const unsigned hl = h | static_cast<unsigned int>(l != 0u);
  return FP_NORMAL + (static_cast<int>(hl > 0x7ff00000u) * (FP_NAN - FP_NORMAL)) + (static_cast<int>(hl == 0x7ff00000u) * (FP_INFINITE - FP_NORMAL)) +
         (static_cast<int>(hl == 0u) * (FP_ZERO - FP_NORMAL)) + (static_cast<int>(hl - 1u < 0x000fffffu) * (FP_SUBNORMAL - FP_NORMAL));
}

#define NANOHA_EXTRA(N) \
  inline float N##f(float x) restrict(amp) { \
    return details::__fast::N##f(x); \
  } \
  inline float N(float x) restrict(amp) { \
    return details::__fast::N##f(x); \
  } \
  inline double N(double x) restrict(amp) { \
    return NANOHA_DFMA(N, x); \
  }
#define NANOHA_EXTRA_E(N) \
  inline float N##f(float x) restrict(amp) { \
    return details::__fast::N##f(x); \
  } \
  inline float N(float x) restrict(amp) { \
    return details::__fast::N##f(x); \
  } \
  inline double N(double x) restrict(amp) { \
    return NANOHA_DE(N, x); \
  }
NANOHA_EXTRA_E(cospi)
NANOHA_EXTRA(erfinv)
NANOHA_EXTRA(phi)
NANOHA_EXTRA(rcbrt)
inline float erfcinvf(float x) restrict(amp) {
  return details::__fast::erfcinvf(x);
}
inline float erfcinv(float x) restrict(amp) {
  return details::__fast::erfcinvf(x);
}
inline double erfcinv(double x) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__erfcinv_e(x) : details::__fast::erfcinv(x);
}
inline float probitf(float x) restrict(amp) {
  return details::__fast::probitf(x);
}
inline float probit(float x) restrict(amp) {
  return details::__fast::probitf(x);
}
inline double probit(double x) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__probit_e(x) : details::__fast::probit(x);
}
inline float rsqrtf(float x) restrict(amp) {
  return __nanoha_dxbc_emulated() ? details::__fast::__rsqrtf_e(x) : details::__fast::rsqrtf(x);
}
inline float rsqrt(float x) restrict(amp) {
  return rsqrtf(x);
}
inline double rsqrt(double x) restrict(amp) {
  return NANOHA_DFMA(rsqrt, x);
}
NANOHA_EXTRA_E(sinpi)
NANOHA_EXTRA_E(tanpi)
#undef NANOHA_EXTRA_E
#undef NANOHA_EXTRA
#undef NANOHA_P1E
#undef NANOHA_E
#undef NANOHA_DFMA
#undef NANOHA_DE
// NOLINTEND(cppcoreguidelines-macro-usage)

using std::acosf;
using std::asinf;
using std::atanf;
using std::atan2f;
using std::ceilf;
using std::cosf;
using std::coshf;
using std::expf;
using std::fabsf;
using std::floorf;
using std::fmodf;
using std::frexpf;
using std::hypotf;
using std::ldexpf;
using std::logf;
using std::log10f;
using std::modff;
using std::powf;
using std::sinf;
using std::sinhf;
using std::sqrtf;
using std::tanf;
using std::tanhf;
using std::acos;
using std::asin;
using std::atan;
using std::atan2;
using std::ceil;
using std::cos;
using std::cosh;
using std::exp;
using std::fabs;
using std::floor;
using std::fmod;
using std::frexp;
using std::hypot;
using std::ldexp;
using std::log;
using std::log10;
using std::modf;
using std::pow;
using std::sin;
using std::sinh;
using std::sqrt;
using std::tan;
using std::tanh;
using std::acosh;
using std::acoshf;
using std::asinh;
using std::asinhf;
using std::atanh;
using std::atanhf;
using std::cbrt;
using std::cbrtf;
using std::copysign;
using std::copysignf;
using std::erf;
using std::erfc;
using std::erfcf;
using std::erff;
using std::exp2;
using std::exp2f;
using std::expm1;
using std::expm1f;
using std::fdim;
using std::fdimf;
using std::fma;
using std::fmaf;
using std::fmax;
using std::fmaxf;
using std::fmin;
using std::fminf;
using std::ilogb;
using std::ilogbf;
using std::log1p;
using std::log1pf;
using std::log2;
using std::log2f;
using std::logb;
using std::logbf;
using std::nearbyint;
using std::nearbyintf;
using std::nextafter;
using std::nextafterf;
using std::remainder;
using std::remainderf;
using std::remquo;
using std::remquof;
using std::round;
using std::roundf;
using std::scalbn;
using std::scalbnf;
using std::tgamma;
using std::tgammaf;
using std::trunc;
using std::truncf;

}  // namespace precise_math
#pragma float_control(pop)

}  // namespace Concurrency

#endif  // _NANOHA_AMP_MATH_H
