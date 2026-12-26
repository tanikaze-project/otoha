#ifndef _NANOHA_LIBM_EXTRA_H
#define _NANOHA_LIBM_EXTRA_H

#include <nanoha_libm.h>

namespace Concurrency::details::__libm {

constexpr double __two_over_sqrtpi = 0x1.20dd750429b6dp+0;

// |a| and |b| below 2^995, so that the split does not overflow. No precise mark: the backend makes
// double arithmetic precise, so it is neither fused nor reordered.
inline void __two_prod(double a, double b, double* hi, double* lo) restrict(cpu, amp) {
  const double ca = 134217729.0 * a;
  const double ah = ca - (ca - a);
  const double al = a - ah;
  const double cb = 134217729.0 * b;
  const double bh = cb - (cb - b);
  const double bl = b - bh;
  *hi = a * b;
  *lo = (((ah * bh) - *hi) + (ah * bl) + (al * bh)) + (al * bl);
}

inline void __pi_mul(double r, double* hi, double* lo) restrict(cpu, amp) {
  const double pi_hi = std::numbers::pi;
  const double pi_lo = 0x1.1a62633145c07p-53;
  double e = 0.0;
  __two_prod(pi_hi, r, hi, &e);
  *lo = e + (pi_lo * r);
}

// x = n / 2 + r with |r| <= 1/4 and n mod 4 in *q, for finite |x| < 2^53.
inline double __half_reduce(double x, int* q) restrict(cpu, amp) {
  const double n = rint(x * 2.0);
  *q = static_cast<int>(fmod(n, 4.0));
  if(*q < 0)
    *q += 4;
  return x - (n * 0.5);
}

// Zeros and infinities follow C23 (sinpi(n) = +-0 with the sign of n, cospi(n + 1/2) = +0,
// tanpi(n) = +0 for positive even and negative odd n, tanpi(n + 1/2) = +inf for even n).
inline double sinpi(double x) restrict(cpu, amp) {
  if(__isfinite(x) == 0)
    return x - x;  // NOLINT(misc-redundant-expression)
  if(fabs(x) >= 0x1p53)
    return copysign(0.0, x);
  int q = 0;
  const double r = __half_reduce(x, &q);
  double hi = 0.0;
  double lo = 0.0;
  __pi_mul(r, &hi, &lo);
  double y = 0.0;
  switch(q) {
  case 0: y = __sin(hi, lo, 1); break;
  case 1: y = __cos(hi, lo); break;
  case 2: y = -__sin(hi, lo, 1); break;
  default: y = -__cos(hi, lo); break;
  }
  return y == 0.0 ? copysign(0.0, x) : y;
}

inline double cospi(double x) restrict(cpu, amp) {
  if(__isfinite(x) == 0)
    return x - x;  // NOLINT(misc-redundant-expression)
  if(fabs(x) >= 0x1p53)
    return 1.0;
  int q = 0;
  const double r = __half_reduce(x, &q);
  double hi = 0.0;
  double lo = 0.0;
  __pi_mul(r, &hi, &lo);
  double y = 0.0;
  switch(q) {
  case 0: y = __cos(hi, lo); break;
  case 1: y = -__sin(hi, lo, 1); break;
  case 2: y = -__cos(hi, lo); break;
  default: y = __sin(hi, lo, 1); break;
  }
  return y == 0.0 ? 0.0 : y;
}

inline double tanpi(double x) restrict(cpu, amp) {
  if(__isfinite(x) == 0)
    return x - x;  // NOLINT(misc-redundant-expression)
  if(fabs(x) >= 0x1p53)
    return copysign(0.0, x);
  int q = 0;
  const double r = __half_reduce(x, &q);
  if(r == 0.0) {
    if(q == 0)
      return copysign(0.0, x);
    if(q == 2)
      return copysign(0.0, -x);
    return q == 1 ? __builtin_inf() : -__builtin_inf();
  }
  double hi = 0.0;
  double lo = 0.0;
  __pi_mul(r, &hi, &lo);
  return __tan(hi, lo, static_cast<int>(static_cast<unsigned>(q) & 1u));
}

inline float sinpif(float x) restrict(cpu, amp) {
  return static_cast<float>(sinpi(x));
}
inline float cospif(float x) restrict(cpu, amp) {
  return static_cast<float>(cospi(x));
}
inline float tanpif(float x) restrict(cpu, amp) {
  return static_cast<float>(tanpi(x));
}

// x is scaled first, exactly, so that the products cannot overflow.
inline double rsqrt(double x) restrict(cpu, amp) {
  if(! (x > 0.0) || (__isfinite(x) == 0))
    return 1.0 / sqrt(x);
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  const int e = ilogb(x) & ~1;
  const double m = scalbn(x, -e);
  const double y = 1.0 / sqrt(m);
  double s = 0.0;
  double se = 0.0;
  double p = 0.0;
  double pe = 0.0;
  __two_prod(y, y, &s, &se);
  __two_prod(m, s, &p, &pe);
  const double r = ((1.0 - p) - pe) - (m * se);
  return scalbn(y + (0.5 * y * r), -e / 2);
}
inline float rsqrtf(float x) restrict(cpu, amp) {
  return static_cast<float>(1.0 / sqrt(static_cast<double>(x)));
}
inline double rcbrt(double x) restrict(cpu, amp) {
  if(x == 0.0 || (__isfinite(x) == 0))
    return 1.0 / cbrt(x);
  const int l = ilogb(x);
  const int e = l - (((l % 3) + 3) % 3);
  const double m = scalbn(x, -e);
  const double y = 1.0 / cbrt(m);
  double s = 0.0;
  double se = 0.0;
  double t = 0.0;
  double te = 0.0;
  double p = 0.0;
  double pe = 0.0;
  __two_prod(y, y, &s, &se);
  __two_prod(s, y, &t, &te);
  te += se * y;
  __two_prod(m, t, &p, &pe);
  const double r = (p - 1.0) + (pe + (m * te));
  return scalbn(y - (y * (1.0 / 3.0) * r), -e / 3);
}
inline float rcbrtf(float x) restrict(cpu, amp) {
  return static_cast<float>(1.0 / cbrt(static_cast<double>(x)));
}

// One function for both, so that a kernel that needs erf and erfc at run time holds their steps
// once.
namespace _erf {
inline double __erf_or_erfc(double x, bool complement) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  const uint32_t ix = hx & 0x7fffffffu;
  const int sign = static_cast<int>(hx >> 31u);
  if(ix >= 0x7ff00000u)
    // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
    return complement ? (2 * sign) + (1 / x) : 1 - (2 * sign) + (1 / x);
  if(ix < 0x3feb0000u) { // |x| < 0.84375
    if(! complement && ix < 0x3e300000u) // |x| < 2^-28
      return 0.125 * ((8 * x) + (efx8 * x));
    if(complement && ix < 0x3c700000u) // |x| < 2^-56
      return 1.0 - x;
    const double z = x * x;
    const double r = pp0 + (z * (pp1 + (z * (pp2 + (z * (pp3 + (z * pp4)))))));
    const double s = 1.0 + (z * (qq1 + (z * (qq2 + (z * (qq3 + (z * (qq4 + (z * qq5)))))))));
    const double y = r / s;
    if(! complement)
      return x + (x * y);
    if((sign != 0) || ix < 0x3fd00000u) // x < 1/4
      return 1.0 - (x + (x * y));
    return 0.5 - (x - 0.5 + (x * y));
  }
  if(ix < (complement ? 0x403c0000u : 0x40180000u)) { // erfc: |x| < 28, erf: |x| < 6
    const double e = erfc2(ix, x);
    // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
    return complement ? ((sign != 0) ? 2 - e : e) : ((sign != 0) ? -(1 - e) : 1 - e);
  }
  if(complement)
    return (sign != 0) ? 2 - 0x1p-1022 : 0x1p-1022 * 0x1p-1022;
  return (sign != 0) ? -(1 - 0x1p-1022) : 1 - 0x1p-1022;
}
}  // namespace _erf
using _erf::__erf_or_erfc;

// The y > 0 with erf(y) = a (0 < a <= 1/2) or, with complement, erfc(y) = a (0 < a < 1/2). Four
// steps are needed deep in the tail of erfc. The loop is not unrolled, to keep the kernel small.
inline double __erfinv_solve(double a, bool complement) restrict(cpu, amp) {
  // Winitzki's approximation of erf^-1 (constant 0.147) as the initial value.
  const double w = complement ? log(a * (2.0 - a)) : log1p(-a * a);
  const double t = (2.0 / (std::numbers::pi * 0.147)) + (w / 2.0);
  double y = sqrt(sqrt((t * t) - (w / 0.147)) - t);
#pragma clang loop unroll(disable)
  for(int i = 0; i < 4; ++i) {
    const double g = __erf_or_erfc(y, complement) - a;
    const double d = (complement ? -__two_over_sqrtpi : __two_over_sqrtpi) * exp(-y * y);
    if(d == 0.0)
      break;
    y -= g / (d + (y * g));
  }
  return y;
}

// One call of __erfinv_solve each, with complement chosen at run time: the solver's functions
// appear once in a kernel.
inline double erfinv(double x) restrict(cpu, amp) {
  if(! (x >= -1.0 && x <= 1.0))
    return __math_invalid(x);
  const double a = fabs(x);
  if(a == 1.0)
    return copysign(__builtin_inf(), x);
  if(a == 0.0)
    return x;
  const bool complement = a > 0.5;
  return copysign(__erfinv_solve(complement ? 1.0 - a : a, complement), x);
}

// erfcinv(1) = +0.
inline double erfcinv(double q) restrict(cpu, amp) {
  if(! (q >= 0.0 && q <= 2.0))
    return __math_invalid(q);
  if(q == 0.0)
    return __builtin_inf();
  if(q == 2.0)
    return -__builtin_inf();
  const bool mid = q >= 0.5 && q <= 1.5;
  const double x = 1.0 - q;
  const double c = q < 1.0 ? q : 2.0 - q;
  const double y = __erfinv_solve(mid ? fabs(x) : c, ! mid);
  // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
  return (mid ? x < 0.0 : q > 1.0) ? -y : y;
}

// 0 - the product, not its negation, so that probit(1/2) is +0.
inline double probit(double p) restrict(cpu, amp) {
  return 0.0 - (std::numbers::sqrt2 * erfcinv(2.0 * p));
}

inline double phi(double x) restrict(cpu, amp) {
  if(! (fabs(x) <= 40.0))
    // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
    return (__isnan(x) != 0) ? x : x > 0.0 ? 1.0 : 0.0;
  const double c = 0x1.6a09e667f3bcdp-1;
  const double c_lo = -0x1.bdd3413b26456p-55; // 1/sqrt(2)
  double z = 0.0;
  double e = 0.0;
  __two_prod(-x, c, &z, &e);
  const double dz = e - (x * c_lo);
  return 0.5 * (erfc(z) - (dz * __two_over_sqrtpi * exp(-z * z)));
}

inline float erfinvf(float x) restrict(cpu, amp) {
  return static_cast<float>(erfinv(x));
}
inline float erfcinvf(float x) restrict(cpu, amp) {
  return static_cast<float>(erfcinv(x));
}
inline float probitf(float x) restrict(cpu, amp) {
  return static_cast<float>(probit(x));
}
inline float phif(float x) restrict(cpu, amp) {
  return static_cast<float>(phi(x));
}

} // namespace Concurrency::details::__libm

#endif  // _NANOHA_LIBM_EXTRA_H
