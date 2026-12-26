// Float functions compute in float: the accelerator's double rate is a small fraction of its float
// rate.
//
// The using-directive makes __fast::f the musl function where this header has none.
#pragma once

#include <aoarashi/multi_float_math.h>

namespace Concurrency {
namespace details {
namespace __fast {

using namespace __libm;

// The device pass compiles the casts as Direct3D's ftoi and ftou (NaN gives 0, the rest saturates);
// on the host they are spelled out, as C++ leaves NaN and values out of range undefined.
inline int __ftoi(float x) restrict(amp) {
  return static_cast<int>(x);
}
inline int __ftoi(float x) restrict(cpu) {
  return x != x ? 0 : x >= 0x1p31f ? 0x7fffffff : x < -0x1p31f ? -0x7fffffff - 1 : static_cast<int>(x);
}
inline uint32_t __ftou(float x) restrict(amp) {
  return static_cast<uint32_t>(x);
}
inline uint32_t __ftou(float x) restrict(cpu) {
  return ! (x > 0.0f) ? 0u : x >= 0x1p32f ? 0xffffffffu : static_cast<uint32_t>(x);
}

// The accelerator's float arithmetic (comparisons, min and max too) reads a subnormal operand as
// zero and flushes a subnormal result to zero, keeping the sign; moves, selections and integer
// operations keep them. So subnormals are read and written through their bits.

// The bits of m in [1, 2) and *e with a = m 2^*e for a finite magnitude a (bits); zero gives -276.
inline uint32_t __sig_exp(uint32_t a, int* e) restrict(cpu, amp) {
  const bool sub = a < 0x00800000u;
  const uint32_t n = sub ? asuint(static_cast<float>(a)) : a;
  *e = static_cast<int>(n >> 23) - (sub ? 276 : 127);
  return (n & 0x007fffffu) | 0x3f800000u;
}
// x 2^64 for |x| < 2^-60, subnormal x included.
inline float __up64f(float x) restrict(cpu, amp) {
  const uint32_t a = asuint(x) & 0x7fffffffu;
  const float m = a < 0x00800000u ? static_cast<float>(a) * 0x1p-85f : asfloat(a + (64u << 23));
  return asfloat(asuint(m) | (asuint(x) & 0x80000000u));
}
// y 2^k rounded once, for |y| 2^k < 2^-125 and -275 <= k <= -22.
inline float __tinyf(float y, int k) restrict(cpu, amp) {
  const float m = __rintf(__builtin_fabsf(y) * asfloat(static_cast<uint32_t>(k + 276) << 23));
  return asfloat(__ftou(m) | (asuint(y) & 0x80000000u));
}
// y 2^k rounded once, for a normal y or zero and -275 <= k <= -22.
inline float __scaledownf(float y, int k) restrict(cpu, amp) {
  const uint32_t u = asuint(y);
  const bool normal = static_cast<int>(u >> 23 & 0xffu) + k >= 1;
  return normal ? asfloat(u + (static_cast<uint32_t>(k) << 23)) : __tinyf(y, k);
}

inline double fma(double x, double y, double z) restrict(cpu, amp) {
  return __fma(x, y, z);
}

// s1 + s2 is rounded to odd, so that the one rounding of s0 + t is that of the exact sum. In a
// product that is not finite a subnormal factor is taken as 1: float arithmetic reads it as zero.
inline float __round_odd_sum(float a, float b) restrict(cpu, amp) {
  float e;
  const float t = aoarashi::v0::two_sum(a, b, &e);
  const uint32_t u = asuint(t);
  const bool adjust = (e != 0.0f) & ((u & 1u) == 0u);
  return adjust ? asfloat((e < 0.0f) == (t < 0.0f) ? u + 1u : u - 1u) : t;
}
// v 2^n where that is normal or above the range (inf of v's sign); zero, inf and NaN stay. Not
// aoarashi::v0::low_level::add_exp, whose steps for subnormal values and results fmaf does not take.
inline float __move_exp(float v, int n) restrict(cpu, amp) {
  const unsigned u = __builtin_bit_cast(unsigned, v), e = u >> 23 & 0xffu, s = u & 0x80000000u;
  const int m = static_cast<int>(e) + n;
  const unsigned r = m < 1 ? s : m > 254 ? (s | 0x7f800000u) : u + (static_cast<unsigned>(n) << 23);
  return __builtin_bit_cast(float, ((e == 0u) | (e == 0xffu)) ? u : r);
}
inline float fmaf(float x, float y, float z) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), uy = asuint(y), uz = asuint(z);
  const uint32_t ax = ux & 0x7fffffffu, ay = uy & 0x7fffffffu, az = uz & 0x7fffffffu;
  const uint32_t sp = (ux ^ uy) & 0x80000000u, sz = uz & 0x80000000u;
  int ex, ey, ez;
  const float xs = asfloat(__sig_exp(ax, &ex) | sp), ys = asfloat(__sig_exp(ay, &ey));
  const uint32_t mz = __sig_exp(az, &ez);
  const int ep = ex + ey, dz = ez - ep;
  const uint32_t zb = dz < -60 ? 67u << 23 : static_cast<uint32_t>(dz + 127) << 23 | (mz & 0x007fffffu);
  float e, tl;
  const float p = aoarashi::v0::two_prod(xs, ys, &e);
  const aoarashi::v0::triple_float s = aoarashi::v0::low_level::exact_sum<3, float>(p, e, asfloat(ez < -149 ? 0u : zb | sz));
  const float r = aoarashi::v0::fast_two_sum(s.v[0], __round_odd_sum(s.v[1], s.v[2]), &tl);
  const float rn = __move_exp(r, ep);
  const float sc = asfloat(static_cast<uint32_t>(ep < -249 ? 27 : ep + 276) << 23);
  const float a = r * sc, b = tl * sc, k = asfloat(0x4b000000u | (asuint(a) & 0x80000000u));
  const float n = (k + a) - k, d = a - n;
  const float nt = n + (d == 0.5f && b > 0.0f ? 1.0f : d == -0.5f && b < 0.0f ? -1.0f : 0.0f);
  const float rs = asfloat(__ftou(__builtin_fabsf(nt)) | (asuint(r) & 0x80000000u));
  const float v = dz >= 27 ? z : static_cast<int>(asuint(r) >> 23 & 0xffu) + ep >= 1 ? rn : rs;
  const float xr = ax - 1u < 0x007fffffu ? asfloat((ux & 0x80000000u) | 0x3f800000u) : x;
  const float yr = ay - 1u < 0x007fffffu ? asfloat((uy & 0x80000000u) | 0x3f800000u) : y;
  const float zero_xy = ez < -149 ? asfloat(sp & sz) : z;
  const bool finite_xy = (ax < 0x7f800000u) & (ay < 0x7f800000u), zero = (ex < -149) | (ey < -149);
  return ! finite_xy ? xr * yr + z : az >= 0x7f800000u ? z : zero ? zero_xy : v;
}

// _e: the variant for emulated accelerators (WARP), where double multiplication and addition are
// cheap. r = x y + z rounds to the right float unless it is halfway between floats; there it is
// made odd toward x y + z.
inline float __fmaf_e(float x, float y, float z) restrict(cpu, amp) {
  const double xy = static_cast<double>(x) * y; // a separate statement: not contracted
  const double r = xy + z;
  uint32_t lo = __dlo(r), hi = __dhi(r);
  // Subnormal operands and results: fmaf (whether ftod and dtof keep subnormals is the accelerator's).
  if(((asuint(x) & 0x7fffffffu) - 1u < 0x007fffffu) | ((asuint(y) & 0x7fffffffu) - 1u < 0x007fffffu) | ((asuint(z) & 0x7fffffffu) - 1u < 0x007fffffu) |
     ((hi & 0x7fffffffu) - 1u < 0x380fffffu))
    return fmaf(x, y, z);
  if((lo & 0x1fffffffu) == 0x10000000u) {
    const bool s = hi >> 31;
    const double t = s == (xy < z) ? xy - r + z : z - r + xy;
    const uint32_t inexact = t != 0.0, down = inexact & (s ^ (t < 0.0));
    hi -= down & (lo == 0u);
    lo = (lo - down) | inexact;
  }
  return static_cast<float>(__dmake(lo, hi));
}

// Direct3D lets the rounding instructions read a subnormal as zero, which floor (of a negative one)
// and ceil (positive) would round to the wrong integer: -1 and 1 from the bits.

inline float floorf(float x) restrict(cpu, amp) {
  return asuint(x) - 0x80000001u < 0x007fffffu ? -1.0f : __floorf(x);
}
inline float ceilf(float x) restrict(cpu, amp) {
  return asuint(x) - 1u < 0x007fffffu ? 1.0f : __ceilf(x);
}
inline float truncf(float x) restrict(cpu, amp) {
  return __truncf(x);
}
inline float rintf(float x) restrict(cpu, amp) {
  return __rintf(x);
}
inline float roundf(float x) restrict(cpu, amp) {
  const float t = truncf(x);
  return __builtin_fabsf(x - t) >= 0.5f ? t + __builtin_copysignf(1.0f, x) : t;
}
// Below 1 the fraction is x itself (x - t would flush a subnormal x).
inline float modff(float x, float* ip) restrict(cpu, amp) {
  const float t = truncf(x);
  *ip = t;
  return (asuint(x) & 0x7fffffffu) < 0x3f800000u ? x : __builtin_copysignf(__isinf(x) ? 0.0f : x - t, x);
}

// The significand of a nonzero finite magnitude a (bits) with its leading 1 at bit 23, and its
// exponent field (0 or below for a subnormal).
inline uint32_t __sig24(uint32_t a, int* e) restrict(cpu, amp) {
  const int ea = static_cast<int>(a >> 23);
  const int sh = ea ? 0 : __builtin_clz(a | 1u) - 8;
  *e = ea ? ea : 1 - sh;
  return ea ? (a & 0x007fffffu) | 0x00800000u : a << sh;
}
// For finite magnitudes ax >= ay > 0 (bits): the remainder, below *__y (|y|'s significand), in
// units of 2^(*ey - 150), and in *q the quotient mod 8.
inline uint32_t __fmodf_sig(uint32_t ax, uint32_t ay, int* ey, uint32_t* __y, uint32_t* q) restrict(cpu, amp) {
  int ex;
  const uint32_t __x = __sig24(ax, &ex), y = __sig24(ay, ey);
  uint32_t r = __x >= y ? __x - y : __x, qq = __x >= y ? 1u : 0u;
  const float ry = __rcpf(static_cast<float>(y));
  for(int d = ex - *ey; d > 0;) {
    const int s = d < 8 ? d : 8;
    d -= s;
    const uint32_t rs = r << s;
    uint32_t qd = static_cast<uint32_t>(static_cast<float>(rs) * ry);
    r = rs - qd * y;
    if(static_cast<int>(r) < 0)
      r += y, qd -= 1u;
    else if(r >= y)
      r -= y, qd += 1u;
    qq = (qq << s) + qd;
  }
  *__y = y;
  *q = qq & 7u;
  return r;
}
// r 2^(ey - 150) with the sign bits s, for r < 2^24 and a multiple of 2^-149.
inline float __sig_float(uint32_t r, int ey, uint32_t s) restrict(cpu, amp) {
  const bool tiny = (ey < 1) | ((ey <= 25) & (r < 0x01000000u >> ((ey - 1) & 31)));
  const uint32_t b = ey >= 1 ? r << ((ey - 1) & 31) : r >> ((1 - ey) & 31);
  const float v = static_cast<float>(r) * 0x1p-23f * asfloat(static_cast<uint32_t>(ey) << 23);
  return asfloat((tiny ? b : asuint(v)) | s);
}
// y zero or NaN (in one comparison), x inf or NaN.
inline bool __fmodf_special(uint32_t ax, uint32_t ay) restrict(cpu, amp) {
  return ay - 1u >= 0x7f800000u || ax >= 0x7f800000u;
}
inline float fmodf(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ax = ux & 0x7fffffffu, ay = asuint(y) & 0x7fffffffu;
  if(__fmodf_special(ax, ay))
    return (x * y) / (x * y);
  if(ax < ay)
    return x;
  int ey;
  uint32_t __y, q;
  const uint32_t r = __fmodf_sig(ax, ay, &ey, &__y, &q);
  return __sig_float(r, ey, ux & 0x80000000u);
}
inline float remquof(float x, float y, int* quo) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), uy = asuint(y), ax = ux & 0x7fffffffu, ay = uy & 0x7fffffffu;
  const uint32_t sq = (ux ^ uy) & 0x80000000u;
  if(__fmodf_special(ax, ay)) {
    *quo = 0;
    return (x * y) / (x * y);
  }
  if(ax < ay) {
    int ex, ey;
    const uint32_t __x = __sig24(ax, &ex), __y = __sig24(ay, &ey);
    const uint32_t ax2 = ax < 0x00800000u ? ax << 1 : ax + 0x00800000u;
    const bool up = (ax2 < 0x7f800000u ? ax2 : 0x7f800000u) > ay;
    *quo = up ? (sq ? -1 : 1) : 0;
    return up ? __sig_float((__y << ((ey - ex) & 31)) - __x, ex, ~ux & 0x80000000u) : x;
  }
  int ey;
  uint32_t __y, q;
  uint32_t r = __fmodf_sig(ax, ay, &ey, &__y, &q);
  const bool up = 2u * r > __y || (2u * r == __y && (q & 1u));
  const uint32_t s = (ux & 0x80000000u) ^ (up ? 0x80000000u : 0u);
  r = up ? __y - r : r;
  q = (q + (up ? 1u : 0u)) & 7u;
  *quo = sq ? -static_cast<int>(q) : static_cast<int>(q);
  return __sig_float(r, ey, s);
}
inline float remainderf(float x, float y) restrict(cpu, amp) {
  int q;
  return remquof(x, y, &q);
}

// x normal, |y| in [2^-102, 2^126) and x's exponent at most 20 above y's, as __rem_near needs.
inline bool __fmodf_near(uint32_t ax, uint32_t ay) restrict(cpu, amp) {
  return (ay - 0x0c800000u < 0x72000000u) & (static_cast<int>(ax >> 23) - static_cast<int>(ay >> 23) <= 20) & (ax - 0x00800000u < 0x7f000000u);
}
inline float __rem_near(float a, float b, int* n) restrict(cpu, amp) {
  const float q0 = 2.0f * a > b ? 1.0f : 0.0f, q1 = __rintf(a * __rcpf(b)), q = a < b ? q0 : q1;
  const double p = static_cast<double>(q) * b; // a separate statement: not contracted
  *n = static_cast<int>(q);
  return static_cast<float>(a - p);
}
inline float __fmodf_e(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ax = ux & 0x7fffffffu, ay = asuint(y) & 0x7fffffffu;
  if(! __fmodf_near(ax, ay))
    return fmodf(x, y);
  const float b = asfloat(ay);
  int n;
  float r = __rem_near(asfloat(ax), b, &n);
  r = r < 0.0f ? r + b : r;
  return asfloat(asuint(r) | (ux & 0x80000000u));
}
inline float __remquof_e(float x, float y, int* quo) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), uy = asuint(y), ax = ux & 0x7fffffffu, ay = uy & 0x7fffffffu;
  if(! __fmodf_near(ax, ay))
    return remquof(x, y, quo);
  // Not two comparisons of R, the quotient's parity changed by each, which are slower on WARP.
  const float b = asfloat(ay);
  int n;
  const float r = __rem_near(asfloat(ax), b, &n), t = 2.0f * __builtin_fabsf(r);
  const bool big = t > b, flip = (t == b) & ((n & 1) != 0);
  const float sb = asfloat(ay | (asuint(r) & 0x80000000u));
  const float r1 = big ? r - sb : r;
  const float r2 = flip ? -r1 : r1;
  n += (big | flip) ? 1 - static_cast<int>(asuint(r) >> 30 & 2u) : 0;
  *quo = (ux ^ uy) & 0x80000000u ? -(n & 7) : n & 7;
  return asfloat(asuint(r2) ^ (ux & 0x80000000u));
}
// One comparison of |R| with b. Slower on WARP: two comparisons of R, __fmodf_e's steps then the
// upper half less b, and the comparisons or the correction of R in double.
inline float __remainderf_e(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ax = ux & 0x7fffffffu, ay = asuint(y) & 0x7fffffffu;
  if(! __fmodf_near(ax, ay))
    return remainderf(x, y);
  const float b = asfloat(ay);
  int n;
  const float r = __rem_near(asfloat(ax), b, &n), t = 2.0f * __builtin_fabsf(r);
  const bool big = t > b, flip = (t == b) & ((n & 1) != 0);
  const float sb = asfloat(ay | (asuint(r) & 0x80000000u));
  const float r1 = big ? r - sb : r;
  const float r2 = flip ? -r1 : r1;
  return asfloat(asuint(r2) ^ (ux & 0x80000000u));
}

inline float frexpf(float x, int* e) restrict(cpu, amp) {
  const uint32_t u = asuint(x), a = u & 0x7fffffffu;
  int k;
  const uint32_t m = __sig_exp(a, &k);
  const bool keep = a - 1u >= 0x7f7fffffu; // zero, inf, NaN
  *e = keep ? 0 : k + 1;
  return keep ? x : asfloat((m - 0x00800000u) | (u & 0x80000000u));
}
inline double frexp(double x, int* e) restrict(cpu, amp) {
  const uint32_t h = __dhi(x), sub = ((h & 0x7fffffffu) >> 20) == 0u;
  const double y = sub ? x * 0x1p64 : x;
  const uint32_t hy = __dhi(y), ee = hy >> 20 & 0x7ffu;
  const bool keep = ((ee == 0x7ffu) | (((hy & 0x7fffffffu) | __dlo(y)) == 0u)) != 0;
  *e = keep ? 0 : static_cast<int>(ee) - 0x3fe - (sub ? 64 : 0);
  return keep ? x : __dmake(__dlo(y), (hy & 0x800fffffu) | 0x3fe00000u);
}

inline void __bit64(int k, uint32_t* h, uint32_t* l) restrict(cpu, amp) {
  const uint32_t b = 1u << (k & 31);
  *l = k < 32 ? b : 0u;
  *h = k < 32 ? 0u : b;
}
inline double __round_bits(double x, bool up_if_neg, bool up_if_pos, bool half) restrict(cpu, amp) {
  const uint32_t hi = __dhi(x), lo = __dlo(x);
  const int e = static_cast<int>(hi >> 20 & 0x7ffu) - 1023;
  const bool neg = hi >> 31, up = neg ? up_if_neg : up_if_pos;
  const bool nz = ((hi & 0x7fffffffu) | lo) != 0;
  const bool one = half ? e == -1 : nz && up;
  const double below_one = __dmake(0u, (hi & 0x80000000u) | (one ? 0x3ff00000u : 0u));
  const int s = e < 0 ? 52 : e > 51 ? 1 : 52 - e;
  uint32_t uh, ul, hh, hl;
  __bit64(s, &uh, &ul);
  __bit64(s - 1, &hh, &hl);
  const uint32_t ml = ul ? ul - 1u : 0xffffffffu, mh = ul ? 0u : uh - 1u;
  const bool frac = ((hi & mh) | (lo & ml)) != 0;
  const uint32_t ah = half ? hh : frac && up ? uh : 0u, al = half ? hl : frac && up ? ul : 0u;
  const uint32_t l = lo + al, h = hi + ah + (l < lo ? 1u : 0u);
  const double mid = __dmake(l & ~ml, h & ~mh), r = e < 0 ? below_one : mid;
  return e >= 52 ? x : r;
}
inline bool __small_int(double x) restrict(cpu, amp) {
  const uint32_t h = __dhi(x), l = __dlo(x);
  const int e = static_cast<int>(h >> 20 & 0x7ffu) - 1023;
  if(e < 0)
    return ((h & 0x7fffffffu) | l) == 0u;
  if(e >= 16)
    return false;
  uint32_t uh, ul;
  __bit64(52 - e, &uh, &ul);
  return ((h & (ul ? 0u : uh - 1u)) | (l & (ul ? ul - 1u : 0xffffffffu))) == 0u;
}
// From the bits: Direct3D flushes the subnormal results of float arithmetic to zero.
inline float scalbnf(float x, int n) restrict(cpu, amp) {
  const uint32_t u = asuint(x), s = u & 0x80000000u, a = u & 0x7fffffffu;
  const bool sub = a < 0x00800000u;
  const int shift = __builtin_clz(a | 1u) - 8;
  const uint32_t sig = sub ? a << (shift & 31) : (a & 0x007fffffu) | 0x00800000u;
  const int e = sub ? 1 - shift : static_cast<int>(a >> 23);
  const int ne = e + (n > 512 ? 512 : n < -512 ? -512 : n);
  const int r = 1 - ne < 1 ? 1 : 1 - ne > 25 ? 25 : 1 - ne;
  const uint32_t q = sig >> r, rem = sig & ((1u << r) - 1u), half = 1u << (r - 1);
  const uint32_t tiny = s | (q + (rem > half || (rem == half && (q & 1u)) ? 1u : 0u));
  const uint32_t normal = s | static_cast<uint32_t>(ne) << 23 | (sig & 0x007fffffu);
  const uint32_t res = ne >= 0xff ? s | 0x7f800000u : ne >= 1 ? normal : tiny;
  return a == 0u || a >= 0x7f800000u ? x : asfloat(res);
}
// The test for an integer n is on the bits, for a subnormal n; for n inf or NaN a subnormal x is
// taken as 1 with its sign.
inline float scalbf(float x, float n) restrict(cpu, amp) {
  const uint32_t u = asuint(n), a = u & 0x7fffffffu;
  if(a >= 0x7f800000u)
    return __libm::scalbf((asuint(x) & 0x7fffffffu) - 1u < 0x007fffffu ? asfloat((asuint(x) & 0x80000000u) | 0x3f800000u) : x, n);
  const int e = static_cast<int>(a >> 23) - 127;
  const bool frac = (a - 1u < 0x007fffffu) | ((e < 0) & (a >= 0x00800000u)) | ((e >= 0) & (e < 23) & ((a & (0x007fffffu >> (e & 31))) != 0u));
  const int k = e >= 16 ? (u >> 31 ? -65000 : 65000) : __ftoi(n);
  return frac ? __builtin_nanf("") : scalbnf(x, k);
}
inline int __ilogb_bits(uint32_t a) restrict(cpu, amp) {
  return a < 0x00800000u ? -118 - __builtin_clz(a | 1u) : static_cast<int>(a >> 23) - 127;
}
inline float logbf(float x) restrict(cpu, amp) {
  const uint32_t a = asuint(x) & 0x7fffffffu;
  const float special = a >= 0x7f800000u ? x * x : -__builtin_inff();
  return a - 1u >= 0x7f7fffffu ? special : static_cast<float>(__ilogb_bits(a));
}
inline int ilogbf(float x) restrict(cpu, amp) {
  const uint32_t a = asuint(x) & 0x7fffffffu;
  const int special = a >= 0x7f800000u ? 0x7fffffff : -0x7fffffff - 1;
  return a - 1u >= 0x7f7fffffu ? special : __ilogb_bits(a);
}
inline double trunc(double x) restrict(cpu, amp) {
  return __round_bits(x, false, false, false);
}
inline double floor(double x) restrict(cpu, amp) {
  return __round_bits(x, true, false, false);
}
inline double ceil(double x) restrict(cpu, amp) {
  return __round_bits(x, false, true, false);
}
inline double round(double x) restrict(cpu, amp) {
  return __round_bits(x, false, false, true);
}
inline double modf(double x, double* ip) restrict(cpu, amp) {
  const double t = trunc(x);
  *ip = t;
  const double f = __isinf(x) ? 0.0 : x - t;
  return __dmake(__dlo(f), __dhi(f) | (__dhi(x) & 0x80000000u));
}
inline double nextafter(double x, double y) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), lx = __dlo(x), hy = __dhi(y), ly = __dlo(y);
  const uint32_t ax = hx & 0x7fffffffu, ay = hy & 0x7fffffffu;
  const bool xz = (ax | lx) == 0u, yz = (ay | ly) == 0u;
  // | and & (not || and &&): no branches.
  const bool down = (ax > ay) | ((ax == ay) & (lx > ly)) | ((hx ^ hy) >> 31 != 0u);
  const uint32_t l = down ? lx - 1u : lx + 1u;
  const uint32_t h = down ? hx - (lx == 0u ? 1u : 0u) : hx + (l == 0u ? 1u : 0u);
  const double step = __dmake(xz ? 1u : l, xz ? hy & 0x80000000u : h);
  const bool nan = (__isnan(x) | __isnan(y)) != 0, same = ((hx == hy) & (lx == ly)) | (xz & yz);
  const double r = same ? y : step;
  return nan ? x + y : r;
}
inline float nextafterf(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), uy = asuint(y), ax = ux & 0x7fffffffu, ay = uy & 0x7fffffffu;
  // | and & (not || and &&): no branches.
  const bool down = (ax > ay) | ((ux ^ uy) >> 31 != 0u);
  const uint32_t step = ax == 0u ? (uy & 0x80000000u) | 1u : down ? ux - 1u : ux + 1u;
  const bool nan = (ax > 0x7f800000u) | (ay > 0x7f800000u), same = (ux == uy) | ((ax | ay) == 0u);
  const float r = same ? y : asfloat(step);
  return nan ? x + y : r;
}

// The order is from the bits: a comparison would read subnormals as zero.
inline int __forder(float x) restrict(cpu, amp) {
  const uint32_t u = asuint(x);
  return static_cast<int>(u ^ (static_cast<uint32_t>(static_cast<int>(u) >> 31) >> 1));
}
inline float fmaxf(float x, float y) restrict(cpu, amp) {
  const bool xn = __isnan(x) != 0, yn = __isnan(y) != 0;
  return xn | (! yn & (__forder(x) < __forder(y))) ? y : x;
}
inline float fminf(float x, float y) restrict(cpu, amp) {
  const bool xn = __isnan(x) != 0, yn = __isnan(y) != 0;
  return xn | (! yn & (__forder(y) < __forder(x))) ? y : x;
}
// Operands both below 2^-60 are scaled by 2^64, so that neither they nor the difference are
// subnormal.
inline float fdimf(float x, float y) restrict(cpu, amp) {
  const bool both_tiny = ((asuint(x) & 0x7fffffffu) < 0x21800000u) & ((asuint(y) & 0x7fffffffu) < 0x21800000u);
  const float ux = __up64f(x), uy = __up64f(y);
  const float xs = both_tiny ? ux : x, ys = both_tiny ? uy : y, d = xs - ys, ds = __scaledownf(d, -64);
  const float r = both_tiny ? ds : d;
  return xs <= ys ? 0.0f : r;
}

inline double scalbn(double x, int n) restrict(cpu, amp) {
  const uint32_t hi = __dhi(x);
  const int e = static_cast<int>(hi >> 20 & 0x7ffu), nc = n > 4096 ? 4096 : n < -4096 ? -4096 : n;
  if(e != 0 && e != 0x7ff && e + nc >= 1 && e + nc <= 0x7fe)
    return __dmake(__dlo(x), hi + (static_cast<uint32_t>(nc) << 20));
  return __libm::scalbn(x, n);
}
inline double scalb(double x, double n) restrict(cpu, amp) {
  if(! __small_int(n))
    return __libm::scalb(x, n);
  return scalbn(x, static_cast<int>(n));
}

// a + b = s + *e exactly; __fast_two_sumf needs b zero or |a| >= |b| in exponent.
inline float __two_sumf(float a, float b, float* e) restrict(cpu, amp) {
  const float s = a + b, bb = s - a;
  *e = (a - (s - bb)) + (b - bb);
  return s;
}
inline float __fast_two_sumf(float a, float b, float* e) restrict(cpu, amp) {
  const float s = a + b;
  *e = b - (s - a);
  return s;
}

// By a mask, which keeps the split exact whatever the driver fuses.
inline float __hi12f(float x) restrict(cpu, amp) {
  return asfloat(asuint(x) & 0xfffff000u);
}

inline float __two_prodf(float a, float b, float* e) restrict(cpu, amp) {
  const float p = a * b, ah = __hi12f(a), al = a - ah, bh = __hi12f(b), bl = b - bh;
  *e = ((ah * bh - p) + ah * bl + al * bh) + al * bl;
  return p;
}
inline float __two_sqrf(float x, float* zl) restrict(cpu, amp) {
  const float z = x * x, a = __hi12f(x), b = x - a;
  *zl = ((a * a - z) + 2.0f * a * b) + b * b;
  return z;
}

// sin r = *s + *sl and cos r = *c + *cl for r = rh + rl, |rh| <= 0.786, rl below an ulp of rh; *s
// and *c are the rounded results. exact_square is for tan's quotient: sin and cos keep their
// largest error without it.
inline void __sincosf_kernel(float rh, float rl, float* s, float* sl, float* c, float* cl, bool exact_square = false) restrict(cpu, amp) {
  float zl = 0.0f;
  const float z = exact_square ? __two_sqrf(rh, &zl) : rh * rh;
  float ps = __madf(z, 0x1.6ccff8p-19f, -0x1.a00f76p-13f);
  ps = __madf(z, ps, 0x1.111108p-7f);
  ps = __madf(z, ps, -0x1.555556p-3f);
  float pc = __madf(z, 0x1.99e92ap-16f, -0x1.6c0c2cp-10f);
  pc = __madf(z, pc, 0x1.55554ap-5f);
  const float hz = 0.5f * z, w = 1.0f - hz;
  const float ss = __madf(rh * z, ps, rl * w);
  const float cs = (((1.0f - w) - hz) - 0.5f * zl) + __madf(z * z, pc, -rl * rh);
  *s = rh + ss;
  *sl = ss - (*s - rh);
  *c = w + cs;
  *cl = cs - (*c - w);
}
inline constexpr uint32_t __two_over_pi_bits[] = {0u, 0xa2f9836eu, 0x4e441529u, 0xfc2757d1u, 0xf534ddc0u, 0xdb629599u, 0x3c439041u, 0xfe5163abu, 0xdebbc561u};

// x = j pi/2 + rh + *rl for finite x, |rh| <= pi/4 (slightly over), *rl below an ulp of rh, j mod 4
// in *q. Below 0x1.92p12 (|j| < 2^12) pi/2 is split into four parts, the first three with at most
// 12 significant bits, so that j times each is exact.
inline float __rem_pio2f(float x, float* rl, int* q) restrict(cpu, amp) {
  const uint32_t ux = asuint(x);
  if((ux & 0x7fffffffu) < 0x45c90000u) {
    const float j = __rintf(x * 0x1.45f306p-1f);
    const float t = x - j * 0x1.922p+0f;
    float e1, e2;
    const float h = __two_sumf(t, j * 0x1.2aep-18f, &e1);
    const float rh = __fast_two_sumf(h, j * 0x1.deap-31f, &e2);
    *rl = (e1 + e2) - j * 0x1.184698p-44f;
    *q = static_cast<int>(j);
    return rh;
  }
  const uint32_t m = (ux & 0x007fffffu) | 0x00800000u;
  const int p = static_cast<int>(ux >> 23 & 0xffu) - 120; // E - 2 + 32: the bit offset in the table
  const int k = p >> 5, sh = p & 31;
  const uint32_t* t = __two_over_pi_bits + k;
  const uint32_t w0 = t[0] << sh | t[1] >> (31 - sh) >> 1;
  const uint32_t w1 = t[1] << sh | t[2] >> (31 - sh) >> 1;
  const uint32_t w2 = t[2] << sh | t[3] >> (31 - sh) >> 1;
  // m W = p2:p1:p0 (bits 95..0; the higher ones are multiples of 4).
  const uint32_t p0 = m * w2, p1 = __mulhi(m, w2) + m * w1;
  const uint32_t p2 = __mulhi(m, w1) + m * w0 + (p1 < m * w1 ? 1u : 0u);
  const uint32_t gh = p2 << 2 | p1 >> 30, gl = p1 << 2 | p0 >> 30;
  const int g = static_cast<int>(gh);
  const aoarashi::v0::double_float f = aoarashi::v0::low_level::exact_sum<2, float>(
      static_cast<float>(g >> 8) * 0x1p-24f,
      static_cast<float>(gh & 0xffu) * 0x1p-32f,
      static_cast<float>(gl >> 8) * 0x1p-56f,
      static_cast<float>(gl & 0xffu) * 0x1p-64f);
  aoarashi::v0::double_float pio2;
  pio2.v[0] = aoarashi::v0::low_level::pi_2_float[0];
  pio2.v[1] = aoarashi::v0::low_level::pi_2_float[1];
  const aoarashi::v0::double_float r = f * pio2;
  const float rh = r.v[0], l = r.v[1];
  const int j = static_cast<int>(p2 >> 30) + static_cast<int>(gh >> 31);
  const bool neg = ux >> 31;
  *rl = neg ? -l : l;
  *q = neg ? -j : j;
  return neg ? -rh : rh;
}
inline float __quadrantf(float s, float c, int q) restrict(cpu, amp) {
  const float v = q & 1 ? c : s;
  return asfloat(asuint(v) ^ (static_cast<uint32_t>(q) & 2u) << 30);
}

// (nh + nl) / (dh + dl) for dh + dl within an ulp of dh.
inline float __div_ff(float nh, float nl, float dh, float dl) restrict(cpu, amp) {
  const float r = __rcpf(dh), q = nh * r, p = q * dh;
  const float qa = __hi12f(q), qb = q - qa, da = __hi12f(dh), db = dh - da;
  const float pl = ((qa * da - p) + qa * db + qb * da) + qb * db;
  const float rho = (((nh - p) - pl) + nl) - q * dl;
  return __madf(rho, r, q);
}

inline float sinf(float x) restrict(cpu, amp) {
  // Below 2^-12, sin x rounds to x (and keeps the sign of zero).
  if((asuint(x) & 0x7fffffffu) < 0x39800000u)
    return x;
  if((asuint(x) & 0x7fffffffu) >= 0x7f800000u)
    return x - x;
  float rl, s, sl, c, cl;
  int q;
  const float rh = __rem_pio2f(x, &rl, &q);
  __sincosf_kernel(rh, rl, &s, &sl, &c, &cl);
  return __quadrantf(s, c, q);
}
inline float cosf(float x) restrict(cpu, amp) {
  if((asuint(x) & 0x7fffffffu) >= 0x7f800000u)
    return x - x;
  float rl, s, sl, c, cl;
  int q;
  const float rh = __rem_pio2f(x, &rl, &q);
  __sincosf_kernel(rh, rl, &s, &sl, &c, &cl);
  return __quadrantf(s, c, q + 1);
}
inline void sincosf(float x, float* sp, float* cp) restrict(cpu, amp) {
  if((asuint(x) & 0x7fffffffu) >= 0x7f800000u) {
    *sp = *cp = x - x;
    return;
  }
  float rl, s, sl, c, cl;
  int q;
  const float rh = __rem_pio2f(x, &rl, &q);
  __sincosf_kernel(rh, rl, &s, &sl, &c, &cl);
  *sp = (asuint(x) & 0x7fffffffu) < 0x39800000u ? x : __quadrantf(s, c, q);
  *cp = __quadrantf(s, c, q + 1);
}
inline float tanf(float x) restrict(cpu, amp) {
  if((asuint(x) & 0x7fffffffu) < 0x39800000u)
    return x;
  if((asuint(x) & 0x7fffffffu) >= 0x7f800000u)
    return x - x;
  float rl, s, sl, c, cl;
  int q;
  const float rh = __rem_pio2f(x, &rl, &q);
  __sincosf_kernel(rh, rl, &s, &sl, &c, &cl, true);
  const bool odd = q & 1;
  return __div_ff(odd ? -c : s, odd ? -cl : sl, odd ? s : c, odd ? sl : cl);
}

// pi x for |x| < 2^-24, where sin(pi x) and tan(pi x) round to it. Scaled by 2^64, so that the
// parts of Dekker's product are not flushed. The sign of zero is lost.
inline float __pi_tinyf(float x) restrict(cpu, amp) {
  const float xs = __up64f(x);
  float e;
  const float p = __two_prodf(0x1.921fb6p+1f, xs, &e);
  return __scaledownf(p + __madf(-0x1.777a5cp-24f, xs, e), -64);
}
// sin(pi r) = *s + *sl and cos(pi r) = *c + *cl for |r| <= 1/4, r exact (not pi r); *s and *c are
// the rounded results. Fewer operations than pi r as a float-float into __sincosf_kernel. pi_hi
// (0x1.922p+1) and c (-0x1.3bep+2) have 12 significant bits, so that their products with 12-bit
// halves are exact.
inline void __sincospif_r(float r, float* s, float* sl, float* c, float* cl) restrict(cpu, amp) {
  const float ra = __hi12f(r), rb = r - ra, z = r * r;
  float p = __madf(z, -0x1.2db5cep-1f, 0x1.465facp+1f);
  p = __madf(z, p, -0x1.4abbbep+2f);
  const float a = ra * 0x1.922p+1f, t = __madf(r * z, p, __madf(rb, 0x1.922p+1f, r * -0x1.2aeef4p-17f));
  float q = __madf(z, 0x1.d9e888p-3f, -0x1.55c62p+0f);
  q = __madf(z, q, 0x1.03c1dep+2f);
  q = __madf(z, q, 0x1.86709p-11f);
  const float za = __hi12f(z), zb = z - za, u = za * -0x1.3bep+2f, w = 1.0f + u;
  const float v = (u - (w - 1.0f)) + __madf(zb, -0x1.3bep+2f, z * q);
  *s = a + t;
  *sl = t - (*s - a);
  *c = w + v;
  *cl = v - (*c - w);
}
// x = n/2 + r exactly for finite x, |r| <= 1/4, n mod 4 in *q. From 2^24 on, x is an even integer:
// n mod 4 = 0 and r = 0 (with the sign of x).
inline float __rem_halff(float x, int* q) restrict(cpu, amp) {
  const float xr = (asuint(x) & 0x7fffffffu) < 0x4b800000u ? x : x * 0.0f;
  const float n = __rintf(xr + xr);
  *q = __ftoi(n) & 3;
  return xr - 0.5f * n;
}
inline float __sinpif_q(float x, int k) restrict(cpu, amp) {
  int q;
  const float r = __rem_halff(x, &q);
  float s, sl, c, cl;
  __sincospif_r(r, &s, &sl, &c, &cl);
  return __quadrantf(s, c, q + k);
}
// Zeros as C23 and nanoha_libm_extra.h: sinpi(n) = +-0 with the sign of x, cospi(n + 1/2) = +0. No
// test for inf and NaN: they give NaN through the general path (r is NaN).
inline float sinpif(float x) restrict(cpu, amp) {
  float y;
  if((asuint(x) & 0x7fffffffu) < 0x33800000u) {
    y = asfloat(asuint(__pi_tinyf(x)) | (asuint(x) & 0x80000000u));
  }
  else {
    const float v = __sinpif_q(x, 0);
    y = v == 0.0f ? asfloat(asuint(x) & 0x80000000u) : v;
  }
  return y;
}
inline float cospif(float x) restrict(cpu, amp) {
  const float y = __sinpif_q(x, 1);
  return y == 0.0f ? 0.0f : y;
}
// tanpi(n) = +0 for positive even and negative odd n (-0 otherwise), tanpi(n + 1/2) = +inf for
// even n (-inf for odd n): r = 0, where the quotient is replaced.
inline float tanpif(float x) restrict(cpu, amp) {
  float y;
  if((asuint(x) & 0x7fffffffu) < 0x33800000u) {
    y = asfloat(asuint(__pi_tinyf(x)) | (asuint(x) & 0x80000000u));
  }
  else {
    int q;
    const float r = __rem_halff(x, &q);
    float s, sl, c, cl;
    __sincospif_r(r, &s, &sl, &c, &cl);
    const bool odd = q & 1;
    const float v = __div_ff(odd ? -c : s, odd ? -cl : sl, odd ? s : c, odd ? sl : cl);
    const float pole = q == 1 ? __builtin_inff() : -__builtin_inff();
    const float zero = asfloat((asuint(x) ^ static_cast<uint32_t>(q) << 30) & 0x80000000u);
    const float exact = odd ? pole : zero;
    y = r == 0.0f ? exact : v;
  }
  return y;
}

// The first part of pi/2 has 33 significant bits, so that k times it is exact for |k| <= 2^19.
// Zeros and subnormals take the float functions: ftod need not keep them.
inline bool __trigf_e_near(float x) restrict(cpu, amp) {
  return (asuint(x) & 0x7fffffffu) - 0x00800000u < 0x49490fdbu - 0x00800000u;
}
inline double __rem_pio2f_e(float x, int k0, int* q) restrict(cpu, amp) {
  const double xd = x, t = xd * 0x1.45f306dc9c883p-1 + 0x1.8p52, k = t - 0x1.8p52;
  *q = static_cast<int>(__dlo(t)) + k0;
  return (xd - k * 0x1.921fb544p+0) - k * 0x1.0b4611a626331p-34;
}
inline double __sin_polyf_e(double r, double z) restrict(cpu, amp) {
  double p = z * 0x1.6cd1f123b6841p-19 - 0x1.a00f7f22507b8p-13;
  p = z * p + 0x1.1111086a596fcp-7;
  p = z * p - 0x1.5555554c71c66p-3;
  return r * (z * p + 1.0);
}
inline double __cos_polyf_e(double z) restrict(cpu, amp) {
  double p = z * 0x1.99169d9e181b1p-16 - 0x1.6c07f1600f845p-10;
  p = z * p + 0x1.55553c7882175p-5;
  p = z * p - 0x1.ffffffcb82a76p-2;
  return z * p + 1.0;
}
inline double __sin_or_cosf_e(double r, bool odd) restrict(cpu, amp) {
  const double z = r * r;
  double p = z * (odd ? 0x1.99169d9e181b1p-16 : 0x1.6cd1f123b6841p-19) + (odd ? -0x1.6c07f1600f845p-10 : -0x1.a00f7f22507b8p-13);
  p = z * p + (odd ? 0x1.55553c7882175p-5 : 0x1.1111086a596fcp-7);
  p = z * p + (odd ? -0x1.ffffffcb82a76p-2 : -0x1.5555554c71c66p-3);
  return (odd ? 1.0 : r) * (z * p + 1.0);
}
inline float __quadrant_signf_e(double v, int q) restrict(cpu, amp) {
  return asfloat(asuint(static_cast<float>(v)) ^ (static_cast<uint32_t>(q) & 2u) << 30);
}
inline float __sinf_e(float x) restrict(cpu, amp) {
  if(! __trigf_e_near(x))
    return sinf(x);
  int q;
  const double r = __rem_pio2f_e(x, 0, &q);
  return __quadrant_signf_e(__sin_or_cosf_e(r, q & 1), q);
}
inline float __cosf_e(float x) restrict(cpu, amp) {
  if(! __trigf_e_near(x))
    return cosf(x);
  int q;
  const double r = __rem_pio2f_e(x, 1, &q);
  return __quadrant_signf_e(__sin_or_cosf_e(r, q & 1), q);
}
// The results are rounded to float before the quadrant chooses between them: a choice of doubles is
// slower on WARP.
inline void __sincosf_e(float x, float* sp, float* cp) restrict(cpu, amp) {
  if(! __trigf_e_near(x)) {
    sincosf(x, sp, cp);
    return;
  }
  int q;
  const double r = __rem_pio2f_e(x, 0, &q), z = r * r, s = __sin_polyf_e(r, z), c = __cos_polyf_e(z);
  const bool odd = q & 1;
  const float sf = static_cast<float>(s), cf = static_cast<float>(c);
  *sp = asfloat(asuint(odd ? cf : sf) ^ (static_cast<uint32_t>(q) & 2u) << 30);
  *cp = asfloat(asuint(odd ? sf : cf) ^ (static_cast<uint32_t>(q + 1) & 2u) << 30);
}
inline float __tanf_e(float x) restrict(cpu, amp) {
  if(! __trigf_e_near(x))
    return tanf(x);
  int q;
  const double r = __rem_pio2f_e(x, 0, &q), z = r * r, s = __sin_polyf_e(r, z), c = __cos_polyf_e(z);
  const bool odd = q & 1;
  const double n = odd ? -c : s, d = odd ? s : c, y = __rcpf(static_cast<float>(d));
  return static_cast<float>(n * (y * (2.0 - d * y)));
}

// 2^k y for -154 <= k <= 130 and normal y, 2^-49 <= |y| < 2^62 (a NaN y needs k = 0). Not two
// products of powers of two: a driver may multiply the two factors first although the products
// are precise, and 2^64 2^64 overflows where y < 1 keeps 2^128 y in range.
inline float __scalef(float y, int k) restrict(cpu, amp) {
  const int k1 = k >> 1;
  return asfloat(asuint(y) + (static_cast<uint32_t>(k1) << 23)) * asfloat(static_cast<uint32_t>(k - k1 + 127) << 23);
}
// __scalef for |y| < 2, with subnormal results rounded once.
inline float __scalef_sub(float y, int k) restrict(cpu, amp) {
  return k < -125 ? __tinyf(y, k) : __scalef(y, k);
}
// e^(rh + rl) = hi + *lo for |rh| <= 0.3467, rl below an ulp of rh.
inline float __expf_kernel(float rh, float rl, float* lo) restrict(cpu, amp) {
  float p = __madf(rh, 0x1.6a2462p-10f, 0x1.123a0ep-7f);
  p = __madf(rh, p, 0x1.5558f2p-5f);
  p = __madf(rh, p, 0x1.555492p-3f);
  p = __madf(rh, p, 0x1.fffffcp-2f);
  const float hi = 1.0f + rh;
  *lo = ((1.0f - hi) + rh) + __madf(rh * rh, p, __madf(rl, rh, rl));
  return hi;
}
// e^(ah + al) = (hi + *lo) 2^*k, hi in [0.7, 1.42], lo below its ulp. ln 2 = L1 + L2, L1 with 15
// significant bits, so that k L1 is exact for |k| <= 2^9; the caller makes ah - k L1 exact.
inline float __exp_ff2(float ah, float al, float* lo, int* k) restrict(cpu, amp) {
  const float kf = __rintf(ah * 0x1.715476p+0f);
  float rl, l;
  const float rh = __two_sumf(ah - kf * 0x1.62e4p-1f, __madf(-kf, 0x1.7f7d1cp-20f, al), &rl);
  *k = __ftoi(kf);
  const float h = __expf_kernel(rh, rl, &l);
  return __fast_two_sumf(h, l, lo);
}
inline float __exp_ff(float ah, float al, bool sub = false) restrict(cpu, amp) {
  const float k = __rintf(ah * 0x1.715476p+0f);
  float rl;
  const float rh = __two_sumf(ah - k * 0x1.62e4p-1f, __madf(-k, 0x1.7f7d1cp-20f, al), &rl);
  float l;
  const float h = __expf_kernel(rh, rl, &l);
  return sub ? __scalef_sub(h + l, __ftoi(k)) : __scalef(h + l, __ftoi(k));
}
// The clamps keep k in range (e^89 and 2^129 overflow, e^-104 and 2^-151 round to zero); NaN
// passes through them.
inline float expf(float x) restrict(cpu, amp) {
  return __exp_ff(x > 89.0f ? 89.0f : x < -104.0f ? -104.0f : x, 0.0f, true);
}
inline float exp10f(float x) restrict(cpu, amp) {
  const float xc = x > 39.0f ? 39.0f : x < -46.0f ? -46.0f : x;
  float pl;
  const float ph = __two_prodf(xc, 0x1.26bb1cp+1f, &pl);
  return __exp_ff(ph, __madf(xc, -0x1.12aabap-25f, pl), true);
}
inline float exp2f(float x) restrict(cpu, amp) {
  const float xc = x > 129.0f ? 129.0f : x < -151.0f ? -151.0f : x;
  const float k = __rintf(xc), f = xc - k;
  float e;
  const float rh = __two_prodf(f, 0x1.62e43p-1f, &e);
  float rl, l;
  const float h = __fast_two_sumf(rh, __madf(f, -0x1.05c61p-29f, e), &rl);
  const float y = __expf_kernel(h, rl, &l);
  return __scalef_sub(y + l, __ftoi(k));
}

// log(1 + f) - f = *th + *tl for f in [sqrt(1/2) - 1, sqrt(2) - 1].
inline void __log1pf_tail(float f, float* th, float* tl) restrict(cpu, amp) {
  float p = __madf(f, -0x1.38b674p-4f, 0x1.055c1p-3f);
  p = __madf(f, p, -0x1.0d8564p-3f);
  p = __madf(f, p, 0x1.22da0ap-3f);
  p = __madf(f, p, -0x1.54724p-3f);
  p = __madf(f, p, 0x1.99a008p-3f);
  p = __madf(f, p, -0x1.000228p-2f);
  p = __madf(f, p, 0x1.555554p-2f);
  float zl;
  const float z = __two_sqrf(f, &zl);
  *th = __madf(z * f, p, -0.5f * z);
  *tl = -0.5f * zl;
}
// From the bits: a comparison of x would read a subnormal as zero.
inline float __logf_special(float x) restrict(cpu, amp) {
  const uint32_t u = asuint(x);
  return (u & 0x7fffffffu) > 0x7f800000u || u == 0x7f800000u ? x : u > 0x80000000u ? __builtin_nanf("") : -__builtin_inff();
}
// x = 2^*e (1 + f), 1 + f in [sqrt(1/2), sqrt(2)), for positive finite x, subnormals included.
// 0x3f3504f3 is sqrt(1/2).
inline float __logf_reduce(float x, int* e) restrict(cpu, amp) {
  const uint32_t u = asuint(x);
  const bool sub = u < 0x00800000u;
  const uint32_t t = (sub ? asuint(static_cast<float>(u)) : u) - 0x3f3504f3u;
  *e = (static_cast<int>(t) >> 23) - (sub ? 149 : 0);
  return asfloat((t & 0x007fffffu) + 0x3f3504f3u) - 1.0f;
}
inline bool __positive_finitef(float x) restrict(cpu, amp) {
  return asuint(x) - 1u < 0x7f7fffffu;
}
inline float logf(float x) restrict(cpu, amp) {
  if(! __positive_finitef(x))
    return __logf_special(x);
  int e;
  const float f = __logf_reduce(x, &e), k = static_cast<float>(e);
  float lo, th, tl;
  const float hi = __fast_two_sumf(k * 0x1.62e4p-1f, f, &lo);
  __log1pf_tail(f, &th, &tl);
  return hi + (lo + __madf(k, 0x1.7f7d1cp-20f, th + tl));
}
inline float log2f(float x) restrict(cpu, amp) {
  if(! __positive_finitef(x))
    return __logf_special(x);
  int e;
  const float f = __logf_reduce(x, &e);
  float th, tl, ll, pe, lo;
  __log1pf_tail(f, &th, &tl);
  const float lh = __fast_two_sumf(f, th, &ll);
  const float p = __two_prodf(lh, 0x1.715476p+0f, &pe);
  const float hi = __fast_two_sumf(static_cast<float>(e), p, &lo);
  return hi + (lo + (pe + __madf(lh, 0x1.4ae0cp-26f, (ll + tl) * 0x1.715476p+0f)));
}
inline float log10f(float x) restrict(cpu, amp) {
  const uint32_t u = asuint(x), a = u & 0x7fffffffu;
  const bool sub = a - 1u < 0x007fffffu;
  const float l = __libm::log10f(sub ? asfloat(asuint(static_cast<float>(a)) | (u & 0x80000000u)) : x);
  float e;
  const float h = __fast_two_sumf(-0x1.66d3e8p+5f, l, &e);
  return sub ? h + (e + 0x1.0997p-21f) : l;
}

// log2(x) = hi + *tl for positive finite x.
inline float __log2f_ext(float x, float* tl) restrict(cpu, amp) {
  int e;
  const float f = __logf_reduce(x, &e);
  float dl, qe, ll, pe, lo;
  const float dh = __two_sumf(2.0f, f, &dl), r = __rcpf(dh);
  const float qh0 = f * r, q = __two_prodf(qh0, dh, &qe);
  const float sl0 = (((f - q) - qe) - qh0 * dl) * r, sh = qh0 + sl0, sl = (qh0 - sh) + sl0;
  const float z = sh * sh;
  float p = __madf(z, 0x1.e2f52ep-3f, 0x1.2438e2p-2f);
  p = __madf(z, p, 0x1.999a7ap-2f);
  p = __madf(z, p, 0x1.555554p-1f);
  const float lh = __fast_two_sumf(2.0f * sh, __madf(sh * z, p, 2.0f * sl), &ll);
  const float m = __two_prodf(lh, 0x1.715476p+0f, &pe);
  const float hi = __fast_two_sumf(static_cast<float>(e), m, &lo);
  *tl = lo + (pe + __madf(lh, 0x1.4ae0cp-26f, ll * 0x1.715476p+0f));
  return hi;
}
inline float __powf_special(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ax = ux & 0x7fffffffu, ay = asuint(y) & 0x7fffffffu;
  const bool odd = (ay < 0x4b800000u) & (__rintf(y) == y) & ((static_cast<int>(ay < 0x4b800000u ? y : 0.0f) & 1) != 0);
  const uint32_t sign = ((ux >> 31 != 0u) & odd) ? 0x80000000u : 0u;
  const bool up = asuint(y) >> 31 == 0u;
  const float zero_x = asfloat((up ? 0u : 0x7f800000u) | sign), inf_x = asfloat((up ? 0x7f800000u : 0u) | sign);
  const float inf_y = ax == 0x3f800000u ? 1.0f : (ax < 0x3f800000u) == up ? 0.0f : __builtin_inff();
  const float r = ax > 0x7f800000u || ay > 0x7f800000u ? x + y : ax == 0u ? zero_x : ax == 0x7f800000u ? inf_x : ay == 0x7f800000u ? inf_y : __builtin_nanf("");
  int ey;
  __sig_exp(ay, &ey);
  return ey < -149 || ux == 0x3f800000u ? 1.0f : r;
}
inline float powf(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ay = asuint(y) & 0x7fffffffu;
  const uint32_t ax = ux & 0x7fffffffu;
  bool neg = false;
  if((ax - 1u >= 0x7f7fffffu) | (ay >= 0x7f800000u) | ((ux >> 31 != 0u) & ((__rintf(y) != y) | (ay - 1u < 0x007fffffu))))
    return __powf_special(x, y);
  if(ux >> 31) // an integer y: odd below 2^24 if its lowest bit is set
    neg = ay < 0x4b800000u && (static_cast<int>(y) & 1);
  float tl, ee, re, rl;
  const float th = __log2f_ext(asfloat(ax), &tl);
  float eh = __two_prodf(y, th, &ee), el = __madf(y, tl, ee);
  if(! (eh <= 129.0f && eh >= -151.0f)) // overflow or underflow: the low part no longer matters
    eh = eh > 0.0f ? 129.0f : -151.0f, el = 0.0f;
  const float k = __rintf(eh), f = eh - k;
  const float rh0 = __two_prodf(f, 0x1.62e43p-1f, &re);
  const float rh = __fast_two_sumf(rh0, __madf(f, -0x1.05c61p-29f, __madf(el, 0x1.62e43p-1f, re)), &rl);
  float lo;
  const float h = __expf_kernel(rh, rl, &lo);
  const float v = __scalef_sub(h + lo, __ftoi(k));
  return neg ? -v : v;
}

// The clamp keeps k in range (cosh and sinh overflow from 89.4 on); NaN passes.
inline aoarashi::v0::double_float __exp_df(float a, int* k) restrict(cpu, amp) {
  float l;
  const float h = __exp_ff2(a > 90.0f ? 90.0f : a, 0.0f, &l, k);
  aoarashi::v0::double_float e;
  e.v[0] = h;
  e.v[1] = l;
  return e;
}
// e^a = E 2^k (E returned) and *en = e^-a 2^-k, both float-floats; *en is exact for a <= 20 only.
inline aoarashi::v0::double_float __exp_pm(float a, int* k, aoarashi::v0::double_float* en) restrict(cpu, amp) {
  const aoarashi::v0::double_float e = __exp_df(a, k);
  int kn;
  float ln;
  const float hn = __exp_ff2(-(a > 90.0f ? 90.0f : a), 0.0f, &ln, &kn);
  const float sc = asfloat(static_cast<uint32_t>(kn - *k + 127) << 23);
  en->v[0] = hn * sc;
  en->v[1] = ln * sc;
  return e;
}
// Above 20, e^-|x| no longer shows. Not E + 1 / (4 E) with E = e^|x| / 2: the float-float division
// costs more than the second exponential.
inline float coshf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  int k;
  aoarashi::v0::double_float en;
  const aoarashi::v0::double_float e = __exp_pm(a, &k, &en);
  const float mid = aoarashi::v0::low_level::sum((e + en).v) * asfloat(static_cast<uint32_t>(k + 126) << 23);
  return a > 20.0f ? __scalef(aoarashi::v0::low_level::sum(e.v), k - 1) : mid;
}
// Not (m + m / (m + 1)) / 2 with m = e^|x| - 1: the float-float division costs more than the second
// exponential.
inline float sinhf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  int k;
  aoarashi::v0::double_float en;
  const aoarashi::v0::double_float h = __exp_pm(a, &k, &en);
  const float mid = aoarashi::v0::low_level::sum((h - en).v) * asfloat(static_cast<uint32_t>(k + 126) << 23);
  const float z = a * a;
  float p = __madf(z, 0x1.71de3ap-19f, 0x1.a01a02p-13f);
  p = __madf(z, p, 0x1.111112p-7f);
  p = __madf(z, p, 0x1.555556p-3f);
  const float series = __madf(a * z, p, a);
  const float s = a > 20.0f ? __scalef(aoarashi::v0::low_level::sum(h.v), k - 1) : a < 0.5f ? series : mid;
  return a < 0x1p-12f ? x : asfloat(asuint(s) | (asuint(x) & 0x80000000u));
}
// In double: musl's coshf and the float sinhf are slower on WARP. |x| is clamped to 90, where both
// overflow float; NaN passes.
inline double __coshsinh_e(float x, bool sinh) restrict(cpu, amp) {
  const float af = __builtin_fabsf(x);
  const double a = af > 90.0f ? 90.0 : static_cast<double>(af);
  const double t = a * 0x1.71547652b82fep+0 + 0x1.8p52, kd = t - 0x1.8p52;
  const int k = static_cast<int>(__dlo(t));
  const double r = a - kd * 0x1.62e42fefa39efp-1, z = r * r;
  double e = z * 0x1.27e4fb7789f5cp-22 + 0x1.a01a01a01a01ap-16;
  e = z * e + 0x1.6c16c16c16c17p-10;
  e = z * e + 0x1.5555555555555p-5;
  e = z * e + 0.5;
  e = z * e + 1.0;
  double o = z * 0x1.ae64567f544e4p-26 + 0x1.71de3a556c734p-19;
  o = z * o + 0x1.a01a01a01a01ap-13;
  o = z * o + 0x1.1111111111111p-7;
  o = z * o + 0x1.5555555555555p-3;
  o = z * o + 1.0;
  const double ro = r * o;
  const double up = (e + ro) * __dmake(0u, static_cast<uint32_t>(k + 1022) << 20);
  const double down = (e - ro) * __dmake(0u, static_cast<uint32_t>(1022 - k) << 20);
  return sinh ? (k == 0 ? ro : up - down) : up + down;
}
inline float __coshf_e(float x) restrict(cpu, amp) {
  return static_cast<float>(__coshsinh_e(x, false));
}
// x itself below the normal range (ftod need not keep a subnormal x).
inline float __sinhf_e(float x) restrict(cpu, amp) {
  const float s = asfloat(asuint(static_cast<float>(__coshsinh_e(x, true))) | (asuint(x) & 0x80000000u));
  return (asuint(x) & 0x7fffffffu) < 0x00800000u ? x : s;
}

inline float tanhf(float x) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ua = ux & 0x7fffffffu;
  const float a = ua < 0x41180000u ? asfloat(ua) : 9.5f;
  float el;
  int k;
  const float eh = __exp_ff2(-2.0f * a, 0.0f, &el, &k);
  const float sc = asfloat(static_cast<uint32_t>(k + 127) << 23), e = eh * sc, l = el * sc;
  float nl, dl;
  const float nh = __fast_two_sumf(1.0f, -e, &nl), dh = __fast_two_sumf(1.0f, e, &dl);
  const float t = ua < 0x39800000u ? asfloat(ua) : __div_ff(nh, nl - l, dh, dl + l);
  return ua > 0x7f800000u ? x + x : asfloat(asuint(t) | (ux & 0x80000000u));
}

inline float asinhf(float x) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), a32 = ux & 0x7fffffffu;
  const float a = asfloat(a32);
  float y;
  if(a32 >= 0x45800000u) // |x| >= 2^12, inf, NaN
    y = logf(a) + 0.693147180559945309417232121458176568f;
  else if(a32 >= 0x40000000u) // |x| >= 2
    y = logf(2.0f * a + __divf(1.0f, __sqrtf(__madf(a, a, 1.0f)) + a));
  else if(a32 >= 0x39800000u) // |x| >= 2^-12
    y = __libm::log1pf(a + __divf(a * a, __sqrtf(__madf(a, a, 1.0f)) + 1.0f));
  else
    return x;
  return asfloat(asuint(y) | (ux & 0x80000000u));
}
inline float acoshf(float x) restrict(cpu, amp) {
  const uint32_t ux = asuint(x);
  if(ux < 0x3f800000u || ux > 0x7f800000u) // x < 1 (negative included), NaN
    return x != x ? x : __builtin_nanf("");
  if(ux < 0x40000000u) { // x < 2
    const float t = x - 1.0f;
    return __libm::log1pf(t + __sqrtf(__madf(t, t, 2.0f * t)));
  }
  if(ux < 0x45800000u) // x < 2^12
    return logf(2.0f * x - __divf(1.0f, x + __sqrtf(__madf(x, x, -1.0f))));
  return logf(x) + 0.693147180559945309417232121458176568f;
}

// log x = hi + *lo for positive finite x.
inline float __logf_ff(float x, float* lo) restrict(cpu, amp) {
  float tl, pe;
  const float th = __log2f_ext(x, &tl), h = __two_prodf(th, 0x1.62e43p-1f, &pe);
  *lo = __madf(th, -0x1.05c61p-29f, __madf(tl, 0x1.62e43p-1f, pe));
  return h;
}

// The intervals only give r0, m, c and g of r0 + m (log(g) + c), and one log follows: threads of a
// wave whose arguments fall in different intervals take one log, not one per interval. For negative
// x both terms are float-floats: they cancel near the poles, where logs rounded to float are not
// accurate enough.
inline float __lgammaf_r(float x, int* signgamp) restrict(cpu, amp) {
  namespace __l = __libm::_lgammaf_r;
  const uint32_t u = asuint(x), ix = u & 0x7fffffffu;
  const int sign = u >> 31;
  *signgamp = 1;
  if(ix - 1u >= 0x7f7fffffu) { // +-0 (+inf, the sign of -0 negative), inf, NaN
    *signgamp = u == 0x80000000u ? -1 : 1;
    return ix >= 0x7f800000u ? x * x : __builtin_inff();
  }
  float nadj = 0.0f, nadj_lo = 0.0f;
  if(sign) {
    x = -x;
    if(ix < 0x35000000u) {
      *signgamp = -1;
    }
    else {
      float t = sinpif(x);
      if(t == 0.0f)
        return __builtin_inff();
      if(t > 0.0f)
        *signgamp = -1;
      else
        t = -t;
      float pl, ql, ne;
      const float ph = __two_prodf(t, x, &pl), qh = __logf_ff(ph, &ql);
      nadj = __two_sumf(0x1.250d04p+0f, -qh, &ne);
      nadj_lo = ne + (0x1.1cf438p-25f - ql - pl * __rcpf(ph));
    }
  }
  float r0 = 0.0f, m = 0.0f, c = 0.0f, g = 1.0f, y, z, p, p1, p2, p3, q, w;
  int i;
  if(ix < 0x35000000u) { // |x| < 2^-21: -log|x|
    m = -1.0f, g = x;
  }
  else if(ix == 0x3f800000u || ix == 0x40000000u) { // 1 and 2
  }
  else if(ix < 0x40000000u) { // x < 2
    if(ix <= 0x3f666666u) {
      m = -1.0f, g = x;
      if(ix >= 0x3f3b4a20u)
        y = 1.0f - x, i = 0;
      else if(ix >= 0x3e6d3308u)
        y = x - (__l::tc - 1.0f), i = 1;
      else
        y = x, i = 2;
    }
    else {
      if(ix >= 0x3fdda618u) // [1.7316, 2]
        y = 2.0f - x, i = 0;
      else if(ix >= 0x3f9da620u) // [1.23, 1.73]
        y = x - __l::tc, i = 1;
      else
        y = x - 1.0f, i = 2;
    }
    if(i == 0) {
      z = y * y;
      p1 = __l::a0 + z * (__l::a2 + z * (__l::a4 + z * (__l::a6 + z * (__l::a8 + z * __l::a10))));
      p2 = z * (__l::a1 + z * (__l::a3 + z * (__l::a5 + z * (__l::a7 + z * (__l::a9 + z * __l::a11)))));
      p = y * p1 + p2;
      r0 = p - 0.5f * y;
    }
    else if(i == 1) {
      z = y * y;
      w = z * y;
      p1 = __l::t0 + w * (__l::t3 + w * (__l::t6 + w * (__l::t9 + w * __l::t12)));
      p2 = __l::t1 + w * (__l::t4 + w * (__l::t7 + w * (__l::t10 + w * __l::t13)));
      p3 = __l::t2 + w * (__l::t5 + w * (__l::t8 + w * (__l::t11 + w * __l::t14)));
      p = z * p1 - (__l::tt - w * (p2 + y * p3));
      r0 = __l::tf + p;
    }
    else {
      p1 = y * (__l::u0 + y * (__l::u1 + y * (__l::u2 + y * (__l::u3 + y * (__l::u4 + y * __l::u5)))));
      p2 = 1.0f + y * (__l::v1 + y * (__l::v2 + y * (__l::v3 + y * (__l::v4 + y * __l::v5))));
      r0 = -0.5f * y + p1 / p2;
    }
  }
  else if(ix < 0x41000000u) { // x < 8
    i = static_cast<int>(x);
    y = x - static_cast<float>(i);
    p = y * (__l::s0 + y * (__l::s1 + y * (__l::s2 + y * (__l::s3 + y * (__l::s4 + y * (__l::s5 + y * __l::s6))))));
    q = 1.0f + y * (__l::r1 + y * (__l::r2 + y * (__l::r3 + y * (__l::r4 + y * (__l::r5 + y * __l::r6)))));
    r0 = 0.5f * y + p / q;
    z = 1.0f;
    z *= i >= 7 ? y + 6.0f : 1.0f;
    z *= i >= 6 ? y + 5.0f : 1.0f;
    z *= i >= 5 ? y + 4.0f : 1.0f;
    z *= i >= 4 ? y + 3.0f : 1.0f;
    z *= i >= 3 ? y + 2.0f : 1.0f;
    m = 1.0f, g = z;
  }
  else if(ix < 0x5c800000u) { // 8 <= x < 2^58: (x - 1/2)(log x - 1) + w
    z = 1.0f / x;
    y = z * z;
    r0 = __l::w0 + z * (__l::w1 + y * (__l::w2 + y * (__l::w3 + y * (__l::w4 + y * (__l::w5 + y * __l::w6)))));
    m = x - 0.5f, c = -1.0f, g = x;
  }
  else { // 2^58 <= x
    m = x, c = -1.0f, g = x;
  }
  float ll, ae, me, re, de;
  const float lh = __logf_ff(g, &ll), ah = __two_sumf(lh, c, &ae);
  const float mh = __two_prodf(m, ah, &me), rh = __two_sumf(r0, mh, &re), rl = re + __madf(m, ae + ll, me);
  const bool refl = sign && ix >= 0x35000000u;
  const float dh = __two_sumf(refl ? nadj : rh, refl ? -rh : 0.0f, &de);
  const float v = dh + (de + (refl ? nadj_lo - rl : rl));
  return (asuint(rh) & 0x7fffffffu) == 0x7f800000u ? (refl ? -rh : rh) : v; // overflow (lgamma of 2^121 and up)
}

// Gamma(x) = (yh + *yl) 2^*k for 10 <= x <= 43.
inline float __tgammaf_big(float x, float* yl, int* k) restrict(cpu, amp) {
  float l2l, ae, be, el, re, rl;
  const float l2h = __log2f_ext(x, &l2l), xm = x - 0.5f;
  const float ah = __two_prodf(xm, l2h, &ae), al = __madf(xm, l2l, ae);
  const float bh = __two_prodf(x, 0x1.715476p+0f, &be), bl = __madf(x, 0x1.4ae0cp-26f, be);
  const float t = __rcpf(x), z = t * t;
  float c = __madf(z, -0x1.c23b14p-11f, 0x1.2c2762p-10f);
  c = __madf(z, c, -0x1.06a276p-8f);
  c = __madf(z, c, 0x1.ec709ep-4f) * t;
  const float eh0 = __two_sumf(ah, -bh, &el);
  const float eh = __two_sumf(eh0, 0x1.53643ap+0f, &re);
  const float elt = ((el + re) + ((al - bl) + -0x1.6ce442p-26f)) + c;
  const float kf = __rintf(eh), f = eh - kf;
  float pe;
  const float rh0 = __two_prodf(f, 0x1.62e43p-1f, &pe);
  const float rh = __fast_two_sumf(rh0, __madf(f, -0x1.05c61p-29f, __madf(elt, 0x1.62e43p-1f, pe)), &rl);
  float lo;
  const float h = __expf_kernel(rh, rl, &lo);
  *k = static_cast<int>(kf);
  return __fast_two_sumf(h, lo, yl);
}
// Gamma(x) = (yh + *yl) 2^*k for 0 < x <= 43.
inline float __tgammaf_pos(float x, float* yl, int* k) restrict(cpu, amp) {
  if(! (x < 10.0f))
    return __tgammaf_big(x, yl, k);
  const int n = static_cast<int>(10.0f - x) + 1;
  float ph = x, pl = 0.0f;
  for(int i = 1; i < n; ++i) {
    float fl, me;
    const float fh = __two_sumf(x, static_cast<float>(i), &fl);
    const float m = __two_prodf(ph, fh, &me);
    pl = __madf(ph, fl, __madf(pl, fh, me));
    ph = m;
  }
  float sl, gl;
  const float sv = __two_sumf(x, static_cast<float>(n), &sl);
  const float gh = __tgammaf_big(sv, &gl, k);
  const float psi = __madf(-0.5f, __rcpf(sv), logf(sv));
  const float q = __div_ff(gh, __madf(gh * psi, sl, gl), ph, pl);
  *yl = 0.0f;
  return q;
}
inline float tgammaf(float x) restrict(cpu, amp) {
  const uint32_t ux = asuint(x), ax = ux & 0x7fffffffu;
  if(ax - 1u >= 0x7f7fffffu) // +-0, NaN, inf: Gamma(+-0) = +-inf, Gamma(inf) = inf, Gamma(-inf) = NaN
    return ux == 0xff800000u ? __builtin_nanf("") : ax >= 0x7f800000u ? x + x : asfloat(0x7f800000u | (ux & 0x80000000u));
  if(ax < 0x30800000u) // |x| < 2^-30: 1/x - Euler's gamma rounds to 1/x (and the products below
    return __div_ff(1.0f, 0.0f, __up64f(x), 0.0f) * 0x1p64f; // would lose their low parts to flushing)
  if(! (ux >> 31)) {
    if(x > 35.05f)
      return __builtin_inff();
    float yl;
    int k;
    const float yh = __tgammaf_pos(x, &yl, &k);
    return __scalef(yh + yl, k);
  }
  const float a = -x;
  const float sp = sinpif(x);
  if(sp == 0.0f)
    return __builtin_nanf("");
  if(a > 42.5f) // below the float range: a zero with the sign of 1/(x sin(pi x))
    return asfloat((asuint(sp) ^ 0x80000000u ^ (ux & 0x80000000u)) & 0x80000000u);
  float yl, de, dl;
  int k;
  const float yh = __tgammaf_pos(a, &yl, &k); // as y 2^k, which does not overflow above 35.04
  // x Gamma(-x) first: with sin(pi x) first, tiny x would flush the product.
  const float d0 = __two_prodf(x, yh, &de);
  const float dh = __two_prodf(d0, sp, &dl);
  const float q = __div_ff(0x1.921fb6p+1f, -0x1.777a5cp-24f, -dh, -__madf(de, sp, __madf(x * yl, sp, dl)));
  return static_cast<int>(asuint(q) >> 23 & 0xffu) - k >= 2 ? __scalef(q, -k) : __tinyf(q, -k);
}

// The clamps keep 2^k in range (beyond them the result is -1 or overflows); NaN passes them.
inline float __expm1f_e(float x) restrict(cpu, amp) {
  const double d = x < -30.0f ? -30.0 : x > 100.0f ? 100.0 : static_cast<double>(x);
  const double u = d * 0x1.71547652b82fep+0; // separate statements: not contracted
  const double t = u + 0x1.8p52, kf = t - 0x1.8p52, k1 = kf * 0x1.62e42feep-1, k2 = kf * 0x1.a39ef35793c76p-33;
  const double r = (d - k1) - k2;
  double p = r * 0x1.a003a66209f12p-16;
  p = (p + 0x1.a16f60c1e2bccp-13) * r;
  p = (p + 0x1.6c1766be5d954p-10) * r;
  p = (p + 0x1.1110b223861f8p-7) * r;
  p = (p + 0x1.555554f379c0fp-5) * r;
  p = (p + 0x1.555555734f7c7p-3) * r;
  p = p + 0x1.000000001714dp-1;
  const double rr = r * r, q = rr * p, e = r + q;
  const int k = static_cast<int>(__dlo(t));
  const double y = __dmake(0u, static_cast<uint32_t>(k + 1023) << 20) * (1.0 + e) - 1.0;
  return x == 0.0f ? x : static_cast<float>(k == 0 ? e : y); // +-0 kept
}

inline float sqrtf(float x) restrict(cpu, amp) {
  const uint32_t u = asuint(x), a = u & 0x7fffffffu;
  const bool sub = a - 1u < 0x007fffffu;
  const float r = __libm::sqrtf(sub ? asfloat((asuint(static_cast<float>(a)) + 0x00800000u) | (u & 0x80000000u)) : x);
  return sub ? r * 0x1p-75f : r;
}

inline float rsqrtf(float x) restrict(cpu, amp) {
  const uint32_t u0 = asuint(x), a0 = u0 & 0x7fffffffu;
  if(u0 - 1u >= 0x7f7fffffu) // zero, negative, inf, NaN: +-0 and inf as 0x7f800000 less the magnitude
    return asfloat(((u0 - 0x80000001u < 0x7fffffffu) | (a0 > 0x7f800000u)) ? 0x7fc00000u : (u0 & 0x80000000u) | (0x7f800000u - a0));
  const bool sub = u0 < 0x00800000u;
  const uint32_t u = sub ? asuint(static_cast<float>(u0)) + 0x00800000u : u0;
  const int k = (static_cast<int>(u >> 23) - 127) >> 1;
  const float m = asfloat(u - (static_cast<uint32_t>(k) << 24));
  const float y = __rsqf(m);
  float se, pe;
  const float s = __two_prodf(y, y, &se), p = __two_prodf(m, s, &pe);
  const float r = ((1.0f - p) - pe) - m * se;
  return __madf(0.5f * y, r, y) * asfloat(static_cast<uint32_t>(127 - k + (sub ? 75 : 0)) << 23);
}
inline float __rsqrtf_e(float x) restrict(cpu, amp) {
  if(asuint(x) - 0x00800000u >= 0x7f000000u)
    return rsqrtf(x);
  const double m = x, y = __rsqf(x), my = m * y;
  return static_cast<float>(y * (1.5 - 0.5 * (my * y)));
}

// y starts from the integer estimate of m^(-1/3) from the bits of m (within 4%).
inline float __rcbrtf_core(float m, float* res) restrict(cpu, amp) {
  float y = asfloat(0x54a2fa8cu - static_cast<uint32_t>(static_cast<float>(asuint(m)) * (1.0f / 3.0f)));
  for(int i = 0; i < 3; ++i)
    y = __madf(y * (1.0f / 3.0f), __madf(-m, y * y * y, 1.0f), y);
  float se, te, pe;
  const float s = __two_prodf(y, y, &se);
  const float t = __two_prodf(s, y, &te), tl = __madf(se, y, te);
  const float p = __two_prodf(m, t, &pe);
  *res = ((1.0f - p) - pe) - m * tl;
  return y;
}
// The m in [1, 8) with a = 2^(3 *k) m, for a nonzero finite magnitude a (bits), subnormals
// included.
inline float __cbrtf_reduce(uint32_t a, int* k) restrict(cpu, amp) {
  const bool sub = a < 0x00800000u;
  const uint32_t n = sub ? asuint(static_cast<float>(a)) + 0x00800000u : a;
  const int e = static_cast<int>(n >> 23) - (sub ? 277 : 127);
  *k = ((e + 300) * 0x5556 >> 16) - 100; // floor(e / 3)
  return asfloat((n & 0x007fffffu) | static_cast<uint32_t>(e - 3 * *k + 127) << 23);
}
inline float rcbrtf(float x) restrict(cpu, amp) {
  const uint32_t a = asuint(x) & 0x7fffffffu;
  if(a - 1u >= 0x7f7fffffu) // zero, inf, NaN: +-0 and inf as 0x7f800000 less the magnitude
    return asfloat(a > 0x7f800000u ? asuint(x) : (asuint(x) & 0x80000000u) | (0x7f800000u - a));
  int k;
  const float m = __cbrtf_reduce(a, &k);
  float r;
  const float y = __rcbrtf_core(m, &r);
  const float v = __madf(y * (1.0f / 3.0f), r, y) * asfloat(static_cast<uint32_t>(127 - k) << 23);
  return asfloat(asuint(v) | asuint(x) & 0x80000000u);
}
inline float cbrtf(float x) restrict(cpu, amp) {
  const uint32_t a = asuint(x) & 0x7fffffffu;
  if(a - 1u >= 0x7f7fffffu) // zero, inf, NaN
    return x;
  int k;
  const float m = __cbrtf_reduce(a, &k);
  float r, se, ce;
  const float y = __rcbrtf_core(m, &r);
  const float s = __two_prodf(y, y, &se), c = __two_prodf(m, s, &ce);
  const float v = (c + __madf(c * (2.0f / 3.0f), r, __madf(m, se, ce))) * asfloat(static_cast<uint32_t>(127 + k) << 23);
  return asfloat(asuint(v) | asuint(x) & 0x80000000u);
}

// asin(t) = th + *tl + *v (th returned) with t = a <= 1/2, or t = sqrt((1 - a) / 2) where big. The
// residual z - th^2 is by mad, not by Dekker's square, which would cost nine more operations: where
// mad is not fused, asin and acos still stay within 0.98 ulp.
inline float __asinf_core(float a, bool big, float* tl, float* v) restrict(cpu, amp) {
  const float zb = 0.5f * (1.0f - a), sh = __sqrtf(zb);
  *tl = big && sh > 0.0f ? __madf(-sh, sh, zb) * (0.5f * __rcpf(sh)) : 0.0f;
  const float t = big ? sh : a, z = big ? zb : a * a;
  float p = __madf(z, 0x1.596d28p-5f, 0x1.8c283cp-6f);
  p = __madf(z, p, 0x1.747e4ap-5f);
  p = __madf(z, p, 0x1.3301e4p-4f);
  p = __madf(z, p, 0x1.5555c8p-3f);
  *v = t * z * p;
  return t;
}
// |lead| >= |coef t| or lead = 0, and coef t is exact.
inline float __asinf_combine(float lead, float lead_lo, float coef, float t, float tl, float v) restrict(cpu, amp) {
  float lo;
  const float hi = __fast_two_sumf(lead, coef * t, &lo);
  return hi + (lo + __madf(coef, tl + v, lead_lo));
}
inline float asinf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  const bool big = a > 0.5f;
  float tl, v;
  const float t = __asinf_core(a, big, &tl, &v);
  const float y = __asinf_combine(big ? 0x1.921fb6p+0f : 0.0f, big ? -0x1.777a5cp-25f : 0.0f, big ? -2.0f : 1.0f, t, tl, v);
  const float r = asfloat(asuint(y) | asuint(x) & 0x80000000u);
  return (asuint(x) & 0x7fffffffu) < 0x00800000u ? x : r;
}
inline float acosf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  const bool big = a > 0.5f, neg = x < 0.0f;
  float tl, v;
  const float t = __asinf_core(a, big, &tl, &v);
  const float lead = big ? (neg ? 0x1.921fb6p+1f : 0.0f) : 0x1.921fb6p+0f;
  const float lead_lo = big ? (neg ? -0x1.777a5cp-24f : 0.0f) : -0x1.777a5cp-25f;
  const float coef = big ? (neg ? -2.0f : 2.0f) : (neg ? 1.0f : -1.0f);
  return __asinf_combine(lead, lead_lo, coef, t, tl, v);
}

// lo / hi = h + *tl for 0 <= lo <= hi, hi normal.
inline float __ratiof(float lo, float hi, float* tl) restrict(cpu, amp) {
  const float r = __rcpf(hi), h = lo * r;
  float pe;
  const float p = __two_prodf(h, hi, &pe);
  *tl = ((lo - p) - pe) * r;
  return h;
}
// atan(h + tl) - h for 0 <= h <= 1. One polynomial over all of [0, 1]: one way for every thread.
inline float __atanf_tail(float h, float tl) restrict(cpu, amp) {
  const float z = h * h;
  float q = __madf(z, 0x1.7ea582p-9f, -0x1.0c1772p-6f);
  q = __madf(z, q, 0x1.61ee7cp-5f);
  q = __madf(z, q, -0x1.3550cep-4f);
  q = __madf(z, q, 0x1.b4deaep-4f);
  q = __madf(z, q, -0x1.230a94p-3f);
  q = __madf(z, q, 0x1.9978ecp-3f);
  q = __madf(z, q, -0x1.5554dcp-2f);
  return __madf(h * z, q, tl * __rcpf(1.0f + z));
}
// From 2^126 on, 1/|x| flushes to zero and the result is pi/2, as it rounds.
inline float atanf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  if(! (a < __builtin_inff()))
    return __libm::atanf(x);
  const bool big = a > 1.0f;
  float tl;
  const float r = __ratiof(1.0f, big ? a : 1.0f, &tl), h = big ? r : a, l = __atanf_tail(h, big ? tl : 0.0f);
  const float y = __asinf_combine(big ? 0x1.921fb6p+0f : 0.0f, big ? -0x1.777a5cp-25f : 0.0f, big ? -1.0f : 1.0f, h, 0.0f, l);
  const float res = asfloat(asuint(y) | asuint(x) & 0x80000000u);
  return (asuint(x) & 0x7fffffffu) < 0x00800000u ? x : res;
}
// Where atan t is the result and d > 60, atan t rounds to t: m 2^-d rounded once (subnormal too).
// Elsewhere t of 2^-99 and below shows no more than at 2^-99.
inline float atan2f(float y, float x) restrict(cpu, amp) {
  const uint32_t ax = asuint(x) & 0x7fffffffu, ay = asuint(y) & 0x7fffffffu;
  const bool swap = ay > ax, neg = asuint(x) >> 31;
  const uint32_t uh = swap ? ay : ax, ul = swap ? ax : ay;
  if(uh - 1u >= 0x7f7fffffu) // zeros, inf, NaN
    return __libm::atan2f(y, x);
  int eh, el;
  const uint32_t mh = __sig_exp(uh, &eh), ml = __sig_exp(ul, &el);
  const int d = eh - el;
  const bool tiny = ! swap && ! neg && d > 60;
  const uint32_t lb = tiny ? ml : ml - (static_cast<uint32_t>(d < 99 ? d : 99) << 23);
  float tl;
  const float h = __ratiof(asfloat(el < -149 ? 0u : lb), asfloat(mh), &tl);
  const float l = __atanf_tail(h, tl);
  const float lead = swap ? 0x1.921fb6p+0f : neg ? 0x1.921fb6p+1f : 0.0f;
  const float lead_lo = swap ? -0x1.777a5cp-25f : neg ? -0x1.777a5cp-24f : 0.0f;
  const float v = tiny ? __scaledownf(h + tl, d < 275 ? -d : -275) : __asinf_combine(lead, lead_lo, swap != neg ? -1.0f : 1.0f, h, 0.0f, l);
  return asfloat(asuint(v) ^ asuint(y) & 0x80000000u);
}

// erfc(a) = (*sp + *se) 2^*kp and e^(-a^2) = (*ehp + ...) 2^*kp for 0 <= a <= 10; corr is added to
// G = e^(a^2) erfc(a). t = 1 / (1 + 3a/8) is the variable of Abramowitz and Stegun 7.1.26. The last
// three Horner steps of F are in float-float: its high terms alternate in sign, and Horner in float
// loses 2^-23 of it.
inline void __erfcf_core(float a, float corr, float* sp, float* se, float* ehp, int* kp) restrict(cpu, amp) {
  float pe, dl;
  const float p = __two_prodf(0.375f, a, &pe);
  const float dh = __two_sumf(1.0f, p, &dl);
  const float r = __rcpf(dh);
  float qe;
  const float q = __two_prodf(r, dh, &qe);
  const float rr = r * (((1.0f - q) - qe) - r * (dl + pe));
  const float th = r + rr, tl = (r - th) + rr;
  float f = __madf(th, -0x1.d59a5p-10f, 0x1.2567dcp-4f);
  f = __madf(th, f, -0x1.3f7a34p-2f);
  f = __madf(th, f, 0x1.ddd222p-2f);
  f = __madf(th, f, -0x1.094f9cp-2f);
  f = __madf(th, f, 0x1.295788p-2f);
  f = __madf(th, f, 0x1.d8fccp-4f);
  float m2e, s2e, m1e, s1e, m0e, s0e, ge;
  const float m2 = __two_prodf(th, f, &m2e);
  const float p2h = __two_sumf(0x1.a7430cp-3f, m2, &s2e), p2l = s2e + m2e;
  const float m1 = __two_prodf(th, p2h, &m1e);
  const float p1h = __two_sumf(0x1.af0ed8p-3f, m1, &s1e), p1l = s1e + __madf(th, p2l, m1e);
  const float m0 = __two_prodf(th, p1h, &m0e);
  const float p0h = __two_sumf(0x1.b1675p-3f, m0, &s0e), p0l = s0e + __madf(th, p1l, m0e);
  const float gh = __two_prodf(th, p0h, &ge);
  const float dg = __madf(-2.0f * a, gh, 0x1.20dd76p+0f) * (dh * dh * (8.0f / 3.0f));
  const float gl = __madf(tl, dg, __madf(th, p0l, ge)) + corr;
  float zl, el, xe;
  const float z = __two_sqrf(a, &zl);
  const float eh = __exp_ff2(-z, -zl, &el, kp);
  const float x = __two_prodf(eh, gh, &xe);
  *sp = __fast_two_sumf(x, __madf(eh, gl, __madf(el, gh, xe)), se);
  *ehp = eh;
}
// erfc(a) 2^kadj = hi + *lo as __erfcf_core. Scaled at the end, so that only the result rounds near
// the underflow threshold. Below 2^-125 *lo is zero and hi is rounded once: the caller's hi + lo
// would flush it.
inline float __erfcf_pos(float a, float corr, float* lo, int kadj = 0) restrict(cpu, amp) {
  float s, se, eh;
  int k;
  __erfcf_core(a, corr, &s, &se, &eh, &k);
  k += kadj;
  // Not __scalef, as se may be zero; nor aoarashi::v0::low_level::add_exp, longer: here k <= 0 (-164
  // at the least) and |se| < 2, so that the two factors multiplied first (see __scalef) flush to
  // zero just where se 2^k would.
  const int k1 = k >> 1;
  const bool sub = static_cast<int>(asuint(s) >> 23) + k < 2;
  *lo = sub ? 0.0f : se * asfloat(static_cast<uint32_t>(k1 + 127) << 23) * asfloat(static_cast<uint32_t>(k - k1 + 127) << 23);
  return sub ? __tinyf(s + se, k) : __scalef(s, k);
}
// erf(x) - x for |x| < 1. x P may flush to zero below 2^-123; erf has its own path there.
inline float __erff_tail(float x) restrict(cpu, amp) {
  const float z = x * x;
  float p = __madf(z, 0x1.496a32p-14f, -0x1.a3f7p-11f);
  p = __madf(z, p, 0x1.5405b2p-8f);
  p = __madf(z, p, -0x1.b7f90ep-6f);
  p = __madf(z, p, 0x1.ce2cf8p-4f);
  p = __madf(z, p, -0x1.81273ep-2f);
  p = __madf(z, p, 0x1.06eba8p-3f);
  return x * p;
}
// erf(a) for 1 <= a < 4. In plain float, not by __erfcf_core: erf needs erfc to 2^-24 absolutely
// here, not relatively. F is in u = t - 9/16, which keeps Horner in float accurate; its
// coefficients are those of __erfcf_core shifted exactly, then rounded.
inline float __erff_mid(float a) restrict(cpu, amp) {
  const float d = __madf(0.375f, a, 1.0f), r = __rcpf(d), t = __madf(r, __madf(-d, r, 1.0f), r);
  const float u = t - 0.5625f;
  float f = __madf(u, -0x1.d59a5p-10f, 0x1.004268p-4f);
  f = __madf(u, f, -0x1.494dc6p-7f);
  f = __madf(u, f, -0x1.3b6554p-3f);
  f = __madf(u, f, -0x1.0e03a2p-4f);
  f = __madf(u, f, 0x1.49db8p-2f);
  f = __madf(u, f, 0x1.79d2b2p-1f);
  f = __madf(u, f, 0x1.c58982p-1f);
  f = __madf(u, f, 0x1.74d0aep-1f);
  f = 0x1.c2f054p-2f + __madf(u, f, 0x1.409a98p-30f);
  return 1.0f - __exp_ff(-a * a, 0.0f) * (t * f);
}
// Below 2^-60, scaled by 2^64 so that the small part of the constant is not flushed.
inline float erff(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  if(a < 0x1p-60f) {
    const float xs = __up64f(x), v = __scaledownf(__madf(xs, 0x1.20dd76p+0f, xs * -0x1.f7ac92p-25f), -64);
    return asfloat(asuint(v) | asuint(x) & 0x80000000u); // -0 too
  }
  if(a < 1.0f)
    return x + __erff_tail(x);
  if(__keep_branch(! (a < 4.0f))) // erf rounds to 1 from 3.92 on; NaN
    return a == a ? asfloat(0x3f800000u | asuint(x) & 0x80000000u) : x;
  return asfloat(asuint(__erff_mid(a)) | asuint(x) & 0x80000000u);
}
// erfc x = 1 - erf x only for |x| < 1/2: above, the cancellation in erf's polynomial would show.
inline float erfcf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  if(a < 0.5f) {
    float lo;
    const float hi = __fast_two_sumf(1.0f, -x, &lo);
    return hi + (lo - __erff_tail(x));
  }
  float lo;
  const float e = __erfcf_pos(a >= 10.1f ? 10.1f : a, 0.0f, &lo); // NaN passes through
  return x < 0.0f ? (2.0f - e) - lo : lo == 0.0f ? e : e + lo;
}
// For |zh| >= 1/2 the correction goes into G (erfc|zh| = e^(-zh^2) G), where it is not flushed
// along with e^(-zh^2).
inline float phif(float x) restrict(cpu, amp) {
  x = x > 14.0f ? 14.0f : x < -15.0f ? -15.0f : x; // 1 and 0 from there on; NaN passes through
  float zl;
  const float zh = __two_prodf(-x, 0x1.6a09e6p-1f, &zl);
  zl = __madf(-x, 0x1.9fcef4p-27f, zl);
  const float a = __builtin_fabsf(zh);
  if(a < 0.5f) {
    float lo;
    const float hi = __fast_two_sumf(1.0f, -zh, &lo);
    const float d = 0x1.20dd76p+0f * __exp_ff(-zh * zh, 0.0f) * zl;
    return 0.5f * (hi + ((lo - __erff_tail(zh)) - d));
  }
  float lo;
  const float c = 0x1.20dd76p+0f * zl;
  const float e = __erfcf_pos(a, zh > 0.0f ? -c : c, &lo, zh > 0.0f ? -1 : 0);
  return zh > 0.0f ? (lo == 0.0f ? e : e + lo) : 0.5f * ((2.0f - e) - lo);
}

// 1 / d for |d| in float's normal range. Not ddiv, which costs several times as much.
inline double __rcp_d(double d) restrict(cpu, amp) {
  const double r = static_cast<double>(__rcpf(static_cast<float>(d)));
  const double e = __fma(-d, r, 1.0);
  return __fma(r, __fma(e, e, e), r);
}
// n / d for |d| in float's normal range.
inline double __div_d(double n, double d) restrict(cpu, amp) {
  const double r = __rcp_d(d), q = n * r;
  return __fma(__fma(-q, d, n), r, q);
}

inline constexpr uint32_t __two_over_pi_bits64[] = {
    0u,          0u,          0xa2f9836eu, 0x4e441529u, 0xfc2757d1u, 0xf534ddc0u, 0xdb629599u, 0x3c439041u, 0xfe5163abu, 0xdebbc561u, 0xb7246e3au,
    0x424dd2e0u, 0x06492eeau, 0x09d1921cu, 0xfe1deb1cu, 0xb129a73eu, 0xe88235f5u, 0x2ebb4484u, 0xe99c7026u, 0xb45f7e41u, 0x3991d639u, 0x835339f4u,
    0x9c845f8bu, 0xbdf9283bu, 0x1ff897ffu, 0xde05980fu, 0xef2f118bu, 0x5a0a6d1fu, 0x6d367ecfu, 0x27cb09b7u, 0x4f463f66u, 0x9e5fea2du, 0x7527bac7u,
    0xebe5f17bu, 0x3d0739f7u, 0x8a5292eau, 0x6bfb5fb1u, 0x1f8d5d08u, 0x56033046u, 0xfc7b6babu, 0xf0cfbc20u, 0x9af4361du};

inline uint32_t __addc(uint32_t a, uint32_t b, uint32_t* c) restrict(cpu, amp) {
  const uint32_t s = a + b;
  *c += s < a ? 1u : 0u;
  return s;
}

// __rem_pio2 for finite |x| >= 2^20 pi/2. Of the product of x's significand and the bits of 2/pi
// only the words from bit 64 to 191 are formed: the lower ones would change the fraction by 2^-126.
// fused is false where dfma is slow (WARP).
inline double __rem_pio2_big(double x, double* rl, int* q, bool fused) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  const uint32_t mh = (hx & 0x000fffffu) | 0x00100000u, ml = __dlo(x);
  const int pos = static_cast<int>(hx >> 20 & 0x7ffu) - 1075 + 62; // E - 1 + 63: the bit offset
  const int k = pos >> 5, sh = pos & 31;
  const uint32_t* tb = __two_over_pi_bits64 + k;
  uint32_t w[6];
  for(int i = 0; i < 6; ++i)
    w[i] = tb[i] << sh | tb[i + 1] >> (31 - sh) >> 1;
  uint32_t c = 0u, c2, c3, c4, c5;
  c2 = __addc(__addc(__addc(__mulhi(ml, w[4]), __mulhi(mh, w[5]), &c), ml * w[3], &c), mh * w[4], &c);
  uint32_t d = 0u;
  c3 = __addc(__addc(__addc(__addc(c, __mulhi(ml, w[3]), &d), __mulhi(mh, w[4]), &d), ml * w[2], &d), mh * w[3], &d);
  c = 0u;
  c4 = __addc(__addc(__addc(__addc(d, __mulhi(ml, w[2]), &c), __mulhi(mh, w[3]), &c), ml * w[1], &c), mh * w[2], &c);
  c5 = c + __mulhi(ml, w[1]) + __mulhi(mh, w[2]) + ml * w[0] + mh * w[1];
  uint32_t g3 = c5 << 2 | c4 >> 30, g2 = c4 << 2 | c3 >> 30, g1 = c3 << 2 | c2 >> 30, g0 = c2 << 2;
  const int j = static_cast<int>(c5 >> 30) + static_cast<int>(g3 >> 31);
  const bool fneg = g3 >> 31;
  if(fneg) {
    g0 = ~g0 + 1u;
    g1 = ~g1 + (g0 == 0u ? 1u : 0u);
    g2 = ~g2 + (g0 == 0u && g1 == 0u ? 1u : 0u);
    g3 = ~g3 + (g0 == 0u && g1 == 0u && g2 == 0u ? 1u : 0u);
  }
  int z = 0;
  if(g3 == 0u) {
    g3 = g2, g2 = g1, g1 = g0, g0 = 0u, z += 32;
    if(g3 == 0u)
      g3 = g2, g2 = g1, g1 = 0u, z += 32;
  }
  const int l = g3 ? __builtin_clz(g3) : 31;
  g3 = g3 << l | g2 >> (31 - l) >> 1;
  g2 = g2 << l | g1 >> (31 - l) >> 1;
  g1 = g1 << l;
  z += l;
  const double fh = __dmake(g3 << 21 | g2 >> 11, 0x3ff00000u | (g3 >> 11 & 0x000fffffu));
  const double fl = static_cast<double>(g2 << 21 | g1 >> 11) * 0x1p-84;
  const double sc = __dmake(0u, static_cast<uint32_t>(1023 - 1 - z) << 20);
  const double h = fh * 0x1.921fb54442d18p+0;
  double e;
  if(fused) {
    e = __fma(fh, 0x1.921fb54442d18p+0, -h) + __fma(fh, 0x1.1a62633145c07p-54, fl * 0x1.921fb54442d18p+0);
  }
  else {
    const double f1 = __dmake(__dlo(fh) & 0xf8000000u, __dhi(fh)), f2 = fh - f1;
    e = (((f1 * 0x1.921fb5p+0 - h) + f1 * 0x1.110b46p-26) + f2 * 0x1.921fb54442d18p+0) + (fh * 0x1.1a62633145c07p-54 + fl * 0x1.921fb54442d18p+0);
  }
  const bool neg = (hx >> 31) != fneg;
  *rl = (neg ? -e : e) * sc;
  *q = hx >> 31 ? -j : j;
  return (neg ? -h : h) * sc;
}

// x = j pi/2 + rh + *rl for finite x, |rh| <= pi/4 (slightly over), *rl below an ulp of rh, j mod 4
// in *q.
inline double __rem_pio2(double x, double* rl, int* q) restrict(cpu, amp) {
  if((__dhi(x) & 0x7fffffffu) < 0x413921fbu) {
    const double t = __fma(x, 0x1.45f306dc9c883p-1, 0x1.8p52), j = t - 0x1.8p52;
    const double r1 = __fma(-j, 0x1.921fb54442d18p+0, x), p = j * 0x1.1a62633145c07p-54;
    const double pe = __fma(j, 0x1.1a62633145c07p-54, -p), rh = r1 - p;
    *rl = __fma(j, 0x1.f1976b7ed8fbcp-110, ((r1 - rh) - p) - pe);
    *q = static_cast<int>(__dlo(t));
    return rh;
  }
  return __rem_pio2_big(x, rl, q, true);
}

// sin r = *s + *sl and cos r = *c + *cl for r = rh + rl, |rh| <= 0.786, rl below an ulp of rh; *s
// and *c are the rounded results.
inline void __sincos_kernel(double rh, double rl, double* s, double* sl, double* c, double* cl) restrict(cpu, amp) {
  const double z = rh * rh, zl = __fma(rh, rh, -z);
  double ps = __fma(z, 0x1.5d8b5594963a8p-33, -0x1.ae5e4b83e46f8p-26);
  ps = __fma(z, ps, 0x1.71de35552b52cp-19);
  ps = __fma(z, ps, -0x1.a01a019be9217p-13);
  ps = __fma(z, ps, 0x1.111111110f73p-7);
  ps = __fma(z, ps, -0x1.5555555555548p-3);
  double pc = __fma(z, -0x1.8fa59db134371p-37, 0x1.1ee9da45af14p-29);
  pc = __fma(z, pc, -0x1.27e4f7efab97cp-22);
  pc = __fma(z, pc, 0x1.a01a019c8d25bp-16);
  pc = __fma(z, pc, -0x1.6c16c16c15009p-10);
  pc = __fma(z, pc, 0x1.555555555554bp-5);
  const double hz = 0.5 * z, w = 1.0 - hz;
  const double ss = __fma(rh * z, ps, __fma(-hz, rl, rl));
  const double cs = __fma(z * z, pc, __fma(-rh, rl, ((1.0 - w) - hz) - 0.5 * zl));
  *s = rh + ss;
  *sl = ss - (*s - rh);
  *c = w + cs;
  *cl = cs - (*c - w);
}
// One polynomial with the coefficients of the one asked for: choosing constants costs less than a
// double operation.
inline double __sin_or_cos(double rh, double rl, bool odd) restrict(cpu, amp) {
  const double z = rh * rh, zl = __fma(rh, rh, -z);
  double p = __fma(z, odd ? -0x1.8fa59db134371p-37 : 0x1.5d8b5594963a8p-33, odd ? 0x1.1ee9da45af14p-29 : -0x1.ae5e4b83e46f8p-26);
  p = __fma(z, p, odd ? -0x1.27e4f7efab97cp-22 : 0x1.71de35552b52cp-19);
  p = __fma(z, p, odd ? 0x1.a01a019c8d25bp-16 : -0x1.a01a019be9217p-13);
  p = __fma(z, p, odd ? -0x1.6c16c16c15009p-10 : 0x1.111111110f73p-7);
  p = __fma(z, p, odd ? 0x1.555555555554bp-5 : -0x1.5555555555548p-3);
  const double hz = 0.5 * z, w = 1.0 - hz;
  const double a = odd ? w : rh, b = odd ? z * z : rh * z;
  const double c = odd ? __fma(-rh, rl, ((1.0 - w) - hz) - 0.5 * zl) : __fma(-hz, rl, rl);
  return a + __fma(b, p, c);
}
inline double __sin_quadrant(double rh, double rl, int q) restrict(cpu, amp) {
  const double v = __sin_or_cos(rh, rl, q & 1);
  return __dmake(__dlo(v), __dhi(v) ^ (static_cast<uint32_t>(q) & 2u) << 30);
}
inline double __quadrant(double s, double c, int q) restrict(cpu, amp) {
  const double v = q & 1 ? c : s;
  return __dmake(__dlo(v), __dhi(v) ^ (static_cast<uint32_t>(q) & 2u) << 30);
}
inline bool __finite(double x) restrict(cpu, amp) {
  return (__dhi(x) & 0x7ff00000u) != 0x7ff00000u;
}
inline double sin(double x) restrict(cpu, amp) {
  if((__dhi(x) & 0x7fffffffu) < 0x3e500000u) // |x| < 2^-26: sin x rounds to x
    return x;
  if(! __finite(x))
    return x - x;
  double rl;
  int q;
  const double rh = __rem_pio2(x, &rl, &q);
  return __sin_quadrant(rh, rl, q);
}
inline double cos(double x) restrict(cpu, amp) {
  if(! __finite(x))
    return x - x;
  double rl;
  int q;
  const double rh = __rem_pio2(x, &rl, &q);
  return __sin_quadrant(rh, rl, q + 1);
}
inline void sincos(double x, double* sp, double* cp) restrict(cpu, amp) {
  if(! __finite(x)) {
    *sp = *cp = x - x;
    return;
  }
  double rl, s, sl, c, cl;
  int q;
  const double rh = __rem_pio2(x, &rl, &q);
  __sincos_kernel(rh, rl, &s, &sl, &c, &cl);
  *sp = (__dhi(x) & 0x7fffffffu) < 0x3e500000u ? x : __quadrant(s, c, q);
  *cp = __quadrant(s, c, q + 1);
}
inline double __div_dd(double nh, double nl, double dh, double dl) restrict(cpu, amp) {
  const double r = __rcp_d(dh), q = nh * r;
  return __fma(__fma(-q, dh, nh) + __fma(-q, dl, nl), r, q);
}
inline double tan(double x) restrict(cpu, amp) {
  if((__dhi(x) & 0x7fffffffu) < 0x3e400000u) // |x| < 2^-27: tan x rounds to x
    return x;
  if(! __finite(x))
    return x - x;
  double rl, s, sl, c, cl;
  int q;
  const double rh = __rem_pio2(x, &rl, &q);
  __sincos_kernel(rh, rl, &s, &sl, &c, &cl);
  const bool odd = q & 1;
  return __div_dd(odd ? -c : s, odd ? -cl : sl, odd ? s : c, odd ? sl : cl);
}

// Without fma, which is slow on WARP, and without the loops and arrays of musl's reduction: musl's
// functions are slower there. The first three parts of pi/2 have at most 33 significant bits, so
// that j times each is exact for |j| <= 2^20. inf and NaN give NaN through the general path.
inline double __rem_pio2_e(double x, double* rl, int* q) restrict(cpu, amp) {
  const uint32_t ax = __dhi(x) & 0x7fffffffu;
  if(ax >= 0x413921fbu && ax < 0x7ff00000u)
    return __rem_pio2_big(x, rl, q, false);
  const double t = x * 0x1.45f306dc9c883p-1 + 0x1.8p52, j = t - 0x1.8p52;
  const double r1 = x - j * 0x1.921fb544p+0;
  const double w2 = j * 0x1.0b4611a6p-34, r2 = r1 - w2, e2 = (r1 - r2) - w2;
  const double w3 = j * 0x1.3198a2ep-69, r3 = r2 - w3, e3 = (r2 - r3) - w3;
  const double c = (e2 + e3) - j * 0x1.b839a252049c1p-104, rh = r3 + c;
  *rl = (r3 - rh) + c;
  *q = static_cast<int>(__dlo(t));
  return rh;
}
inline double __sqr_err(double a, double z) restrict(cpu, amp) {
  const double t = a * 0x1.0000002p+27, h = t - (t - a), l = a - h;
  return ((h * h - z) + 2.0 * h * l) + l * l;
}
inline void __sincos_kernel_e(double rh, double rl, double* s, double* sl, double* c, double* cl) restrict(cpu, amp) {
  const double z = rh * rh, zl = __sqr_err(rh, z);
  double ps = z * 0x1.5d8b5594963a8p-33 - 0x1.ae5e4b83e46f8p-26;
  ps = z * ps + 0x1.71de35552b52cp-19;
  ps = z * ps - 0x1.a01a019be9217p-13;
  ps = z * ps + 0x1.111111110f73p-7;
  ps = z * ps - 0x1.5555555555548p-3;
  double pc = z * -0x1.8fa59db134371p-37 + 0x1.1ee9da45af14p-29;
  pc = z * pc - 0x1.27e4f7efab97cp-22;
  pc = z * pc + 0x1.a01a019c8d25bp-16;
  pc = z * pc - 0x1.6c16c16c15009p-10;
  pc = z * pc + 0x1.555555555554bp-5;
  const double hz = 0.5 * z, w = 1.0 - hz;
  const double ss = rh * z * ps + (rl - hz * rl);
  const double cs = z * z * pc + ((((1.0 - w) - hz) - 0.5 * zl) - rh * rl);
  *s = rh + ss;
  *sl = ss - (*s - rh);
  *c = w + cs;
  *cl = cs - (*c - w);
}
inline double __sin_or_cos_e(double rh, double rl, bool odd) restrict(cpu, amp) {
  const double z = rh * rh, zl = __sqr_err(rh, z);
  double p = z * (odd ? -0x1.8fa59db134371p-37 : 0x1.5d8b5594963a8p-33) + (odd ? 0x1.1ee9da45af14p-29 : -0x1.ae5e4b83e46f8p-26);
  p = z * p + (odd ? -0x1.27e4f7efab97cp-22 : 0x1.71de35552b52cp-19);
  p = z * p + (odd ? 0x1.a01a019c8d25bp-16 : -0x1.a01a019be9217p-13);
  p = z * p + (odd ? -0x1.6c16c16c15009p-10 : 0x1.111111110f73p-7);
  p = z * p + (odd ? 0x1.555555555554bp-5 : -0x1.5555555555548p-3);
  const double hz = 0.5 * z, w = 1.0 - hz;
  const double a = odd ? w : rh, b = z * (odd ? z : rh);
  const double c = odd ? (((1.0 - w) - hz) - 0.5 * zl) - rh * rl : rl - hz * rl;
  return a + (b * p + c);
}
inline double __sin_quadrant_e(double rh, double rl, int q) restrict(cpu, amp) {
  const double v = __sin_or_cos_e(rh, rl, q & 1);
  return __dmake(__dlo(v), __dhi(v) ^ (static_cast<uint32_t>(q) & 2u) << 30);
}
// |x| < 2^-26 gives x (sin x rounds to it), the sign of a zero kept.
inline double __sin_e(double x) restrict(cpu, amp) {
  double rl;
  int q;
  const double rh = __rem_pio2_e(x, &rl, &q), v = __sin_quadrant_e(rh, rl, q);
  return (__dhi(x) & 0x7fffffffu) < 0x3e500000u ? x : v;
}
inline double __cos_e(double x) restrict(cpu, amp) {
  double rl;
  int q;
  const double rh = __rem_pio2_e(x, &rl, &q);
  return __sin_quadrant_e(rh, rl, q + 1);
}
inline void __sincos_e(double x, double* sp, double* cp) restrict(cpu, amp) {
  double rl, s, sl, c, cl;
  int q;
  const double rh = __rem_pio2_e(x, &rl, &q);
  __sincos_kernel_e(rh, rl, &s, &sl, &c, &cl);
  *sp = (__dhi(x) & 0x7fffffffu) < 0x3e500000u ? x : __quadrant(s, c, q);
  *cp = __quadrant(s, c, q + 1);
}
// The divisor (cos r, or sin r where odd) must be in float's normal range.
inline double __tan_sincos_e(double s, double sl, double c, double cl, bool odd) restrict(cpu, amp) {
  const double n = odd ? -c : s, nl = odd ? -cl : sl, d = odd ? s : c, dl = odd ? sl : cl;
  const double q = n / d, p = q * d;
  const double tq = q * 0x1.0000002p+27, q1 = tq - (tq - q), q2 = q - q1;
  const double td = d * 0x1.0000002p+27, d1 = td - (td - d), d2 = d - d1;
  const double pe = ((q1 * d1 - p) + q1 * d2 + q2 * d1) + q2 * d2;
  return q + (((n - p) - pe + nl) - q * dl) * static_cast<double>(__rcpf(static_cast<float>(d)));
}
// Where d is sin r, |r| > 2^-62: no double is nearer to an odd multiple of pi/2, as tabulated in
// Muller's Elementary Functions. |x| < 2^-27 gives x.
inline double __tan_e(double x) restrict(cpu, amp) {
  double rl, s, sl, c, cl;
  int k;
  const double rh = __rem_pio2_e(x, &rl, &k);
  __sincos_kernel_e(rh, rl, &s, &sl, &c, &cl);
  const double v = __tan_sincos_e(s, sl, c, cl, k & 1);
  return (__dhi(x) & 0x7fffffffu) < 0x3e400000u ? x : v;
}

// x = n/2 + r exactly for finite x, |r| <= 1/4, n mod 4 in *q, and pi r = rh + *rl. Rounding 2x by
// adding 1.5 2^52 needs |x| < 2^50: larger x (multiples of 1/4) are first reduced mod 2, exactly.
inline double __rem_half(double x, double* rl, int* q) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  double xr = x;
  if((hx & 0x7fffffffu) >= 0x43100000u) {
    xr = __fma(trunc(0.5 * x), -2.0, x);
    if(xr == 0.0)
      xr = __dmake(0u, hx & 0x80000000u);
  }
  const double t = __fma(xr, 2.0, 0x1.8p52), n = t - 0x1.8p52, r = __fma(n, -0.5, xr);
  *q = static_cast<int>(__dlo(t) & 3u);
  const double rh = r * 0x1.921fb54442d18p+1;
  *rl = __fma(r, 0x1.1a62633145c07p-53, __fma(r, 0x1.921fb54442d18p+1, -rh));
  return rh;
}
// Zeros as C23 and nanoha_libm_extra.h: sinpi(n) = +-0 with the sign of x, cospi(n + 1/2) = +0.
inline double sinpi(double x) restrict(cpu, amp) {
  if(! __finite(x))
    return x - x;
  double rl;
  int q;
  const double rh = __rem_half(x, &rl, &q);
  const double y = __sin_quadrant(rh, rl, q);
  return ((__dhi(y) & 0x7fffffffu) | __dlo(y)) == 0u ? __dmake(0u, __dhi(x) & 0x80000000u) : y;
}
inline double cospi(double x) restrict(cpu, amp) {
  if(! __finite(x))
    return x - x;
  double rl;
  int q;
  const double rh = __rem_half(x, &rl, &q);
  const double y = __sin_quadrant(rh, rl, q + 1);
  return ((__dhi(y) & 0x7fffffffu) | __dlo(y)) == 0u ? 0.0 : y;
}
// tanpi(n) = +0 for positive even and negative odd n (-0 otherwise), tanpi(n + 1/2) = +inf for
// even n (-inf for odd n).
inline double tanpi(double x) restrict(cpu, amp) {
  if(! __finite(x))
    return x - x;
  double rl, s, sl, c, cl;
  int q;
  const double rh = __rem_half(x, &rl, &q);
  if(rh == 0.0) {
    if(q & 1)
      return q == 1 ? __builtin_inf() : -__builtin_inf();
    return __dmake(0u, (__dhi(x) ^ static_cast<uint32_t>(q) << 30) & 0x80000000u);
  }
  __sincos_kernel(rh, rl, &s, &sl, &c, &cl);
  const bool odd = q & 1;
  return __div_dd(odd ? -c : s, odd ? -cl : sl, odd ? s : c, odd ? sl : cl);
}

// The steps of __rem_half that fma made exact are exact without it: products by 2 and 1/2, and x -
// 2 trunc(x/2). No test for inf and NaN: they give NaN through the reduction.
inline double __rem_half_e(double x, double* rl, int* q) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  double xr = x;
  if((hx & 0x7fffffffu) >= 0x43100000u) {
    xr = trunc(0.5 * x) * -2.0 + x;
    if(xr == 0.0)
      xr = __dmake(0u, hx & 0x80000000u);
  }
  const double t = xr * 2.0 + 0x1.8p52, n = t - 0x1.8p52, r = n * -0.5 + xr;
  *q = static_cast<int>(__dlo(t) & 3u);
  const double rh = r * 0x1.921fb54442d18p+1;
  const double tr = r * 0x1.0000002p+27, r1 = tr - (tr - r), r2 = r - r1;
  const double e = ((r1 * 0x1.921fb5p+1 - rh) + r2 * 0x1.921fb5p+1 + r1 * 0x1.110b46p-25) + r2 * 0x1.110b46p-25;
  *rl = e + r * 0x1.1a62633145c07p-53;
  return rh;
}
inline double __sinpi_e(double x) restrict(cpu, amp) {
  double rl;
  int q;
  const double rh = __rem_half_e(x, &rl, &q), y = __sin_quadrant_e(rh, rl, q);
  return ((__dhi(y) & 0x7fffffffu) | __dlo(y)) == 0u ? __dmake(0u, __dhi(x) & 0x80000000u) : y;
}
inline double __cospi_e(double x) restrict(cpu, amp) {
  double rl;
  int q;
  const double rh = __rem_half_e(x, &rl, &q), y = __sin_quadrant_e(rh, rl, q + 1);
  return ((__dhi(y) & 0x7fffffffu) | __dlo(y)) == 0u ? 0.0 : y;
}
// Where d is sin(pi r), |r| >= 2^-53 (x is then at least 1/2).
inline double __tanpi_e(double x) restrict(cpu, amp) {
  double rl, s, sl, c, cl;
  int q;
  const double rh = __rem_half_e(x, &rl, &q);
  __sincos_kernel_e(rh, rl, &s, &sl, &c, &cl);
  const double v = __tan_sincos_e(s, sl, c, cl, q & 1);
  const double inf = q == 1 ? __builtin_inf() : -__builtin_inf();
  const double zero = __dmake(0u, (__dhi(x) ^ static_cast<uint32_t>(q) << 30) & 0x80000000u);
  return rh == 0.0 ? (q & 1 ? inf : zero) : v;
}

// 2^k y for -1076 <= k <= 1025 and normal y, 2^-480 <= |y| < 2^500. Inf and NaN keep their exponent
// field: k comes from the low word of a sum where x may be NaN.
inline double __scale(double y, int k) restrict(cpu, amp) {
  const int k1 = k >> 1;
  const uint32_t hy = __dhi(y);
  const uint32_t h = (hy & 0x7ff00000u) == 0x7ff00000u ? hy : hy + (static_cast<uint32_t>(k1) << 20);
  return __dmake(__dlo(y), h) * __dmake(0u, static_cast<uint32_t>(k - k1 + 1023) << 20);
}
// e^(rh + rl) for |rh| <= 0.3467, rl below an ulp of rh.
inline double __exp_kernel(double rh, double rl) restrict(cpu, amp) {
  double p = __fma(rh, 0x1.ad7fd266439ddp-26, 0x1.28ad8ff669e01p-22);
  p = __fma(rh, p, 0x1.71df254a27f2cp-19);
  p = __fma(rh, p, 0x1.a01999ee42935p-16);
  p = __fma(rh, p, 0x1.a01a012a432c1p-13);
  p = __fma(rh, p, 0x1.6c16c18434961p-10);
  p = __fma(rh, p, 0x1.1111111127c67p-7);
  p = __fma(rh, p, 0x1.555555555085p-5);
  p = __fma(rh, p, 0x1.55555555554fap-3);
  p = __fma(rh, p, 0x1.000000000000ap-1);
  const double hi = 1.0 + rh, lo = (1.0 - hi) + rh;
  return hi + (lo + __fma(rh * rh, p, __fma(rl, rh, rl)));
}
// e^(ah + al) = y 2^*k, y in [0.7, 1.42]; the caller makes ah a multiple of 2^-54 where |ah| >
// 0.34.
inline double __exp_dd(double ah, double al, int* k) restrict(cpu, amp) {
  const double t = __fma(ah, 0x1.71547652b82fep+0, 0x1.8p52), kf = t - 0x1.8p52;
  const double r1 = __fma(-kf, 0x1.62e42fefa39efp-1, ah), c = __fma(-kf, 0x1.abc9e3b39803fp-56, al);
  const double rh = r1 + c, rl = (r1 - rh) + c;
  *k = static_cast<int>(__dlo(t));
  return __exp_kernel(rh, rl);
}
// 2^(j/32) as double-doubles (hi, lo).
// clang-format off
inline constexpr double __exp2_32[64] = {
    0x1p+0, 0x0p+0, 0x1.059b0d3158574p+0, 0x1.d73e2a475b465p-55,
    0x1.0b5586cf9890fp+0, 0x1.8a62e4adc610bp-54, 0x1.11301d0125b51p+0, -0x1.6c51039449b3ap-54,
    0x1.172b83c7d517bp+0, -0x1.19041b9d78a76p-55, 0x1.1d4873168b9aap+0, 0x1.e016e00a2643cp-54,
    0x1.2387a6e756238p+0, 0x1.9b07eb6c70573p-54, 0x1.29e9df51fdee1p+0, 0x1.612e8afad1255p-55,
    0x1.306fe0a31b715p+0, 0x1.6f46ad23182e4p-55, 0x1.371a7373aa9cbp+0, -0x1.63aeabf42eae2p-54,
    0x1.3dea64c123422p+0, 0x1.ada0911f09ebcp-55, 0x1.44e086061892dp+0, 0x1.89b7a04ef80dp-59,
    0x1.4bfdad5362a27p+0, 0x1.d4397afec42e2p-56, 0x1.5342b569d4f82p+0, -0x1.07abe1db13cadp-55,
    0x1.5ab07dd485429p+0, 0x1.6324c054647adp-54, 0x1.6247eb03a5585p+0, -0x1.383c17e40b497p-54,
    0x1.6a09e667f3bcdp+0, -0x1.bdd3413b26456p-54, 0x1.71f75e8ec5f74p+0, -0x1.16e4786887a99p-55,
    0x1.7a11473eb0187p+0, -0x1.41577ee04992fp-55, 0x1.82589994cce13p+0, -0x1.d4c1dd41532d8p-54,
    0x1.8ace5422aa0dbp+0, 0x1.6e9f156864b27p-54, 0x1.93737b0cdc5e5p+0, -0x1.75fc781b57ebcp-57,
    0x1.9c49182a3f09p+0, 0x1.c7c46b071f2bep-56, 0x1.a5503b23e255dp+0, -0x1.d2f6edb8d41e1p-54,
    0x1.ae89f995ad3adp+0, 0x1.7a1cd345dcc81p-54, 0x1.b7f76f2fb5e47p+0, -0x1.5584f7e54ac3bp-56,
    0x1.c199bdd85529cp+0, 0x1.11065895048ddp-55, 0x1.cb720dcef9069p+0, 0x1.503cbd1e949dbp-56,
    0x1.d5818dcfba487p+0, 0x1.2ed02d75b3707p-55, 0x1.dfc97337b9b5fp+0, -0x1.1a5cd4f184b5cp-54,
    0x1.ea4afa2a490dap+0, -0x1.e9c23179c2893p-54, 0x1.f50765b6e454p+0, 0x1.9d3e12dd8a18bp-54};
// clang-format on
// 2^(k/32) e^r for |r| <= ln2/64 (and a little over), the result in the normal range. The table's
// low part times e^r - 1, below 2^-59.5 of the result, is dropped.
inline double __exp_join(double r, int k) restrict(cpu, amp) {
  double p = __fma(r, 0x1.6c1642bed3f52p-10, 0x1.11115b7e1539ep-7);
  p = __fma(r, p, 0x1.555555558fd44p-5);
  p = __fma(r, p, 0x1.5555555548f6ap-3);
  p = __fma(r, p, 0x1.fffffffffffffp-2);
  const double q = __fma(r * r, p, r);
  const int j = (k & 31) * 2;
  const double th = __exp2_32[j], tl = __exp2_32[j + 1];
  const double y = th + __fma(th, q, tl);
  return __dmake(__dlo(y), __dhi(y) + (static_cast<uint32_t>(k >> 5) << 20));
}
// e^(ah + al) for |ah| < 708, al small (an argument error).
inline double __exp_dd32(double ah, double al) restrict(cpu, amp) {
  const double t = __fma(ah, 0x1.71547652b82fep+5, 0x1.8p52), kf = t - 0x1.8p52;
  const double r = __fma(-kf, 0x1.abc9e3b39803fp-61, __fma(-kf, 0x1.62e42fefa39efp-6, ah)) + al;
  return __exp_join(r, static_cast<int>(__dlo(t)));
}
// y 2^k rounded once for a normal y and |k| < 2^30: inf above the range, subnormal below it. In
// integers: a driver may run the instructions of a short branch for every thread, where one double
// product costs as much as 32 or 64 of them.
inline double __ldexp_bits(double y, int k) restrict(cpu, amp) {
  const uint32_t h = __dhi(y), l = __dlo(y), sign = h & 0x80000000u, m = (h & 0x000fffffu) | 0x00100000u;
  const int e = static_cast<int>(h >> 20 & 0x7ffu) + k;
  const int s = e > -54 ? 1 - e : 55, t = s & 31;
  const uint32_t a = m >> t, b = (m << 1 << (31 - t)) | (l >> t), c = l << 1 << (31 - t);
  const bool words = s > 31;
  const uint32_t qh = words ? 0u : a, ql = words ? a : b, r = words ? b : c, rest = words ? c : 0u;
  const uint32_t up = ((r > 0x80000000u) | ((r == 0x80000000u) & ((rest | (ql & 1u)) != 0u))) ? 1u : 0u, sl = ql + up;
  const bool normal = e > 0, over = e > 0x7fe;
  const uint32_t nh = over ? 0x7ff00000u : (h & 0x000fffffu) | static_cast<uint32_t>(e) << 20;
  return __dmake(over ? 0u : normal ? l : sl, sign | (normal ? nh : qh + (sl < up ? 1u : 0u)));
}
// y is what __exp_join made of k. Its exponent field may have wrapped around, so k is taken out of
// it and applied again in integers. Past last, the high word of |x|, inf or zero; NaN gives NaN.
inline double __exp_far(double y, int k, double x, uint32_t last) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ax = hx & 0x7fffffffu;
  const double v = __ldexp_bits(__dmake(__dlo(y), __dhi(y) - (static_cast<uint32_t>(k >> 5) << 20)), k >> 5);
  const bool nan = ((ax > 0x7ff00000u) | ((ax == 0x7ff00000u) & (__dlo(x) != 0u))) != 0, out = ax > last;
  return __dmake(out ? 0u : __dlo(v), nan ? 0x7ff80000u : out ? (hx >> 31 ? 0u : 0x7ff00000u) : __dhi(v));
}
// e^x for |x| < 708, *k as __exp_join took it.
inline double __exp_mid(double x, int* k) restrict(cpu, amp) {
  const double t = __fma(x, 0x1.71547652b82fep+5, 0x1.8p52), kf = t - 0x1.8p52;
  const double r = __fma(-kf, 0x1.abc9e3b39803fp-61, __fma(-kf, 0x1.62e42fefa39efp-6, x));
  *k = static_cast<int>(__dlo(t));
  return __exp_join(r, *k);
}
inline double exp(double x) restrict(cpu, amp) {
  int k;
  const double y = __exp_mid(x, &k);
  if(__keep_branch((__dhi(x) & 0x7fffffffu) >= 0x40862000u)) // |x| >= 708, NaN
    return __exp_far(y, k, x, 0x40875000u);                   // 746
  return y;
}
inline double exp2(double x) restrict(cpu, amp) {
  const double t = __fma(x, 32.0, 0x1.8p52), f = __fma(t - 0x1.8p52, -0.03125, x);
  const int k = static_cast<int>(__dlo(t));
  const double y = __exp_join(f * 0x1.62e42fefa39efp-1, k);
  if(__keep_branch((__dhi(x) & 0x7fffffffu) >= 0x408fe000u)) // |x| >= 1020, NaN
    return __exp_far(y, k, x, 0x4090d000u);                   // 1076
  return y;
}
inline double exp10(double x) restrict(cpu, amp) {
  const double ah = x * 0x1.26bb1bbb55516p+1;
  const double al = __fma(x, -0x1.f48ad494ea3e9p-53, __fma(x, 0x1.26bb1bbb55516p+1, -ah));
  const double t = __fma(ah, 0x1.71547652b82fep+5, 0x1.8p52), kf = t - 0x1.8p52;
  const double r = __fma(-kf, 0x1.abc9e3b39803fp-61, __fma(-kf, 0x1.62e42fefa39efp-6, ah)) + al;
  const int k = static_cast<int>(__dlo(t));
  const double y = __exp_join(r, k);
  if(__keep_branch((__dhi(x) & 0x7fffffffu) >= 0x40733000u)) // |x| >= 307, NaN
    return __exp_far(y, k, x, 0x40744000u);                   // 324
  return y;
}
// Not musl's exp10, which is from exp2 of 3.32 x and less accurate.
inline double __exp10_e(double x) restrict(cpu, amp) {
  return __libm::pow(10.0, x);
}

inline double __log_special(double x) restrict(cpu, amp) {
  if(x == 0.0)
    return -__builtin_inf();
  if(x != x || x == __builtin_inf())
    return x;
  return __builtin_nan("");
}
// In integers: double comparisons run at the double rate.
inline bool __positive_finite(double x) restrict(cpu, amp) {
  const uint32_t h = __dhi(x);
  return h < 0x7ff00000u && (h | __dlo(x)) != 0u;
}
// musl's (Arm's) log data (src/math/log_data.c, Copyright (c) 2018, Arm Limited, MIT): invc and
// log c for the 128 subintervals of [0x1.6p-1, 0x1.6p0).
// clang-format off
inline constexpr double __log_tab[256] = {
    0x1.734f0c3e0de9fp+0, -0x1.7cc7f79e69000p-2,
    0x1.713786a2ce91fp+0, -0x1.76feec20d0000p-2,
    0x1.6f26008fab5a0p+0, -0x1.713e31351e000p-2,
    0x1.6d1a61f138c7dp+0, -0x1.6b85b38287800p-2,
    0x1.6b1490bc5b4d1p+0, -0x1.65d5590807800p-2,
    0x1.69147332f0cbap+0, -0x1.602d076180000p-2,
    0x1.6719f18224223p+0, -0x1.5a8ca86909000p-2,
    0x1.6524f99a51ed9p+0, -0x1.54f4356035000p-2,
    0x1.63356aa8f24c4p+0, -0x1.4f637c36b4000p-2,
    0x1.614b36b9ddc14p+0, -0x1.49da7fda85000p-2,
    0x1.5f66452c65c4cp+0, -0x1.445923989a800p-2,
    0x1.5d867b5912c4fp+0, -0x1.3edf439b0b800p-2,
    0x1.5babccb5b90dep+0, -0x1.396ce448f7000p-2,
    0x1.59d61f2d91a78p+0, -0x1.3401e17bda000p-2,
    0x1.5805612465687p+0, -0x1.2e9e2ef468000p-2,
    0x1.56397cee76bd3p+0, -0x1.2941b3830e000p-2,
    0x1.54725e2a77f93p+0, -0x1.23ec58cda8800p-2,
    0x1.52aff42064583p+0, -0x1.1e9e129279000p-2,
    0x1.50f22dbb2bddfp+0, -0x1.1956d2b48f800p-2,
    0x1.4f38f4734ded7p+0, -0x1.141679ab9f800p-2,
    0x1.4d843cfde2840p+0, -0x1.0edd094ef9800p-2,
    0x1.4bd3ec078a3c8p+0, -0x1.09aa518db1000p-2,
    0x1.4a27fc3e0258ap+0, -0x1.047e65263b800p-2,
    0x1.4880524d48434p+0, -0x1.feb224586f000p-3,
    0x1.46dce1b192d0bp+0, -0x1.f474a7517b000p-3,
    0x1.453d9d3391854p+0, -0x1.ea4443d103000p-3,
    0x1.43a2744b4845ap+0, -0x1.e020d44e9b000p-3,
    0x1.420b54115f8fbp+0, -0x1.d60a22977f000p-3,
    0x1.40782da3ef4b1p+0, -0x1.cc00104959000p-3,
    0x1.3ee8f5d57fe8fp+0, -0x1.c202956891000p-3,
    0x1.3d5d9a00b4ce9p+0, -0x1.b81178d811000p-3,
    0x1.3bd60c010c12bp+0, -0x1.ae2c9ccd3d000p-3,
    0x1.3a5242b75dab8p+0, -0x1.a45402e129000p-3,
    0x1.38d22cd9fd002p+0, -0x1.9a877681df000p-3,
    0x1.3755bc5847a1cp+0, -0x1.90c6d69483000p-3,
    0x1.35dce49ad36e2p+0, -0x1.87120a645c000p-3,
    0x1.34679984dd440p+0, -0x1.7d68fb4143000p-3,
    0x1.32f5cceffcb24p+0, -0x1.73cb83c627000p-3,
    0x1.3187775a10d49p+0, -0x1.6a39a9b376000p-3,
    0x1.301c8373e3990p+0, -0x1.60b3154b7a000p-3,
    0x1.2eb4ebb95f841p+0, -0x1.5737d76243000p-3,
    0x1.2d50a0219a9d1p+0, -0x1.4dc7b8fc23000p-3,
    0x1.2bef9a8b7fd2ap+0, -0x1.4462c51d20000p-3,
    0x1.2a91c7a0c1babp+0, -0x1.3b08abc830000p-3,
    0x1.293726014b530p+0, -0x1.31b996b490000p-3,
    0x1.27dfa5757a1f5p+0, -0x1.2875490a44000p-3,
    0x1.268b39b1d3bbfp+0, -0x1.1f3b9f879a000p-3,
    0x1.2539d838ff5bdp+0, -0x1.160c8252ca000p-3,
    0x1.23eb7aac9083bp+0, -0x1.0ce7f57f72000p-3,
    0x1.22a012ba940b6p+0, -0x1.03cdc49fea000p-3,
    0x1.2157996cc4132p+0, -0x1.f57bdbc4b8000p-4,
    0x1.201201dd2fc9bp+0, -0x1.e370896404000p-4,
    0x1.1ecf4494d480bp+0, -0x1.d17983ef94000p-4,
    0x1.1d8f5528f6569p+0, -0x1.bf9674ed8a000p-4,
    0x1.1c52311577e7cp+0, -0x1.adc79202f6000p-4,
    0x1.1b17c74cb26e9p+0, -0x1.9c0c3e7288000p-4,
    0x1.19e010c2c1ab6p+0, -0x1.8a646b372c000p-4,
    0x1.18ab07bb670bdp+0, -0x1.78d01b3ac0000p-4,
    0x1.1778a25efbcb6p+0, -0x1.674f145380000p-4,
    0x1.1648d354c31dap+0, -0x1.55e0e6d878000p-4,
    0x1.151b990275fddp+0, -0x1.4485cdea1e000p-4,
    0x1.13f0ea432d24cp+0, -0x1.333d94d6aa000p-4,
    0x1.12c8b7210f9dap+0, -0x1.22079f8c56000p-4,
    0x1.11a3028ecb531p+0, -0x1.10e4698622000p-4,
    0x1.107fbda8434afp+0, -0x1.ffa6c6ad20000p-5,
    0x1.0f5ee0f4e6bb3p+0, -0x1.dda8d4a774000p-5,
    0x1.0e4065d2a9fcep+0, -0x1.bbcece4850000p-5,
    0x1.0d244632ca521p+0, -0x1.9a1894012c000p-5,
    0x1.0c0a77ce2981ap+0, -0x1.788583302c000p-5,
    0x1.0af2f83c636d1p+0, -0x1.5715e67d68000p-5,
    0x1.09ddb98a01339p+0, -0x1.35c8a49658000p-5,
    0x1.08cabaf52e7dfp+0, -0x1.149e364154000p-5,
    0x1.07b9f2f4e28fbp+0, -0x1.e72c082eb8000p-6,
    0x1.06ab58c358f19p+0, -0x1.a55f152528000p-6,
    0x1.059eea5ecf92cp+0, -0x1.63d62cf818000p-6,
    0x1.04949cdd12c90p+0, -0x1.228fb8caa0000p-6,
    0x1.038c6c6f0ada9p+0, -0x1.c317b20f90000p-7,
    0x1.02865137932a9p+0, -0x1.419355daa0000p-7,
    0x1.0182427ea7348p+0, -0x1.81203c2ec0000p-8,
    0x1.008040614b195p+0, -0x1.0040979240000p-9,
    0x1.fe01ff726fa1ap-1, 0x1.feff384900000p-9,
    0x1.fa11cc261ea74p-1, 0x1.7dc41353d0000p-7,
    0x1.f6310b081992ep-1, 0x1.3cea3c4c28000p-6,
    0x1.f25f63ceeadcdp-1, 0x1.b9fc114890000p-6,
    0x1.ee9c8039113e7p-1, 0x1.1b0d8ce110000p-5,
    0x1.eae8078cbb1abp-1, 0x1.58a5bd001c000p-5,
    0x1.e741aa29d0c9bp-1, 0x1.95c8340d88000p-5,
    0x1.e3a91830a99b5p-1, 0x1.d276aef578000p-5,
    0x1.e01e009609a56p-1, 0x1.07598e598c000p-4,
    0x1.dca01e577bb98p-1, 0x1.253f5e30d2000p-4,
    0x1.d92f20b7c9103p-1, 0x1.42edd8b380000p-4,
    0x1.d5cac66fb5ccep-1, 0x1.606598757c000p-4,
    0x1.d272caa5ede9dp-1, 0x1.7da76356a0000p-4,
    0x1.cf26e3e6b2ccdp-1, 0x1.9ab434e1c6000p-4,
    0x1.cbe6da2a77902p-1, 0x1.b78c7bb0d6000p-4,
    0x1.c8b266d37086dp-1, 0x1.d431332e72000p-4,
    0x1.c5894bd5d5804p-1, 0x1.f0a3171de6000p-4,
    0x1.c26b533bb9f8cp-1, 0x1.067152b914000p-3,
    0x1.bf583eeece73fp-1, 0x1.147858292b000p-3,
    0x1.bc4fd75db96c1p-1, 0x1.2266ecdca3000p-3,
    0x1.b951e0c864a28p-1, 0x1.303d7a6c55000p-3,
    0x1.b65e2c5ef3e2cp-1, 0x1.3dfc33c331000p-3,
    0x1.b374867c9888bp-1, 0x1.4ba366b7a8000p-3,
    0x1.b094b211d304ap-1, 0x1.5933928d1f000p-3,
    0x1.adbe885f2ef7ep-1, 0x1.66acd2418f000p-3,
    0x1.aaf1d31603da2p-1, 0x1.740f8ec669000p-3,
    0x1.a82e63fd358a7p-1, 0x1.815c0f51af000p-3,
    0x1.a5740ef09738bp-1, 0x1.8e92954f68000p-3,
    0x1.a2c2a90ab4b27p-1, 0x1.9bb3602f84000p-3,
    0x1.a01a01393f2d1p-1, 0x1.a8bed1c2c0000p-3,
    0x1.9d79f24db3c1bp-1, 0x1.b5b515c01d000p-3,
    0x1.9ae2505c7b190p-1, 0x1.c2967ccbcc000p-3,
    0x1.9852ef297ce2fp-1, 0x1.cf635d5486000p-3,
    0x1.95cbaeea44b75p-1, 0x1.dc1bd3446c000p-3,
    0x1.934c69de74838p-1, 0x1.e8c01b8cfe000p-3,
    0x1.90d4f2f6752e6p-1, 0x1.f5509c0179000p-3,
    0x1.8e6528effd79dp-1, 0x1.00e6c121fb800p-2,
    0x1.8bfce9fcc007cp-1, 0x1.071b80e93d000p-2,
    0x1.899c0dabec30ep-1, 0x1.0d46b9e867000p-2,
    0x1.87427aa2317fbp-1, 0x1.13687334bd000p-2,
    0x1.84f00acb39a08p-1, 0x1.1980d67234800p-2,
    0x1.82a49e8653e55p-1, 0x1.1f8ffe0cc8000p-2,
    0x1.8060195f40260p-1, 0x1.2595fd7636800p-2,
    0x1.7e22563e0a329p-1, 0x1.2b9300914a800p-2,
    0x1.7beb377dcb5adp-1, 0x1.3187210436000p-2,
    0x1.79baa679725c2p-1, 0x1.377266dec1800p-2,
    0x1.77907f2170657p-1, 0x1.3d54ffbaf3000p-2,
    0x1.756cadbd6130cp-1, 0x1.432eee32fe000p-2,
};
// clang-format on
inline int __log_scale(double* x) restrict(cpu, amp) {
  const bool sub = __dhi(*x) < 0x00100000u;
  *x = sub ? *x * 0x1p54 : *x;
  return sub ? -54 : 0;
}
// log(1 + r) = hi + *lo, unrounded, for r in [-2^-4, 0x1.09p-4).
inline double __log1p_near_parts(double r, double* lo) restrict(cpu, amp) {
  const double r2 = r * r, r3 = r * r2;
  const double y = r3 * (__fma(r, -0x1.ffffffffffdcbp-3, 0x1.5555555555577p-2) + r2 * 0x1.999999995dd0cp-3 +
                         r3 * (__fma(r, 0x1.24924a344de3p-3, -0x1.55555556745a7p-3) + r2 * -0x1.fffffa4423d65p-4 +
                               r3 * (__fma(r, -0x1.999eb43b068ffp-4, 0x1.c7184282ad6cap-4) + r2 * 0x1.78182f7afd085p-4 + r3 * -0x1.5521375d145cdp-4)));
  const double w0 = r * 0x1p27, rhi = (r + w0) - w0, rlo = r - rhi;
  const double w = rhi * rhi * -0.5, hi = r + w;
  *lo = y + (((r - hi) + w) + -0.5 * rlo * (rhi + r));
  return hi;
}
inline double __log1p_near(double r) restrict(cpu, amp) {
  double lo;
  const double hi = __log1p_near_parts(r, &lo);
  return lo + hi;
}
// log x = hi + *lo, unrounded, for positive finite x outside [1 - 2^-4, 1 + 0x1.09p-4).
inline double __log_parts(double x, double* lo_out) restrict(cpu, amp) {
  const int k0 = __log_scale(&x);
  const uint32_t hx = __dhi(x), t = hx - 0x3fe60000u;
  const int i = static_cast<int>(t >> 13 & 127u) * 2, k = (static_cast<int>(t) >> 20) + k0;
  const double invc = __log_tab[i], logc = __log_tab[i + 1];
  const double z = __dmake(__dlo(x), hx - (t & 0xfff00000u));
  const double r = __fma(z, invc, -1.0), kd = static_cast<double>(k);
  const double w = kd * 0x1.62e42fefa3800p-1 + logc, hi = w + r;
  const double lo = ((w - hi) + r) + kd * 0x1.ef35793c76730p-45;
  const double r2 = r * r;
  *lo_out =
      lo + r2 * -0x1.0000000000001p-1 + r * r2 * (__fma(r, -0x1.fffffffeb459p-3, 0x1.555555551305bp-2) + r2 * __fma(r, -0x1.55575e506c89fp-3, 0x1.999b324f10111p-3));
  return hi;
}
inline double log(double x) restrict(cpu, amp) {
  if(! __positive_finite(x))
    return __log_special(x);
  if(__dhi(x) - 0x3fee0000u < 0x3ff10900u - 0x3fee0000u) // x in [1 - 2^-4, 1 + 0x1.09p-4)
    return __log1p_near(x - 1.0);
  double lo;
  const double hi = __log_parts(x, &lo);
  return lo + hi;
}
// musl's (Arm's) log2 data (src/math/log2_data.c, Copyright (c) 2018, Arm Limited, MIT): invc
// and log2 c for the 64 subintervals of [0x1.6p-1, 0x1.6p0), log2(1 + r) - r/ln2 = r^2 P(r)
// (P below) and, near 1, P1.
// clang-format off
inline constexpr double __log2_tab[128] = {
    0x1.724286bb1acf8p+0, -0x1.1095feecdb000p-1,
    0x1.6e1f766d2cca1p+0, -0x1.08494bd76d000p-1,
    0x1.6a13d0e30d48ap+0, -0x1.00143aee8f800p-1,
    0x1.661ec32d06c85p+0, -0x1.efec5360b4000p-2,
    0x1.623fa951198f8p+0, -0x1.dfdd91ab7e000p-2,
    0x1.5e75ba4cf026cp+0, -0x1.cffae0cc79000p-2,
    0x1.5ac055a214fb8p+0, -0x1.c043811fda000p-2,
    0x1.571ed0f166e1ep+0, -0x1.b0b67323ae000p-2,
    0x1.53909590bf835p+0, -0x1.a152f5a2db000p-2,
    0x1.5014fed61adddp+0, -0x1.9217f5af86000p-2,
    0x1.4cab88e487bd0p+0, -0x1.8304db0719000p-2,
    0x1.49539b4334feep+0, -0x1.74189f9a9e000p-2,
    0x1.460cbdfafd569p+0, -0x1.6552bb5199000p-2,
    0x1.42d664ee4b953p+0, -0x1.56b23a29b1000p-2,
    0x1.3fb01111dd8a6p+0, -0x1.483650f5fa000p-2,
    0x1.3c995b70c5836p+0, -0x1.39de937f6a000p-2,
    0x1.3991c4ab6fd4ap+0, -0x1.2baa1538d6000p-2,
    0x1.3698e0ce099b5p+0, -0x1.1d98340ca4000p-2,
    0x1.33ae48213e7b2p+0, -0x1.0fa853a40e000p-2,
    0x1.30d191985bdb1p+0, -0x1.01d9c32e73000p-2,
    0x1.2e025cab271d7p+0, -0x1.e857da2fa6000p-3,
    0x1.2b404cf13cd82p+0, -0x1.cd3c8633d8000p-3,
    0x1.288b02c7ccb50p+0, -0x1.b26034c14a000p-3,
    0x1.25e2263944de5p+0, -0x1.97c1c2f4fe000p-3,
    0x1.234563d8615b1p+0, -0x1.7d6023f800000p-3,
    0x1.20b46e33eaf38p+0, -0x1.633a71a05e000p-3,
    0x1.1e2eefdcda3ddp+0, -0x1.494f5e9570000p-3,
    0x1.1bb4a580b3930p+0, -0x1.2f9e424e0a000p-3,
    0x1.19453847f2200p+0, -0x1.162595afdc000p-3,
    0x1.16e06c0d5d73cp+0, -0x1.f9c9a75bd8000p-4,
    0x1.1485f47b7e4c2p+0, -0x1.c7b575bf9c000p-4,
    0x1.12358ad0085d1p+0, -0x1.960c60ff48000p-4,
    0x1.0fef00f532227p+0, -0x1.64ce247b60000p-4,
    0x1.0db2077d03a8fp+0, -0x1.33f78b2014000p-4,
    0x1.0b7e6d65980d9p+0, -0x1.0387d1a42c000p-4,
    0x1.0953efe7b408dp+0, -0x1.a6f9208b50000p-5,
    0x1.07325cac53b83p+0, -0x1.47a954f770000p-5,
    0x1.05197e40d1b5cp+0, -0x1.d23a8c50c0000p-6,
    0x1.03091c1208ea2p+0, -0x1.16a2629780000p-6,
    0x1.0101025b37e21p+0, -0x1.720f8d8e80000p-8,
    0x1.fc07ef9caa76bp-1, 0x1.6fe53b1500000p-7,
    0x1.f4465d3f6f184p-1, 0x1.11ccce10f8000p-5,
    0x1.ecc079f84107fp-1, 0x1.c4dfc8c8b8000p-5,
    0x1.e573a99975ae8p-1, 0x1.3aa321e574000p-4,
    0x1.de5d6f0bd3de6p-1, 0x1.918a0d08b8000p-4,
    0x1.d77b681ff38b3p-1, 0x1.e72e9da044000p-4,
    0x1.d0cb5724de943p-1, 0x1.1dcd2507f6000p-3,
    0x1.ca4b2dc0e7563p-1, 0x1.476ab03dea000p-3,
    0x1.c3f8ee8d6cb51p-1, 0x1.7074377e22000p-3,
    0x1.bdd2b4f020c4cp-1, 0x1.98ede8ba94000p-3,
    0x1.b7d6c006015cap-1, 0x1.c0db86ad2e000p-3,
    0x1.b20366e2e338fp-1, 0x1.e840aafcee000p-3,
    0x1.ac57026295039p-1, 0x1.0790ab4678000p-2,
    0x1.a6d01bc2731ddp-1, 0x1.1ac056801c000p-2,
    0x1.a16d3bc3ff18bp-1, 0x1.2db11d4fee000p-2,
    0x1.9c2d14967feadp-1, 0x1.406464ec58000p-2,
    0x1.970e4f47c9902p-1, 0x1.52dbe093af000p-2,
    0x1.920fb3982bcf2p-1, 0x1.651902050d000p-2,
    0x1.8d30187f759f1p-1, 0x1.771d2cdeaf000p-2,
    0x1.886e5ebb9f66dp-1, 0x1.88e9c857d9000p-2,
    0x1.83c97b658b994p-1, 0x1.9a80155e16000p-2,
    0x1.7f405ffc61022p-1, 0x1.abe186ed3d000p-2,
    0x1.7ad22181415cap-1, 0x1.bd0f2aea0e000p-2,
    0x1.767dcf99eff8cp-1, 0x1.ce0a43dbf4000p-2,
};
// clang-format on
// log2 x + k0 = hi + *lo for positive normal finite x (not near 1 where k0 != 0).
inline double __log2_dd(double x, int k0, double* lo) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  if(hx - 0x3feea4afu < 0x3ff0b559u - 0x3feea4afu) { // x in [1 - 0x1.5b51p-5, 1 + 0x1.6ab2p-5)
    const double r = x - 1.0, hi = r * 0x1.7154765200000p+0;
    double l = __fma(r, 0x1.7154765200000p+0, -hi) + r * 0x1.705fc2eefa200p-33;
    const double r2 = r * r, r4 = r2 * r2, p = r2 * __fma(r, 0x1.ec709dc3a03f7p-2, -0x1.71547652b82fep-1);
    const double y = hi + p;
    l += (hi - y) + p;
    l += r4 * (__fma(r, 0x1.2776c50f05be4p-2, -0x1.71547652b7c3fp-2) + r2 * __fma(r, 0x1.a61761ec4e736p-3, -0x1.ec709dd768fe5p-3) +
               r4 * (__fma(r, 0x1.484d154f01b4ap-3, -0x1.7153fbc64a79bp-3) + r2 * __fma(r, 0x1.0b32f285aee66p-3, -0x1.289e4a72c383cp-3)));
    *lo = l;
    return y;
  }
  const uint32_t t = hx - 0x3fe60000u;
  const int i = static_cast<int>(t >> 14 & 63u) * 2, k = (static_cast<int>(t) >> 20) + k0;
  const double invc = __log2_tab[i], logc = __log2_tab[i + 1];
  const double z = __dmake(__dlo(x), hx - (t & 0xfff00000u));
  const double r = __fma(z, invc, -1.0);
  const double t1 = r * 0x1.7154765200000p+0, t2 = __fma(r, 0x1.7154765200000p+0, -t1) + r * 0x1.705fc2eefa200p-33;
  const double t3 = static_cast<double>(k) + logc, hi = t3 + t1;
  const double r2 = r * r, r4 = r2 * r2;
  const double p = __fma(r, 0x1.ec709dc3a04bep-2, -0x1.71547652b8339p-1) + r2 * __fma(r, 0x1.2776c50034c48p-2, -0x1.7154764702ffbp-2) +
                   r4 * __fma(r, 0x1.a6225e117f92ep-3, -0x1.ec7b328ea92bcp-3);
  *lo = (((t3 - hi) + t1) + t2) + r2 * p;
  return hi;
}
inline double log2(double x) restrict(cpu, amp) {
  if(! __positive_finite(x))
    return __log_special(x);
  const int k0 = __log_scale(&x);
  double lo;
  const double hi = __log2_dd(x, k0, &lo);
  return hi + lo;
}
inline double log10(double x) restrict(cpu, amp) {
  if(! __positive_finite(x))
    return __log_special(x);
  const int k0 = __log_scale(&x);
  double lo;
  const double hi = __log2_dd(x, k0, &lo);
  const double yh = hi * 0x1.34413509f79ffp-2, ye = __fma(hi, 0x1.34413509f79ffp-2, -yh);
  return yh + (ye + __fma(lo, 0x1.34413509f79ffp-2, hi * -0x1.9dc1da994fd21p-59));
}

// log(x) = v + *ll (v returned) for positive normal finite x.
inline double __log_ext(double x, double* ll) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), t = hx - 0x3fe6a09eu;
  const int e = static_cast<int>(t) >> 20;
  const double f = __dmake(__dlo(x), (t & 0x000fffffu) + 0x3fe6a09eu) - 1.0;
  const double dh = 2.0 + f, dl = f - (dh - 2.0), r = __rcp_d(dh);
  const double sh = f * r, sl = (__fma(-sh, dh, f) - sh * dl) * r;
  const double z = sh * sh, zl = __fma(sh, sh, -z);
  double p = __fma(z, 0x1.0f0ce5f267833p-3, 0x1.0f67612fc41dfp-3);
  p = __fma(z, p, 0x1.3b202316cbd2ep-3);
  p = __fma(z, p, 0x1.745ce1d1bb735p-3);
  p = __fma(z, p, 0x1.c71c724b48d55p-3);
  p = __fma(z, p, 0x1.249249243998ap-2);
  p = __fma(z, p, 0x1.9999999999d1p-2);
  // c0 (0x1.5555555555555p-1) is the fitted coefficient, not 2/3. The roundings of the products are
  // kept (fma): any of them would be 2^-61 of log x.
  const double w = z * p;
  const double q = z * 0x1.5555555555555p-1;
  const double qe = __fma(z, 0x1.5555555555555p-1, -q) + __fma(zl, 0x1.5555555555555p-1, (z + zl) * w);
  const double c3 = sh * q, c3e = __fma(sh, qe, __fma(sh, q, -c3));
  const double lh = 2.0 * sh + c3;
  const double l0 = ((2.0 * sh - lh) + c3) + (c3e + __fma(2.0 * __fma(z, z, z), sl, 2.0 * sl));
  const double k = static_cast<double>(e), kh = k * 0x1.62e42ffp-1, h = kh + lh;
  const double hl = ((kh - h) + lh) + __fma(k, -0x1.718432a1b0e26p-35, l0); // not below an ulp of h:
  const double v = h + hl;                                                  // l0 holds the z w term
  *ll = hl - (v - h);
  return v;
}
inline double pow(double x, double y) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), hy = __dhi(y), ax = hx & 0x7fffffffu;
  bool neg = false;
  if(ax - 0x00100000u >= 0x7fe00000u || (hy & 0x7fffffffu) >= 0x7ff00000u)
    return __libm::pow(x, y);
  if(hx >> 31) {
    const uint32_t ly = __dlo(y);
    const int ey = static_cast<int>(hy >> 20 & 0x7ffu) - 1023;
    if(ey < 0)
      return __libm::pow(x, y);
    if(ey < 52) {
      uint32_t uh, ul;
      __bit64(52 - ey, &uh, &ul);
      const uint32_t mh = ul ? 0u : uh - 1u, ml = ul ? ul - 1u : 0xffffffffu;
      if(((hy & mh) | (ly & ml)) != 0u)
        return __libm::pow(x, y);
      neg = ((hy & uh) | (ly & ul)) != 0u;
    }
    else {
      neg = ey == 52 && (ly & 1u);
    }
  }
  double ll;
  const double lh = __log_ext(__dmake(__dlo(x), ax), &ll);
  const double ph = y * lh, pl = __fma(y, lh, -ph) + y * ll;
  double v;
  if((__dhi(ph) & 0x7fffffffu) < 0x40862000u) { // |y log x| < 708
    v = __exp_dd32(ph, pl);
  }
  else {
    int k;
    const bool over = ph > 710.0 || ph < -746.0;
    const double c = over ? (ph > 0.0 ? 710.0 : -746.0) : ph;
    const double yv = __exp_dd(c, over ? 0.0 : pl, &k);
    v = __scale(yv, k);
  }
  return neg ? -v : v;
}

// Not musl's (Lanczos'): its rational loses several ulps in plain double arithmetic.
inline double tgamma(double x) restrict(cpu, amp) {
  namespace __t = __libm::_tgamma;
  const uint32_t hx = __dhi(x), ix = hx & 0x7fffffffu;
  const bool sign = hx >> 31;
  if(ix >= 0x7ff00000u) // NaN, inf (Gamma(-inf) = NaN)
    return x + __builtin_inf();
  if(ix < (0x3ffu - 54) << 20)
    return 1.0 / x;
  const double a = __dmake(__dlo(x), ix);
  if(a == floor(a)) {
    if(sign)
      return __builtin_nan("");
    if(x <= 23.0)
      return __t::fact[static_cast<int>(x) - 1];
  }
  if(ix >= 0x40670000u) { // |x| >= 184
    if(sign)
      return floor(x) * 0.5 == floor(x * 0.5) ? 0.0 : -0.0;
    return x * 0x1p1023;
  }
  double h, l = 0.0, dh = 1.0, dl = 0.0;
  int k = 0;
  if(a < 12.0) {
    const int n = static_cast<int>(a), m = n + (sign ? 1 : 0);
    const double f = a - static_cast<double>(n);
    double p = __fma(f, -0x1.78a4dd693143dp-24, 0x1.feaa82634eb6dp-21);
    p = __fma(f, p, -0x1.52497c6a9b54cp-18);
    p = __fma(f, p, 0x1.2a79785c6b752p-16);
    p = __fma(f, p, -0x1.9548b48aea775p-15);
    p = __fma(f, p, 0x1.d5dbd834cbb81p-14);
    p = __fma(f, p, -0x1.ed1528b64fa31p-13);
    p = __fma(f, p, 0x1.ff5ad721a4051p-12);
    p = __fma(f, p, -0x1.e19bbdabe2ed5p-11);
    p = __fma(f, p, 0x1.13bb539580e3dp-9);
    p = __fma(f, p, -0x1.75e516bb1912p-9);
    p = __fma(f, p, 0x1.6d7ed99d2d95p-7);
    p = __fma(f, p, -0x1.17f33ba250469p-12);
    p = __fma(f, p, 0x1.301fbb0b571f7p-4);
    p = __fma(f, p, 0x1.4e2399848c661p-4);
    p = __fma(f, p, 0x1.a5b978b96bb85p-2);
    p = f * __fma(f, p, 0x1.b0ee6072093d4p-2);
    h = 1.0 + p, l = (1.0 - h) + p;
    double w = sign ? a : a - 1.0;
    for(int i = m - 2; i > 0; --i) {
      const double q = h * w;
      l = __fma(l, w, __fma(h, w, -q));
      h = q;
      w -= 1.0;
    }
    if(m < 2) {
      const double s = 1.0 + f, g = m == 0 ? f : 1.0;
      dh = g * s;
      dl = __fma(g, s, -dh) + g * (f - (s - 1.0));
    }
  }
  else {
    double ll;
    const double lh = __log_ext(a, &ll), z = a - 0.5, t = __rcp_d(a), u = t * t;
    double p = __fma(u, 0x1.a6e1f066dec1bp-11, -0x1.37f32e44839f2p-11);
    p = __fma(u, p, 0x1.a019e8ab4ea43p-11);
    p = __fma(u, p, -0x1.6c16c16a1e37p-9);
    p = __fma(u, p, 0x1.555555555553fp-4);
    const double ph = z * lh, pl = __fma(z, lh, -ph) + z * ll;
    const double s = ph - a, se = (ph - s) - a;
    const double eh = s + 0x1.d67f1c864beb5p-1, ee = (s - eh) + 0x1.d67f1c864beb5p-1;
    const double el = se + (ee + __fma(t, p, pl - 0x1.65b5a1b7ff5dfp-55)), __e = eh + el;
    // e^(E + (el - (E - eh))) as __exp_dd32, the exponent apart (Gamma(a) overflows from 171.6 on).
    const double tk = __fma(__e, 0x1.71547652b82fep+5, 0x1.8p52), kf = tk - 0x1.8p52;
    const int kk = static_cast<int>(__dlo(tk));
    const double r = __fma(-kf, 0x1.abc9e3b39803fp-61, __fma(-kf, 0x1.62e42fefa39efp-6, __e)) + (el - (__e - eh));
    h = __exp_join(r, kk & 31);
    k = kk >> 5;
    if(sign) {
      const double q = h * a;
      l = __fma(h, a, -q);
      h = q;
    }
  }
  if(! sign && ix >= 0x40000000u)
    return __scale(h + l, k);
  double nh = h, nl = l;
  if(sign) {
    const double st = sinpi(a), q = st * h;
    nh = -0x1.921fb54442d18p+1 * dh;
    nl = __fma(-0x1.921fb54442d18p+1, dh, -nh) - __fma(0x1.921fb54442d18p+1, dl, 0x1.1a62633145c07p-53 * dh);
    dl = __fma(st, h, -q) + st * l;
    dh = q;
  }
  return __scale(__div_dd(nh, nl, dh, dl), -k);
}
inline double __horner_dd(const double* c, bool rev, double v, double* lo) restrict(cpu, amp) {
  double h = c[rev ? 0 : 12], l = 0.0;
#pragma unroll
  for(int k = 1; k <= 12; ++k) {
    const double ci = c[rev ? k : 12 - k];
    double p, pe;
    __libm::__two_prod(h, v, &p, &pe);
    const double s = p + ci, bb = s - p, se = (p - (s - bb)) + (ci - bb), t = (l * v + pe) + se;
    h = s + t;
    l = t - (h - s);
  }
  *lo = l;
  return h;
}
// S is a double-double: in plain double it is several ulps off. From 170 on e^E is taken as e^(E/2)
// twice, as e^E overflows where the result need not. Not musl's tgamma (S by 26 divisions, pow(y,
// z/2) twice), which is less accurate.
inline double __tgamma_e(double x) restrict(cpu, amp) {
  namespace __t = __libm::_tgamma;
  const uint32_t hx = __dhi(x), ix = hx & 0x7fffffffu;
  const bool sign = hx >> 31;
  if(ix >= 0x7ff00000u) // NaN, inf (Gamma(-inf) = NaN)
    return x + __builtin_inf();
  if(ix < (0x3ffu - 54) << 20)
    return 1.0 / x;
  if(__dmake(__dlo(x), ix) == floor(__dmake(__dlo(x), ix))) {
    if(sign)
      return __builtin_nan("");
    if(x <= 23.0)
      return __t::fact[static_cast<int>(x) - 1];
  }
  if(ix >= 0x40670000u) { // |x| >= 184
    if(sign)
      return floor(x) * 0.5 == floor(x * 0.5) ? 0.0 : -0.0;
    return x * 0x1p1023;
  }
  const double absx = __dmake(__dlo(x), ix);
  const double y = absx + __t::gmhalf;
  double dy = absx > __t::gmhalf ? (y - absx) - __t::gmhalf : (y - __t::gmhalf) - absx;
  dy = -dy;
  const double z = absx - 0.5;
  const bool rev = absx >= 8.0;
  double nl, dl, p, pe;
  const double v = rev ? 1.0 / absx : absx;
  const double nh = __horner_dd(__t::Snum, rev, v, &nl), dh = __horner_dd(__t::Sden, rev, v, &dl);
  const double q = nh / dh;
  __libm::__two_prod(q, dh, &p, &pe);
  const double r = q + ((((nh - p) - pe) + nl) - q * dl) / dh;
  double ll;
  const double lh = __libm::_pow::log_inline(asuint64(y), &ll);
  const double zh = __dmake(__dlo(z) & 0xf8000000u, __dhi(z)), zl = z - zh;
  const double lhh = __dmake(__dlo(lh) & 0xf8000000u, __dhi(lh)), lhl = (lh - lhh) + ll;
  const double ph = zh * lhh, pl = zl * lhh + z * lhl;
  const double eh = ph - y, bb = eh - ph, el = ((ph - (eh - bb)) + (-y - bb)) + (pl + dy * (z / y - 1.0));
  const bool half = absx > 170.0;
  const double e = __libm::_pow::exp_inline(half ? 0.5 * eh : eh, half ? 0.5 * el : el, 0u), e2 = half ? e : 1.0;
  if(sign)
    return -0x1.921fb54442d18p+1 / (__sinpi_e(absx) * absx * r * e) / e2;
  return r * e * e2;
}

// For negative x the two terms of the reflection are double-doubles, as they cancel: musl's rounded
// ones are several ulps off. The sum is good to about 2^-53 absolutely, which is not enough beside
// -11 to -17, where lgamma has zeros within about 1/n! of -n: there lgamma is taken from log(n!
// |e|) and a series in e = x + n.
inline double __log_dd(double x, double* lo, bool emulated) restrict(cpu, amp) {
  return emulated ? __libm::_pow::log_inline(asuint64(x), lo) : __log_ext(x, lo);
}
inline void __two_prod_d(double a, double b, double* p, double* e, bool emulated) restrict(cpu, amp) {
  if(emulated) {
    __libm::__two_prod(a, b, p, e);
  }
  else {
    *p = a * b;
    *e = __fma(a, b, -*p);
  }
}
// For n = 11 to 17: n! (exact), psi(n + 1) = H_n - Euler's gamma (hi, lo), and (zeta(2) + 1 + 1/2^2 +
// ... + 1/n^2) / 2.
inline constexpr double __lgamma_poles[7 * 4] = {
    0x1.308a8p+25,          0x1.38a9234f5821cp+1, 0x1.7faff595143bcp-53, 0x1.99facc66377a8p+0, 0x1.c8cfcp+28,          0x1.4353cdfa02cc7p+1,
    0x1.52d501fdf7334p-56,  0x1.9ade5a9f1b08cp+0, 0x1.7328ccp+32,        0x1.4d2c6b83db6ap+1,  -0x1.5f7dfd4a19b72p-53, 0x1.9ba03f5af09ebp+0,
    0x1.44c3b28p+36,        0x1.5650fdccfffc4p+1, 0x1.d34d29fe15b65p-54, 0x1.9c476e602a16ep+0, 0x1.30777758p+40,       0x1.5ed986558884dp+1,
    -0x1.e86e91bda6057p-54, 0x1.9cd91113eeeccp+0, 0x1.30777758p+44,      0x1.66d986558884dp+1, -0x1.e86e91bda6057p-54, 0x1.9d591113eeeccp+0,
    0x1.437eeecd8p+48,      0x1.6e610ddd100c5p+1, 0x1.db5532061dbe6p-54, 0x1.9dca73673321ep+0};
inline double __lgamma_d(double x, int* signgamp, bool emulated) restrict(cpu, amp) {
  namespace __g = __libm::_lgamma_r;
  const uint32_t hx = __dhi(x), ix = hx & 0x7fffffffu;
  const bool refl = (hx >> 31) && ix >= 0x3c700000u && ix < 0x43300000u;
  const double a = __dmake(__dlo(x), ix);
  const double r = __libm::__lgamma_r(refl ? a : x, signgamp);
  if(! refl)
    return r;
  const double st = emulated ? __sinpi_e(a) : sinpi(a), t = __dmake(__dlo(st), __dhi(st) & 0x7fffffffu);
  if(t == 0.0)
    return __builtin_inf();
  *signgamp = __dhi(st) >> 31 ? 1 : -1;
  double ph, pl, q, ll, rh = r, rl = 0.0, c = 0x1.250d048e7a1bdp+0, cl = 0x1.7abf2ad8d5088p-57; // log(pi)
  // |x| in [10.5, 17.5), t < 2^-19: x = -n + e (exact), |e| < 2^-20.
  if(ix - 0x40250000u < 0x000c8000u && __dhi(t) < 0x3ec00000u) {
    const double nr = a + 0x1.8p52, e = (nr - 0x1.8p52) - a;
    const double* k = __lgamma_poles + (__dlo(nr) - 11u) * 4u;
    double pe;
    __two_prod_d(k[1], -e, &rh, &pe, emulated);
    rl = pe - e * (k[2] + k[3] * e);
    __two_prod_d(k[0], __dmake(__dlo(e), __dhi(e) & 0x7fffffffu), &ph, &pl, emulated);
    const double i = static_cast<double>(__rcpf(static_cast<float>(ph)));
    q = pl * (i * (2.0 - ph * i)); // the error of the float reciprocal would show next to the zeros
    c = 0.0, cl = 0.0;
  }
  else {
    __two_prod_d(t, a, &ph, &pl, emulated);
    q = pl * static_cast<double>(__rcpf(static_cast<float>(ph)));
    if(a >= 8.0) {
      double gl, mh, me;
      const double gh = __log_dd(a, &gl, emulated), sh = gh - 1.0, sl = (-1.0 - (sh - gh)) + gl, am = a - 0.5;
      __two_prod_d(am, sh, &mh, &me, emulated);
      const double z = 1.0 / a, y = z * z;
      const double w = __g::w0 + z * (__g::w1 + y * (__g::w2 + y * (__g::w3 + y * (__g::w4 + y * (__g::w5 + y * __g::w6)))));
      rh = mh, rl = (me + am * sl) + w;
    }
  }
  const double lh = __log_dd(ph, &ll, emulated);
  const double dh = c - lh, db = dh - c;
  const double de = (c - (dh - db)) + (-lh - db);
  const double vh = dh - rh, vb = vh - dh, ve = (dh - (vh - vb)) + (-rh - vb);
  return vh + (ve + (de + (((cl - ll) - q) - rl)));
}

// e^a = y 2^*k for 0 <= a <= 711, y in [0.7, 2.03). 2^*k may overflow: the caller scales.
inline double __exp_split(double a, int* k) restrict(cpu, amp) {
  if(__keep_branch(__dhi(a) >= 0x40862000u))
    return __exp_dd(a > 711.0 ? 711.0 : a, 0.0, k);
  const double t = __fma(a, 0x1.71547652b82fep+5, 0x1.8p52), kf = t - 0x1.8p52;
  const double r = __fma(-kf, 0x1.abc9e3b39803fp-61, __fma(-kf, 0x1.62e42fefa39efp-6, a));
  const int kk = static_cast<int>(__dlo(t));
  *k = kk >> 5;
  return __exp_join(r, kk & 31);
}
inline double sinh(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha < 0x3ff00000u) {
    const double z = x * x;
    double p = __fma(z, 0x1.b4c75ab2c71cp-41, 0x1.611a561d86c89p-33);
    p = __fma(z, p, 0x1.ae64671b18f88p-26);
    p = __fma(z, p, 0x1.71de3a465b1e4p-19);
    p = __fma(z, p, 0x1.a01a01a02899dp-13);
    p = __fma(z, p, 0x1.11111111110a6p-7);
    p = __fma(z, p, 0x1.5555555555556p-3);
    return __fma(x * z, p, x);
  }
  if(ha >= 0x7ff00000u)
    return x + x;
  int k;
  const double y = __exp_split(__dmake(__dlo(x), ha), &k);
  const int k2 = 2 * k < 60 ? 2 * k : 60;
  const double v = __scale(y - __scale(__rcp_d(y), -k2), k - 1);
  return __dmake(__dlo(v), __dhi(v) | (hx & 0x80000000u));
}
// One way for all x and so for every thread of a wave: there is no cancellation.
inline double cosh(double x) restrict(cpu, amp) {
  const uint32_t ha = __dhi(x) & 0x7fffffffu;
  if(ha >= 0x7ff00000u)
    return x * x;
  int k;
  const double y = __exp_split(__dmake(__dlo(x), ha), &k);
  const int k2 = 2 * k < 60 ? 2 * k : 60;
  return __scale(y + __scale(__rcp_d(y), -k2), k - 1);
}
inline double tanh(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha < 0x3fe19999u) {
    const double z = x * x;
    double p = __fma(z, -0x1.47110a9d23144p-16, 0x1.5d745a15d9931p-14);
    p = __fma(z, p, -0x1.e96fc5ce94494p-13);
    p = __fma(z, p, 0x1.3483ae8dadbe5p-11);
    p = __fma(z, p, -0x1.7d8fd3ad126a1p-10);
    p = __fma(z, p, 0x1.d6d29b96df2b7p-9);
    p = __fma(z, p, -0x1.226e2f147acd2p-7);
    p = __fma(z, p, 0x1.664f485970a3fp-6);
    p = __fma(z, p, -0x1.ba1ba1b97d88ep-5);
    p = __fma(z, p, 0x1.111111111079fp-3);
    p = __fma(z, p, -0x1.555555555554fp-2);
    const double v = __fma(x * z, p, x);
    return __dmake(__dlo(v), __dhi(v) | (hx & 0x80000000u)); // -0 too
  }
  if(ha >= 0x40360000u) // |x| >= 22, inf; NaN
    return ha > 0x7ff00000u || (ha == 0x7ff00000u && __dlo(x) != 0u) ? x + x : __dmake(0u, 0x3ff00000u | (hx & 0x80000000u));
  int k;
  const double y = __exp_split(2.0 * __dmake(__dlo(x), ha), &k);
  const double v = 1.0 - 2.0 * __rcp_d(__dmake(__dlo(y), __dhi(y) + (static_cast<uint32_t>(k) << 20)) + 1.0);
  return __dmake(__dlo(v), __dhi(v) | (hx & 0x80000000u));
}
// Not musl's below 0.55: its t / (t + 2) of expm1 is less accurate there.
inline double __tanh_e(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha >= 0x3fe19999u)
    return __libm::tanh(x);
  const double z = x * x;
  double p = z * -0x1.47110a9d23144p-16 + 0x1.5d745a15d9931p-14;
  p = z * p + -0x1.e96fc5ce94494p-13;
  p = z * p + 0x1.3483ae8dadbe5p-11;
  p = z * p + -0x1.7d8fd3ad126a1p-10;
  p = z * p + 0x1.d6d29b96df2b7p-9;
  p = z * p + -0x1.226e2f147acd2p-7;
  p = z * p + 0x1.664f485970a3fp-6;
  p = z * p + -0x1.ba1ba1b97d88ep-5;
  p = z * p + 0x1.111111111079fp-3;
  p = z * p + -0x1.555555555554fp-2;
  const double v = (x * z) * p + x;
  return __dmake(__dlo(v), __dhi(v) | (hx & 0x80000000u)); // -0 too
}

// The rational approximations are musl's (fdlibm's).

// erf(x) - x for |x| < 0.84375.
inline double __erf_small(double x) restrict(cpu, amp) {
  const double z = x * x;
  const double r = __fma(
      z,
      __fma(z, __fma(z, __fma(z, -2.37630166566501626084e-05, -5.77027029648944159157e-03), -2.84817495755985104766e-02), -3.25042107247001499370e-01),
      1.28379167095512558561e-01);
  const double sq = __fma(
      z,
      __fma(
          z,
          __fma(z, __fma(z, __fma(z, -3.96022827877536812320e-06, 1.32494738004321644526e-04), 5.08130628187576562776e-03), 6.50222499887672944485e-02),
          3.97917223959155352819e-01),
      1.0);
  return x * __div_d(r, sq);
}
// R / S of musl's erfc for x >= 1/0.35, erfc x = e^(-x^2 - 0.5625 + R/S) / x, in sv = 1/x^2.
inline void __erfc_rs_big(double sv, double* r, double* q) restrict(cpu, amp) {
  *r = __fma(
      sv,
      __fma(
          sv,
          __fma(
              sv,
              __fma(sv, __fma(sv, __fma(sv, -4.83519191608651397019e+02, -1.02509513161107724954e+03), -6.37566443368389627722e+02), -1.60636384855821916062e+02),
              -1.77579549177547519889e+01),
          -7.99283237680523006574e-01),
      -9.86494292470009928597e-03);
  *q = __fma(
      sv,
      __fma(
          sv,
          __fma(
              sv,
              __fma(
                  sv,
                  __fma(sv, __fma(sv, __fma(sv, -2.24409524465858183362e+01, 4.74528541206955367215e+02), 2.55305040643316442583e+03), 3.19985821950859553908e+03),
                  1.53672958608443695994e+03),
              3.25792512996573918826e+02),
          3.03380607434824582924e+01),
      1.0);
}
// erfc(a) for 0.84375 <= a < 28.
inline double __erfc_mid(double a) restrict(cpu, amp) {
  if(a < 1.25) {
    const double sv = a - 1.0;
    const double p = __fma(
        sv,
        __fma(
            sv,
            __fma(
                sv,
                __fma(sv, __fma(sv, __fma(sv, -2.16637559486879084300e-03, 3.54783043256182359371e-02), -1.10894694282396677476e-01), 3.18346619901161753674e-01),
                -3.72207876035701323847e-01),
            4.14856118683748331666e-01),
        -2.36211856075265944077e-03);
    const double q = __fma(
        sv,
        __fma(
            sv,
            __fma(
                sv,
                __fma(sv, __fma(sv, __fma(sv, 1.19844998467991074170e-02, 1.36370839120290507362e-02), 1.26171219808761642112e-01), 7.18286544141962662868e-02),
                5.40397917702171048937e-01),
            1.06420880400844228286e-01),
        1.0);
    return (1.0 - 8.45062911510467529297e-01) - __div_d(p, q);
  }
  const double ra = __rcp_d(a), sv = ra * ra;
  double r, q;
  if(a < 2.857142857142857) {
    r = __fma(
        sv,
        __fma(
            sv,
            __fma(
                sv,
                __fma(
                    sv,
                    __fma(sv, __fma(sv, __fma(sv, -9.81432934416914548592e+00, -8.12874355063065934246e+01), -1.84605092906711035994e+02), -1.62396669462573470355e+02),
                    -6.23753324503260060396e+01),
                -1.05586262253232909814e+01),
            -6.93858572707181764372e-01),
        -9.86494403484714822705e-03);
    q = __fma(
        sv,
        __fma(
            sv,
            __fma(
                sv,
                __fma(
                    sv,
                    __fma(
                        sv,
                        __fma(sv, __fma(sv, __fma(sv, -6.04244152148580987438e-02, 6.57024977031928170135e+00), 1.08635005541779435134e+02), 4.29008140027567833386e+02),
                        6.45387271733267880336e+02),
                    4.34565877475229228821e+02),
                1.37657754143519042600e+02),
            1.96512716674392571292e+01),
        1.0);
  }
  else {
    __erfc_rs_big(sv, &r, &q);
  }
  const double c = __div_d(r, q) - 0.5625, xx = a * a, xl = __fma(a, a, -xx);
  const double ah = c - xx, al = ((-xx - ah) + c) - xl;
  double y;
  if(xx < 700.0) {
    y = __exp_dd32(ah, al);
  }
  else {
    int k;
    const double e = __exp_dd(ah, al, &k);
    y = __scale(e, k); // may round to a subnormal
  }
  return y * ra;
}
// One polynomial from a table, without branches: the inputs of a wave spread over the intervals
// would take every branch. Row 0 is P_0 of x + x P_0(x^2), the others erfc on [e_i, e_i + 1/4).
// clang-format off
inline constexpr double __erf_table[22 * 12] = {
    // |x| < 3/4: P_0(x^2)
    0x1.06eba8214db69p-3, -0x1.812746b037a45p-2, 0x1.ce2f21a0492aep-4, -0x1.b82ce31545d94p-6,
    0x1.565bcda7ee77p-8, -0x1.c02ddb435800ap-11, 0x1.f9a96ae16148dp-14, -0x1.f576d32d4d3c2p-17,
    0x1.c4bce43137d8ap-20, -0x1.d0ecd526d3222p-23, 0x1.ce6a0d46fceadp-25, -0x1.d276eece831e5p-27,
    // erfc(0.75 + u)
    0x1.27c6d14c5e341p-2, -0x1.492e42d78d276p-1, 0x1.edc564434d4d6p-2, -0x1.b6e85904e0ab6p-6,
    -0x1.349b5f1a4ef66p-3, 0x1.b42a3b6f826bbp-5, 0x1.b8440f8fcd125p-6, -0x1.2def0f7e30e7ap-6,
    -0x1.326781b0fd433p-9, 0x1.0c4a427821ea5p-8, -0x1.dde87fe0252c7p-12, -0x1.49f051326960fp-12,
    // erfc(1 + u)
    0x1.4226162fbddd5p-3, -0x1.a911f096fbc5p-2, 0x1.a911f096fd161p-2, -0x1.1b614b0fd02b1p-3,
    -0x1.1b614afab2e21p-4, 0x1.1b614a7992eaap-4, -0x1.2e460f54bad0bp-8, -0x1.f091319404347p-7,
    0x1.389d10a3435d4p-8, 0x1.f857f53e6bec4p-10, -0x1.62fad4c0df482p-10, 0x1.3d34494f1747p-13,
    // erfc(1.25 + u)
    0x1.3bcd133aa0ffcp-4, -0x1.e4652fadcb6bfp-3, 0x1.2ebf3dcc9f6b7p-2, -0x1.571d01c5ecbf5p-3,
    0x1.93a9a86ad94fep-8, 0x1.8281cc420f1b6p-5, -0x1.5cffd529aa3a3p-6, -0x1.db4fefd2f8a21p-9,
    0x1.7587698e50e0fp-8, -0x1.cf485c041bbb1p-11, -0x1.9be96aece81dap-11, 0x1.5f5161f3562b4p-12,
    // erfc(1.5 + u)
    0x1.15aaa8ec85205p-5, -0x1.e723726b824ecp-4, 0x1.6d5a95d0a33ecp-3, -0x1.1c2a02bf26075p-3,
    0x1.6d5a9612314dep-5, 0x1.e7235ba62ae55p-7, -0x1.3ca336c1953cep-6, 0x1.36bffc37c693bp-8,
    0x1.36cdbb7c2e656p-9, -0x1.c9610b6a93ecep-10, 0x1.7fc99595e7fa8p-13, 0x1.0153492900df5p-13,
    // erfc(1.75 + u)
    0x1.b4be201caa4b4p-7, -0x1.b055303221075p-5, 0x1.7a4a8a2bdef68p-4, -0x1.7148c3d60e057p-4,
    0x1.8a0da56c47138p-5, -0x1.b2227376bca5ap-8, -0x1.25b2bce05774p-7, 0x1.8d03c1a991be1p-8,
    -0x1.7c40c0a2ed315p-11, -0x1.def84e461737fp-11, 0x1.02f628eb885fcp-11, -0x1.41e06a848b889p-14,
    // erfc(2 + u)
    0x1.328f5ec350e66p-8, -0x1.529b9e8cf999p-6, 0x1.529b9e8cf6ae9p-5, -0x1.8b0ae3a3b4929p-5,
    0x1.1a2c595b499c1p-5, -0x1.ace73813c49c4p-7, -0x1.e1a05bf4eb0ecp-12, 0x1.baee08630fb48p-9,
    -0x1.a1a44a94e24bep-10, 0x1.e2785a2395726p-15, 0x1.03d9b7538494bp-12, -0x1.7b22f31ea23abp-14,
    // erfc(2.25 + u)
    0x1.7f713f9cc9783p-10, -0x1.d4143a9dfe89fp-8, 0x1.074b60f8dce76p-6, -0x1.63ef61e779a17p-6,
    0x1.38a9830dff11ep-6, -0x1.5d3b1334cc3e4p-7, 0x1.7cad07a9e607p-9, 0x1.5faa1884e05f4p-11,
    -0x1.067f91e5c76f1p-10, 0x1.8b93fbe977a65p-12, -0x1.4842df41f19a2p-17, -0x1.0c46b71cc11ap-15,
    // erfc(2.5 + u)
    0x1.aab859b20ac9ep-12, -0x1.1d83170fbf692p-9, 0x1.64e3dcd3ac905p-8, -0x1.119da0c401569p-7,
    0x1.1a89b96c21b24p-7, -0x1.90e80f706534ap-8, 0x1.6ecd63fa274a9p-9, -0x1.1c530920bdfb3p-11,
    -0x1.120daa20d600bp-12, 0x1.099ed79ff8c03p-12, -0x1.6efa6c3a5079ep-14, 0x1.5215546b91addp-17,
    // erfc(2.75 + u)
    0x1.a609f7584d32dp-14, -0x1.3360ccd23dc0ep-11, 0x1.a6a519a1198f9p-10, -0x1.69cf466d766c6p-9,
    0x1.ab0c2752f7c5cp-9, -0x1.69359811ff939p-9, 0x1.b27593c3f9296p-10, -0x1.52ba063d2c923p-11,
    0x1.760c4f57b2621p-14, 0x1.28197fcaa6146p-14, -0x1.c1efb3cc505edp-15, 0x1.ebc00549da6aap-17,
    // erfc(3 + u)
    0x1.729df6503423p-16, -0x1.2408e9ba335d7p-13, 0x1.b60d5e9760a71p-12, -0x1.9db74b200514ep-11,
    0x1.11c85b563bf25p-10, -0x1.0a7b5a3035c15p-10, 0x1.82f2c29990781p-11, -0x1.9995b695e0c16p-12,
    0x1.1b2a6d845d58cp-13, -0x1.f59683fc222efp-17, -0x1.add98d401279fp-17, 0x1.ae40355e8432fp-18,
    // erfc(3.25 + u)
    0x1.20c1303550f17p-18, -0x1.e9b5e8d00d8d3p-16, 0x1.8de3cd2929962p-14, -0x1.9aa489e85d6cp-13,
    0x1.2c7d5f4952dd5p-12, -0x1.490a5522189c2p-12, 0x1.1454d9cae19d2p-12, -0x1.648843da117f3p-13,
    0x1.56e6d5681fc86p-14, -0x1.ba7f5c9ae1b6ep-16, 0x1.e6142a994ad26p-19, 0x1.6bcd0afb50bedp-21,
    // erfc(3.5 + u)
    0x1.8ef2a9a18d85cp-21, -0x1.6a597219a9706p-18, 0x1.3d0e43d67df53p-16, -0x1.62ccea654b8bdp-15,
    0x1.1c077239152b6p-14, -0x1.586bb29ef023p-14, 0x1.46156b11b19f2p-14, -0x1.e82b6f935835ep-15,
    0x1.1f7b072960756p-15, -0x1.02191135e6035p-16, 0x1.42d63cedebc7fp-18, -0x1.abd49921baca5p-21,
    // erfc(3.75 + u)
    0x1.e87470e4f41fep-24, -0x1.d9371e2ff53c9p-21, 0x1.bba3ac4c8009fp-19, -0x1.0b6a7b065b89cp-17,
    0x1.d06f570fefadep-17, -0x1.3436ad4dd8b5ep-16, 0x1.4356d0176fd66p-16, -0x1.11051d6614f95p-16,
    0x1.74f5cbcd0b0bap-17, -0x1.964bffa9e36bbp-18, 0x1.4ab8bfc5f3538p-19, -0x1.38d14a974bdaap-21,
    // erfc(4 + u)
    0x1.08ddd13bd352bp-26, -0x1.10b1488ae4815p-23, 0x1.10b14889ad5bap-21, -0x1.603a52da2d919p-20,
    0x1.4980decaa8e2cp-19, -0x1.da5ebff8963p-19, 0x1.104e07511ed17p-18, -0x1.fd5052203f56ap-19,
    0x1.87acb3cb226d9p-19, -0x1.eab6284240756p-20, 0x1.d54ed31f2d0c7p-21, -0x1.07ae6c524bc06p-22,
    // erfc(4.25 + u)
    0x1.fcae93fb72dd8p-30, -0x1.155a090649663p-26, 0x1.26afa99306de9p-24, -0x1.95ea6f5366d34p-23,
    0x1.96ba68b6f39adp-22, -0x1.3b4605399a681p-21, 0x1.8861dec420ee4p-21, -0x1.912ae9b6ff39ap-21,
    0x1.54b914a9a6674p-21, -0x1.dbef59d5ec1bp-22, 0x1.fc33f1c3a7461p-23, -0x1.3a5926aba8fffp-24,
    // erfc(4.5 + u)
    0x1.b05cfe2e98aa7p-33, -0x1.f1e3523aeb0f8p-30, 0x1.180fde392cf45p-27, -0x1.99b865227bb5bp-26,
    0x1.b598b3d65a3afp-25, -0x1.6b1aa11ca9954p-24, 0x1.e6416c3151792p-24, -0x1.0d1ca4cb8266cp-23,
    0x1.f223ca66f17b7p-24, -0x1.7c97c0e25dee2p-24, 0x1.ba84ac84ff26p-25, -0x1.255c0bd35ad22p-26,
    // erfc(4.75 + u)
    0x1.4531410821fe1p-36, -0x1.8a61745e33a85p-33, 0x1.d453ba14a84e1p-31, -0x1.6a8ae99597b79p-29,
    0x1.9b015284e1134p-28, -0x1.6b41f8c0e73bfp-27, 0x1.0421d55b5e2ccp-26, -0x1.355ae703d2324p-26,
    0x1.34e5435cbd421p-26, -0x1.fd9112cadaa81p-27, 0x1.3d82913d35a48p-27, -0x1.bc5abd39c3f11p-29,
    // erfc(5 + u)
    0x1.b0c1a759f4a2bp-40, -0x1.13af4f042c621p-36, 0x1.589b229f87d6bp-34, -0x1.196d9dce9c077p-32,
    0x1.516d04c49a24fp-31, -0x1.3c4f491a7142fp-30, 0x1.e21045a74370ap-30, -0x1.32118599312aep-29,
    0x1.4725c7080c26ap-29, -0x1.20775b11d8911p-29, 0x1.7d1d72256cc3cp-30, -0x1.16c0c6c7a4805p-31,
    // erfc(5.25 + u)
    0x1.fd5f08ad24b72p-44, -0x1.5422ef5bb2d3ep-40, 0x1.be6dd9d1f6293p-38, -0x1.7f8a08ac17081p-36,
    0x1.e4caca1e8c58dp-35, -0x1.e03ede7e67c49p-34, 0x1.83bf3dded57c3p-33, -0x1.0586d6c8bf984p-32,
    0x1.295978e1e9d48p-32, -0x1.162a44c4e6bc4p-32, 0x1.827ee199d78bp-33, -0x1.257575276e52bp-34,
    // erfc(5.5 + u)
    0x1.09182b3264f27p-47, -0x1.72586107b301ep-44, 0x1.fd3984c492b6ap-42, -0x1.cb12d64d54fb3p-40,
    0x1.3100a258d2debp-38, -0x1.3e447c8dad9c4p-37, 0x1.0f44da8ad0918p-36, -0x1.830c299a02725p-36,
    0x1.d1a8284db715p-36, -0x1.cb57951b3be2bp-36, 0x1.4d8c2ac9a0133p-36, -0x1.05973ca4b6e2p-37,
    // erfc(5.75 + u)
    0x1.e7eea02e3ac04p-52, -0x1.63daf8aef4374p-48, 0x1.ff8ac46daeb96p-46, -0x1.e2d058cfbde67p-44,
    0x1.505cca7ee9b93p-42, -0x1.70adcae59c957p-41, 0x1.4aa925e988db3p-40, -0x1.f126905ab6c92p-40,
    0x1.3b0d1637baadcp-39, -0x1.460f28b0bc524p-39, 0x1.ec82cbe40eed2p-40, -0x1.8d672b14569e6p-41,
};
// clang-format on
inline double erf(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  const bool low = ha < 0x3fe80000u, big = ha >= 0x40180000u; // < 3/4, >= 6 (inf, NaN)
  const uint32_t sh = (0x411u - (ha >> 20)) & 31u; // 18 - e
  const int row = low ? 0 : big ? 21 : static_cast<int>(((ha & 0xfffffu) | 0x100000u) >> sh) - 2;
  const double a = __dmake(__dlo(x), ha), edge = __dmake(0u, ha & ~((1u << sh) - 1u));
  const double t = __fma(low ? x : 1.0, low ? x : big ? 0.0 : a, low || big ? 0.0 : -edge);
  const double* c = __erf_table + row * 12;
  double p = c[11];
  for(int j = 10; j >= 0; --j)
    p = __fma(p, t, c[j]);
  const double r = __fma(low ? x : big ? 0.0 : -1.0, p, low ? x : 1.0);
  const bool nan = ha > 0x7ff00000u || (ha == 0x7ff00000u && __dlo(x) != 0u);
  return nan ? x : __dmake(__dlo(r), __dhi(r) | (hx & 0x80000000u));
}
inline double erfc(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha < 0x3feb0000u) { // |x| < 0.84375
    if(ha < 0x3c700000u)
      return 1.0 - x;
    const double t = __erf_small(x);
    return (hx >> 31) || ha < 0x3fd00000u ? 1.0 - (x + t) : 0.5 - ((x - 0.5) + t);
  }
  if(ha >= 0x403c0000u) // |x| >= 28: 0 or 2; NaN
    return ha >= 0x7ff00000u && (ha > 0x7ff00000u || __dlo(x) != 0u) ? x + x : (hx >> 31 ? 2.0 : 0.0);
  const double y = __erfc_mid(__dmake(__dlo(x), ha));
  return hx >> 31 ? 2.0 - y : y;
}

inline bool __pos_normal(uint32_t hx) restrict(cpu, amp) {
  return hx - 0x00100000u < 0x7fe00000u;
}

// Brings the words of a positive subnormal number to those of 2^54 times it (*k = -54 / n, else 0),
// in integers as __ldexp_bits. False for zero, inf, NaN and negative numbers, which stay.
inline bool __normalize(uint32_t* h, uint32_t* l, int* k, int n) restrict(cpu, amp) {
  const uint32_t hx = *h, lx = *l;
  *k = 0;
  if(__pos_normal(hx))
    return true;
  const bool sub = ((hx < 0x00100000u) & ((hx | lx) != 0u)) != 0;
  const int s = hx ? __builtin_clz(hx | 1u) - 11 : __builtin_clz(lx | 1u) + 21, t = s & 31;
  const uint32_t a = s > 31 ? lx : hx, b = s > 31 ? 0u : lx;
  *h = sub ? ((a << t) | (b >> 1 >> (31 - t))) + (static_cast<uint32_t>(54 - s) << 20) : hx;
  *l = sub ? b << t : lx;
  *k = sub ? -54 / n : 0;
  return sub;
}

inline double __rsqrt_pos_normal(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  const int k = (static_cast<int>(hx >> 20) - 1023) >> 1;
  const double m = __dmake(__dlo(x), hx - (static_cast<uint32_t>(k) << 21));
  double y = static_cast<double>(__rsqf(static_cast<float>(m)));
  y = __fma(0.5 * y, __fma(-m, y * y, 1.0), y);
  const double sq = y * y, se = __fma(y, y, -sq);
  y = __fma(0.5 * y, __fma(-m, se, __fma(-m, sq, 1.0)), y);
  return __dmake(__dlo(y), __dhi(y) - (static_cast<uint32_t>(k) << 20));
}
inline double rsqrt(double x) restrict(cpu, amp) {
  uint32_t hx = __dhi(x), lx = __dlo(x);
  int k;
  const bool ok = __normalize(&hx, &lx, &k, 2);
  const uint32_t special = ((hx & 0x7fffffffu) | lx) == 0u ? hx | 0x7ff00000u : hx == 0x7ff00000u && lx == 0u ? 0u : 0x7ff80000u;
  const double y = __rsqrt_pos_normal(__dmake(lx, hx));
  return __dmake(ok ? __dlo(y) : 0u, ok ? __dhi(y) - (static_cast<uint32_t>(k) << 20) : special);
}
// sqrt(x) within an ulp for positive normal finite x; zero gives zero.
inline double __sqrt_pos(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  const int k = (static_cast<int>(hx >> 20) - 1023) >> 1;
  const double m = __dmake(__dlo(x), hx - (static_cast<uint32_t>(k) << 21));
  double y = static_cast<double>(__rsqf(static_cast<float>(m)));
  y = __fma(0.5 * y, __fma(-m, y * y, 1.0), y);
  const double s0 = m * y, s = __fma(0.5 * y, __fma(-s0, s0, m), s0);
  return x == 0.0 ? 0.0 : __dmake(__dlo(s), __dhi(s) + (static_cast<uint32_t>(k) << 20));
}
// To musl: zero, subnormal, inf and NaN operands, a outside [2^-1000, 2^976) and b below 2^-60 a.
inline double hypot(double x, double y) restrict(cpu, amp) {
  uint32_t ha = __dhi(x) & 0x7fffffffu, la = __dlo(x), hb = __dhi(y) & 0x7fffffffu, lb = __dlo(y);
  if(hb > ha || (hb == ha && lb > la)) {
    const uint32_t th = ha, tl = la;
    ha = hb, la = lb, hb = th, lb = tl;
  }
  if(ha - 0x01700000u >= 0x7cf00000u - 0x01700000u || hb < 0x00100000u || ha - hb >= (61u << 20))
    return __libm::hypot(x, y);
  const uint32_t sh = (ha & 0x7ff00000u) - 0x3ff00000u;
  const double a = __dmake(la, ha - sh), b = __dmake(lb, hb - sh);
  const double p = a * a, pe = __fma(a, a, -p), q = b * b, qe = __fma(b, b, -q);
  const double h = p + q, hl = (((p - h) + q) + qe) + pe;
  const double s0 = __sqrt_pos(h), hs = 0.5 * static_cast<double>(__rcpf(static_cast<float>(s0)));
  const double s = __fma(__fma(-s0, s0, h) + hl, hs, s0);
  return __dmake(__dlo(s), __dhi(s) + sh);
}
// x = 8^*k *m with *m in [1, 8) for positive normal x (its words ha, la); returns y ~ (*m)^(-1/3),
// *res = 1 - *m y^3.
inline double __rcbrt_core(uint32_t ha, uint32_t la, int* k, double* m, double* res) restrict(cpu, amp) {
  const int e = static_cast<int>(ha >> 20) - 1023;
  *k = ((e + 3000) * 0x5556 >> 16) - 1000; // floor(e / 3)
  const double mv = __dmake(la, ha - (static_cast<uint32_t>(*k * 3) << 20));
  const float mf = static_cast<float>(mv);
  float rf;
  const float yf = __rcbrtf_core(mf, &rf);
  double y = static_cast<double>(__madf(yf * (1.0f / 3.0f), rf, yf));
  y = __fma(y * (1.0 / 3.0), __fma(-mv, y * y * y, 1.0), y);
  const double sq = y * y, se = __fma(y, y, -sq), t = sq * y, te = __fma(sq, y, -t) + se * y;
  *res = __fma(-mv, te, __fma(-mv, t, 1.0));
  *m = mv;
  return y;
}
inline double rcbrt(double x) restrict(cpu, amp) {
  const uint32_t sign = __dhi(x) & 0x80000000u;
  uint32_t ha = __dhi(x) & 0x7fffffffu, la = __dlo(x);
  int k0, k;
  const bool ok = __normalize(&ha, &la, &k0, 3);
  const uint32_t special = (ha | la) == 0u ? 0x7ff00000u : ha == 0x7ff00000u && la == 0u ? 0u : 0x7ff80000u;
  double m, r;
  const double y = __rcbrt_core(ha, la, &k, &m, &r);
  const double v = __fma(y * (1.0 / 3.0), r, y);
  return __dmake(ok ? __dlo(v) : 0u, (ok ? __dhi(v) - (static_cast<uint32_t>(k + k0) << 20) : special) | sign);
}
inline double cbrt(double x) restrict(cpu, amp) {
  const uint32_t sign = __dhi(x) & 0x80000000u;
  uint32_t ha = __dhi(x) & 0x7fffffffu, la = __dlo(x);
  int k0, k;
  const bool ok = __normalize(&ha, &la, &k0, 3);
  double m, r;
  const double y = __rcbrt_core(ha, la, &k, &m, &r);
  const double sq = y * y, se = __fma(y, y, -sq), c = m * sq, ce = __fma(m, sq, -c) + m * se;
  const double v = c + __fma(c * (2.0 / 3.0), r, ce);
  return __dmake(ok ? __dlo(v) : la, (ok ? __dhi(v) + (static_cast<uint32_t>(k + k0) << 20) : ha) | sign);
}

// b below 2^-30 a is dropped, as its square shows no more than half an ulp.
inline float hypotf(float x, float y) restrict(cpu, amp) {
  const uint32_t ux = asuint(x) & 0x7fffffffu, uy = asuint(y) & 0x7fffffffu;
  const uint32_t ua = ux > uy ? ux : uy, ub = ux > uy ? uy : ux;
  int k, kb;
  const uint32_t ma = __sig_exp(ua, &k), mb = __sig_exp(ub, &kb);
  if(ua >= 0x7f800000u || kb < -149) // inf (even with NaN), NaN, a zero operand
    return ux == 0x7f800000u || uy == 0x7f800000u ? __builtin_inff() : ua > 0x7f800000u ? x + y : asfloat(ua);
  const float as = asfloat(ma), bs = asfloat(kb - k < -30 ? 0u : mb - (static_cast<uint32_t>(k - kb) << 23));
  float al, bl, se, rl;
  const float ah = __two_sqrf(as, &al), bh = __two_sqrf(bs, &bl);
  const float sh = __fast_two_sumf(ah, bh, &se), sl = se + al + bl;
  const float r = __sqrtf(sh), rh = __two_sqrf(r, &rl);
  const float v = __madf(((sh - rh) - rl + sl) * 0.5f, __rcpf(r), r);
  return k < -126 ? __tinyf(v, k) : __scalef(v, k);
}

// s in [2^-100, 2^127] keeps the residual normal in float. Slower on WARP: checking s by its high
// word, and the correction in double.
inline float __hypotf_e(float x, float y) restrict(cpu, amp) {
  const double dx = x, dy = y, x2 = dx * dx, y2 = dy * dy; // separate statements: not contracted
  const double s = x2 + y2;
  if(! (s >= 0x1p-100 && s <= 0x1p127))
    return hypotf(x, y);
  const float r = __sqrtf(static_cast<float>(s));
  const double rd = r, r2 = rd * rd;
  const float e = static_cast<float>(s - r2);
  return r + e * (0.5f * __rcpf(r));
}

// erf^-1(x) = y + *yl for |x| <= 1/2.
inline float __erfinvf_small(float x, float* yl) restrict(cpu, amp) {
  *yl = 0.0f;
  if(__builtin_fabsf(x) < 0x1p-60f) { // sqrt(pi)/2 x; the step's terms would flush to zero
    const float xs = __up64f(x), v = __scaledownf(__madf(xs, 0x1.c5bf8ap-1f, xs * -0x1.c96212p-26f), -64);
    return asfloat(asuint(v) | asuint(x) & 0x80000000u); // -0 too
  }
  const float z = x * x;
  float p = __madf(z, 0x1.0ce29ap-3f, 0x1.eac0acp-4f);
  p = __madf(z, p, 0x1.dc005ap-3f);
  p = __madf(z, p, 0x1.c5bf1ap-1f);
  const float y = x * p;
  const float g = (y - x) + __erff_tail(y);
  const float d = 0x1.20dd76p+0f * __exp_ff(-y * y, 0.0f);
  const float dy = __divf(g, __madf(y, g, d)), v = y - dy;
  *yl = (y - v) - dy;
  return v;
}
// erfc^-1(q) = y + *yl for 0 < q <= 1/2, subnormal q included. y starts from Winitzki's estimate.
// The steps are on erfc(y) / q - 1, relative, so that nothing underflows for tiny q.
inline float __erfcinvf_tail(float q, float* yl) restrict(cpu, amp) {
  const uint32_t uq = asuint(q);
  const float l = logf(uq < 0x00800000u ? asfloat(uq << 1) : q * (2.0f - q)), t = __madf(0.5f, l, 4.3307467f);
  float y = __sqrtf(__sqrtf(__madf(t, t, -6.8027211f * l)) - t), dy = 0.0f;
  int kq;
  const float qm = asfloat(__sig_exp(uq, &kq)), rq = __rcpf(qm);
  float y0 = y;
  for(int i = 0; i < 2; ++i) {
    float s, se, eh;
    int k;
    __erfcf_core(y, 0.0f, &s, &se, &eh, &k);
    const float sc = __scalef(1.0f, k - kq);
    const float g = __madf(s, sc, -qm) + se * sc, d = -0x1.20dd76p+0f * eh * sc;
    dy = __divf(g, __madf(y, g, d));
    y0 = y;
    y -= dy;
  }
  *yl = (y0 - y) - dy;
  return y;
}
inline float erfinvf(float x) restrict(cpu, amp) {
  const float a = __builtin_fabsf(x);
  if(! (a < 1.0f))
    return a == 1.0f ? asfloat(0x7f800000u | asuint(x) & 0x80000000u) : __builtin_nanf("");
  float yl;
  if(a <= 0.5f)
    return __erfinvf_small(x, &yl);
  const float y = __erfcinvf_tail(1.0f - a, &yl);
  return asfloat(asuint(y) | asuint(x) & 0x80000000u);
}
inline float erfcinvf(float q) restrict(cpu, amp) {
  if(asuint(q) - 1u >= 0x3fffffffu) // inf at 0, -inf at 2, NaN beyond and for NaN
    return asuint(q) == 0x40000000u                                                ? -__builtin_inff() :
           ((asuint(q) > 0x80000000u) | ((asuint(q) & 0x7fffffffu) > 0x40000000u)) ? __builtin_nanf("") :
                                                                                     __builtin_inff();
  float yl;
  if(q >= 0.5f && q <= 1.5f)
    return __erfinvf_small(1.0f - q, &yl);
  const float y = __erfcinvf_tail(q < 1.0f ? q : 2.0f - q, &yl);
  return q < 1.0f ? y : -y;
}
inline float probitf(float p) restrict(cpu, amp) {
  const uint32_t ap = asuint(p) & 0x7fffffffu;
  const float q = ap < 0x00800000u ? asfloat(ap << 1 | (asuint(p) & 0x80000000u)) : 2.0f * p;
  if(asuint(q) - 1u >= 0x3fffffffu)
    return -erfcinvf(q);
  float yl, pe, y;
  if(q >= 0.5f && q <= 1.5f) {
    y = __erfinvf_small(1.0f - q, &yl);
  }
  else {
    y = __erfcinvf_tail(q < 1.0f ? q : 2.0f - q, &yl);
    if(q > 1.0f)
      y = -y, yl = -yl;
  }
  const float h = __two_prodf(-0x1.6a09e6p+0f, y, &pe);
  return h + (pe + __madf(-0x1.6a09e6p+0f, yl, -0x1.9fcef4p-25f * y));
}

// (atan(u) - u) / u^3 for |u| <= tan(pi/8), from z = u^2.
inline double __atan_poly(double z) restrict(cpu, amp) {
  double p = __fma(z, -0x1.a93b79912e2e1p-7, 0x1.e51a4fc82500cp-6);
  p = __fma(z, p, -0x1.4c2eb280ee2eap-5);
  p = __fma(z, p, 0x1.817ae2142db03p-5);
  p = __fma(z, p, -0x1.ae890c786501p-5);
  p = __fma(z, p, 0x1.e1d2a1ebc5fcep-5);
  p = __fma(z, p, -0x1.11108cc60c0ebp-4);
  p = __fma(z, p, 0x1.3b13aaf8a8669p-4);
  p = __fma(z, p, -0x1.745d17126e8e7p-4);
  p = __fma(z, p, 0x1.c71c71c60cb82p-4);
  p = __fma(z, p, -0x1.2492492490a0ap-3);
  p = __fma(z, p, 0x1.999999999997p-3);
  return __fma(z, p, -0x1.5555555555555p-2);
}
// b = 0 up to about tan(pi/8), pi/4 up to about tan(3pi/8), pi/2 above; one reciprocal for the
// three.
inline double atan(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha < 0x3e400000u) // |x| < 2^-27
    return x;
  if(ha >= 0x44100000u) // |x| >= 2^66: +-pi/2; NaN
    return x != x ? x + x : __dmake(0x54442d18u, 0x3ff921fbu | (hx & 0x80000000u));
  const double a = __dmake(__dlo(x), ha);
  const bool mid = ha >= 0x3fda8279u, high = ha >= 0x4003504fu;
  const double am = a - 1.0, ap = a + 1.0, aml = a - (am + 1.0), apl = a - (ap - 1.0);
  const double n = high ? -1.0 : mid ? am : a, nl = mid && ! high ? aml : 0.0;
  const double d = high ? a : mid ? ap : 1.0, dl = mid && ! high ? apl : 0.0;
  const double r = __rcp_d(d), uh = n * r, ul = (__fma(-uh, d, n) + __fma(-uh, dl, nl)) * r;
  const double z = uh * uh, v = __fma(uh * z, __atan_poly(z), ul);
  const double bh = high ? 0x1.921fb54442d18p+0 : mid ? 0x1.921fb54442d18p-1 : 0.0;
  const double bl = high ? 0x1.1a62633145c07p-54 : mid ? 0x1.1a62633145c07p-55 : 0.0;
  const double h = bh + uh, y = h + (((bh - h) + uh) + (bl + v));
  return __dmake(__dlo(y), __dhi(y) | (hx & 0x80000000u));
}
inline double atan2(double y, double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), hy = __dhi(y), ax = hx & 0x7fffffffu, ay = hy & 0x7fffffffu;
  const uint32_t lx = __dlo(x), ly = __dlo(y);
  const bool swap = ay > ax || (ay == ax && ly > lx), neg = hx >> 31;
  const uint32_t ah = swap ? ay : ax, al = swap ? ax : ay, eh = ah >> 20, el = al >> 20;
  uint32_t Hh = (ah & 0x000fffffu) | 0x40000000u, Hl = swap ? ly : lx;
  uint32_t Lh = al + ((1024u - eh) << 20), Ll = swap ? lx : ly;
  int down = 0; // L is 2^down too large; only K = 0 shows it
  if(__keep_branch(eh - 1u >= 0x7feu || el == 0u || eh - el > 1000u)) {
    uint32_t hh = ah, lh = al;
    int kh, kl;
    __normalize(&hh, &Hl, &kh, 1);
    __normalize(&lh, &Ll, &kl, 1);
    const int gap = static_cast<int>(hh >> 20) + kh - static_cast<int>(lh >> 20) - kl, kept = gap > 200 ? 200 : gap;
    const bool high = eh == 0x7ffu, nan = high & (((ah & 0x000fffffu) | Hl) != 0u);
    const bool both = high & (el == 0x7ffu), zero = high | ((lh | Ll) == 0u);
    down = zero ? 0 : gap - kept;
    Hl = high ? 0u : Hl;
    Hh = nan ? 0x7ff80000u : (hh & 0x000fffffu) | 0x40000000u;
    Ll = zero ? 0u : Ll;
    Lh = both ? 0x40000000u : zero ? 0u : (lh & 0x000fffffu) | static_cast<uint32_t>(1024 - kept) << 20;
  }
  const double __h = __dmake(Hl, Hh), __l = __dmake(Ll, Lh);
  const bool mid = ! (__dhi(__fma(-0x1.a827999fcef32p-2, __h, __l)) >> 31); // t >= tan(pi/8)
  const double m = __l - __h, ml = __l - (m + __h), p = __l + __h, pl = __l - (p - __h);
  const double n = mid ? m : __l, nl = mid ? ml : 0.0, d = mid ? p : __h, dl = mid ? pl : 0.0;
  const double r = __rcp_d(d), uh = n * r, ul = (__fma(-uh, d, n) + __fma(-uh, dl, nl)) * r;
  const double z = uh * uh, v = __fma(uh * z, __atan_poly(z), ul);
  const double kh = mid ? (neg ? 0x1.2d97c7f3321d2p+1 : 0x1.921fb54442d18p-1) : swap ? 0x1.921fb54442d18p+0 : neg ? 0x1.921fb54442d18p+1 : 0.0;
  const double kl = mid ? (neg ? 0x1.a79394c9e8a0ap-54 : 0x1.1a62633145c07p-55) : swap ? 0x1.1a62633145c07p-54 : neg ? 0x1.1a62633145c07p-53 : 0.0;
  const bool minus = swap != neg;
  const double sh = minus ? -uh : uh, sv = minus ? -v : v;
  const double h = kh + sh;
  double w = h + (((kh - h) + sh) + (kl + sv));
  if(__keep_branch(down > 0 && ! swap && ! neg))
    w = __ldexp_bits(w, -down);
  return __dmake(__dlo(w), __dhi(w) ^ (hy & 0x80000000u));
}
// (asin(t) - t) / t^3 for |t| <= 1/2, from z = t^2.
inline double __asin_poly(double z) restrict(cpu, amp) {
  double p = __fma(z, 0x1.0b4b4199a5086p-5, -0x1.580cb2c71086p-6);
  p = __fma(z, p, 0x1.63a7d1f31df78p-6);
  p = __fma(z, p, 0x1.e5cdc1b83bb35p-9);
  p = __fma(z, p, 0x1.613f5dd08f38dp-7);
  p = __fma(z, p, 0x1.7584fecafb92ep-7);
  p = __fma(z, p, 0x1.ca1f9ff019478p-7);
  p = __fma(z, p, 0x1.1c49ef82a876ap-6);
  p = __fma(z, p, 0x1.6e8bdeede8eabp-6);
  p = __fma(z, p, 0x1.f1c71a9463e0ep-6);
  p = __fma(z, p, 0x1.6db6db72142fdp-5);
  p = __fma(z, p, 0x1.333333332e101p-4);
  return __fma(z, p, 0x1.5555555555577p-3);
}
inline double __asin_core(double a, bool big, double* tl, double* v) restrict(cpu, amp) {
  double t = a, z = a * a;
  *tl = 0.0;
  if(big) {
    z = 0.5 * (1.0 - a);
    const double r = z > 0.0 ? __rsqrt_pos_normal(z) : 0.0;
    t = z * r;
    *tl = __fma(-t, t, z) * (0.5 * r);
  }
  *v = t * z * __asin_poly(z);
  return t;
}
inline double __asin_combine(double lead, double lead_lo, double coef, double t, double tl, double v) restrict(cpu, amp) {
  const double ct = coef * t, h = lead + ct;
  return h + (((lead - h) + ct) + __fma(coef, tl + v, lead_lo));
}
inline double asin(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha < 0x3e400000u) // |x| < 2^-27
    return x;
  if(ha >= 0x3ff00000u) // |x| >= 1: +-pi/2 at 1, NaN beyond
    return ha == 0x3ff00000u && __dlo(x) == 0u ? __dmake(0x54442d18u, 0x3ff921fbu | (hx & 0x80000000u)) : __builtin_nan("");
  const double a = __dmake(__dlo(x), ha);
  const bool big = ha >= 0x3fe00000u;
  double tl, v;
  const double t = __asin_core(a, big, &tl, &v);
  const double y = __asin_combine(big ? 0x1.921fb54442d18p+0 : 0.0, big ? 0x1.1a62633145c07p-54 : 0.0, big ? -2.0 : 1.0, t, tl, v);
  return __dmake(__dlo(y), __dhi(y) | (hx & 0x80000000u));
}
inline double acos(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha >= 0x3ff00000u) // |x| >= 1: 0 at 1, pi at -1, NaN beyond
    return ha == 0x3ff00000u && __dlo(x) == 0u ? (hx >> 31 ? 0x1.921fb54442d18p+1 + 0x1.1a62633145c07p-53 : 0.0) : __builtin_nan("");
  const double a = __dmake(__dlo(x), ha);
  const bool big = ha >= 0x3fe00000u, neg = hx >> 31;
  double tl, v;
  const double t = __asin_core(a, big, &tl, &v);
  const double lead = big ? (neg ? 0x1.921fb54442d18p+1 : 0.0) : 0x1.921fb54442d18p+0;
  const double lead_lo = big ? (neg ? 0x1.1a62633145c07p-53 : 0.0) : 0x1.1a62633145c07p-54;
  const double coef = big ? (neg ? -2.0 : 2.0) : (neg ? 1.0 : -1.0);
  return __asin_combine(lead, lead_lo, coef, t, tl, v);
}

// Above 708 e^x itself, as 2^m may not fit.
inline double expm1(double x) restrict(cpu, amp) {
  const uint32_t ha = __dhi(x) & 0x7fffffffu;
  if(ha < 0x3fd62e42u) { // |x| < 0.3466
    double p = __fma(x, 0x1.1ee88a4602747p-29, 0x1.af5e6aaccd553p-26);
    p = __fma(x, p, 0x1.27e53625cac15p-22);
    p = __fma(x, p, 0x1.71ddf8842a561p-19);
    p = __fma(x, p, 0x1.a01a017bcbb44p-16);
    p = __fma(x, p, 0x1.a01a01afd1ef4p-13);
    p = __fma(x, p, 0x1.6c16c16c1f06p-10);
    p = __fma(x, p, 0x1.111111110f6dep-7);
    p = __fma(x, p, 0x1.555555555553fp-5);
    p = __fma(x, p, 0x1.5555555555559p-3);
    p = __fma(x, p, 0.5);
    return ha < 0x3c900000u ? x : __fma(x * x, p, x);
  }
  if(ha >= 0x40862000u && ! (__dhi(x) >> 31)) // x >= 708, +inf, NaN
    return exp(x);
  const double xc = x < -40.0 ? -40.0 : x;
  const double t = __fma(xc, 0x1.71547652b82fep+5, 0x1.8p52), kf = t - 0x1.8p52;
  const double r = __fma(-kf, 0x1.abc9e3b39803fp-61, __fma(-kf, 0x1.62e42fefa39efp-6, xc));
  double p = __fma(r, 0x1.6c1642bed3f52p-10, 0x1.11115b7e1539ep-7);
  p = __fma(r, p, 0x1.555555558fd44p-5);
  p = __fma(r, p, 0x1.5555555548f6ap-3);
  p = __fma(r, p, 0x1.fffffffffffffp-2);
  const double q = __fma(r * r, p, r);
  const int k = static_cast<int>(__dlo(t)), j = (k & 31) * 2;
  const uint32_t m = static_cast<uint32_t>(k >> 5) << 20;
  const double th = __exp2_32[j], tl = __exp2_32[j + 1];
  const double ah = __dmake(__dlo(th), __dhi(th) + m), al = __dmake(__dlo(tl), tl == 0.0 ? 0u : __dhi(tl) + m);
  const double d = ah - 1.0, bb = d - ah, de = (ah - (d - bb)) + (-1.0 - bb);
  return d + (de + __fma(ah, q, __fma(al, q, al)));
}
// k = round(x / ln2) for every argument: musl's cases for k = 0 and +-1 give the same hi and lo.
inline double __expm1_e(double x) restrict(cpu, amp) {
  namespace __e = __libm::_expm1;
  if((__dhi(x) & 0x7fffffffu) >= 0x4043687Au)
    return __libm::expm1(x);
  const double u = __e::invln2 * x; // separate statements: not contracted
  const double tk = u + 0x1.8p52, kt = tk - 0x1.8p52, th = kt * __e::ln2_hi, lo = kt * __e::ln2_lo;
  const double hi = x - th, xr = hi - lo, c = (hi - xr) - lo;
  const int k = static_cast<int>(__dlo(tk));
  const double hfx = 0.5 * xr, hxs = xr * hfx;
  double r1 = hxs * __e::__q5;
  r1 = (r1 + __e::__q4) * hxs;
  r1 = (r1 + __e::__q3) * hxs;
  r1 = (r1 + __e::__q2) * hxs;
  r1 = (r1 + __e::__q1) * hxs;
  r1 = 1.0 + r1;
  const double rh = r1 * hfx, t = 3.0 - rh, xt = xr * t, den = 6.0 - xt;
  const double q0 = static_cast<double>(__rcpf(static_cast<float>(den)));
  const double d0 = den * q0, q1 = q0 * (2.0 - d0), d1 = den * q1, q = q1 * (2.0 - d1);
  const double nq = (r1 - t) * q, e0 = hxs * nq;
  const double ec = e0 - c, xe = xr * ec, e = (xe - c) - hxs;
  const double twopk = __dmake(0u, static_cast<uint32_t>(0x3ff + k) << 20);
  const double twomk = __dmake(0u, static_cast<uint32_t>(0x3ff - k) << 20);
  const double y0 = xr - e;
  const double ym1 = 0.5 * (xr - e) - 0.5;
  const double yp1 = xr < -0.25 ? -2.0 * (e - (xr + 0.5)) : 1.0 + 2.0 * (xr - e);
  const double yout = (xr - e + 1.0) * twopk - 1.0;
  const double y20 = (xr - e + (1.0 - twomk)) * twopk;
  const double y56 = (xr - (e + twomk) + 1.0) * twopk;
  return k == 0 ? y0 : k == -1 ? ym1 : k == 1 ? yp1 : k < 0 ? yout : k < 20 ? y20 : y56;
}

// log1p(x + d) for d below an ulp of x; d is zero unless has_d.
inline double __log1p_d(double x, double d, bool has_d) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  if(ha < 0x3e200000u) // |x| < 2^-29
    return __fma(-0.5 * x, x, x);
  if(hx >> 31 ? ha <= 0x3fb00000u : ha < 0x3fb09000u) { // x in [-2^-4, 0x1.09p-4)
    double lo;
    const double hi = __log1p_near_parts(x, &lo);
    return (has_d ? lo + d * (1.0 - x) : lo) + hi;
  }
  if(! (x > -1.0) || ha >= 0x43400000u) // x <= -1, |x| >= 2^53, inf, NaN
    return x == -1.0 ? -__builtin_inf() : x < -1.0 || x != x ? __builtin_nan("") + x * 0.0 : log(x);
  const double u = 1.0 + x, c = x - (u - 1.0), r = static_cast<double>(__rcpf(static_cast<float>(u)));
  double lo;
  const double hi = __log_parts(u, &lo);
  return (lo + (has_d ? c + d : c) * __fma(-u, r, 2.0) * r) + hi;
}
inline double log1p(double x) restrict(cpu, amp) {
  return __log1p_d(x, 0.0, false);
}
inline double asinh(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  const double a = __dmake(__dlo(x), ha);
  double y;
  if(ha >= 0x41900000u) // |x| >= 2^26, inf, NaN
    y = log(a) + 0.693147180559945309417232121458176568;
  else if(ha >= 0x3e500000u) // |x| >= 2^-26: one way for every thread
    y = log1p(a + __div_d(a * a, __sqrt_pos(__fma(a, a, 1.0)) + 1.0));
  else
    return x;
  return __dmake(__dlo(y), __dhi(y) | (hx & 0x80000000u));
}
inline double acosh(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  if(hx < 0x3ff00000u || hx >= 0x80000000u) // x < 1 (negative included)
    return __builtin_nan("");
  if(hx < 0x40000000u) { // x < 2
    const double t = x - 1.0, wh = __fma(t, t, 2.0 * t), wl = __fma(t, t, 2.0 * t - wh);
    const double q = __sqrt_pos(wh), ql = (__fma(-q, q, wh) + wl) * (0.5 * static_cast<double>(__rcpf(static_cast<float>(q))));
    const double sh = q + t, sl = (t - (sh - q)) + ql;
    return __log1p_d(sh, sl, true);
  }
  if(hx < 0x41b00000u) // x < 2^28: the sum within an ulp
    return log(x + __sqrt_pos(__fma(x, x, -1.0)));
  return log(x) + 0.693147180559945309417232121458176568;
}
// Below 2 not musl's acosh, which drops the rounding errors of the argument and is less accurate
// there.
inline double __acosh_e(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x);
  if(hx < 0x3ff00000u || hx >= 0x80000000u) // x < 1 (negative included)
    return __builtin_nan("");
  const bool low = hx < 0x40000000u, far_x = hx >= 0x41900000u; // x < 2, x >= 2^26 (inf, NaN)
  const double t = x - 1.0, d = 2.0 * t;
  double p, pe, qq, qe;
  __libm::__two_prod(t, t, &p, &pe);
  const double wh = d + p, wl = ((d - wh) + p) + pe, q = sqrt(low ? wh : x * x - 1.0);
  if(! low) {
    const double y = __libm::log(far_x ? x : 2.0 * x - 1.0 / (x + q));
    return far_x ? y + 0.693147180559945309417232121458176568 : y;
  }
  __libm::__two_prod(q, q, &qq, &qe);
  const double ql = (((wh - qq) - qe) + wl) * (0.5 * static_cast<double>(__rcpf(static_cast<float>(q))));
  const double sh = q + t, sl = (t - (sh - q)) + ql;
  return __libm::log1p(sh) + (t == 0.0 ? 0.0 : sl * static_cast<double>(__rcpf(static_cast<float>(1.0 + sh))));
}
inline double atanh(double x) restrict(cpu, amp) {
  const uint32_t hx = __dhi(x), ha = hx & 0x7fffffffu;
  const double a = __dmake(__dlo(x), ha);
  if(ha < 0x3df00000u) // |x| < 2^-32
    return x;
  // One way for every thread (musl takes 2a + 2a^2/(1 - a) below 1/2).
  const double d = 1.0 - a, dl = (1.0 - d) - a, q = a * __rcp_d(d);
  const double rd = static_cast<double>(__rcpf(static_cast<float>(d)));
  const double ql = (__fma(-q, d, a) - q * dl) * rd;
  const bool in = ha < 0x3ff00000u;
  const double t = in ? 2.0 * q : a == 1.0 ? __builtin_inf() : __builtin_nan("");
  const double c = 2.0 * ql * static_cast<double>(__rcpf(static_cast<float>(1.0 + t)));
  const double y = 0.5 * (log1p(t) + (in ? c : 0.0));
  return __dmake(__dlo(y), __dhi(y) | (hx & 0x80000000u));
}

inline double phi(double x) restrict(cpu, amp) {
  if(! ((__dhi(x) & 0x7fffffffu) < 0x40440000u)) // |x| >= 40 (0 or 1 in double), NaN
    return x != x ? x : x > 0.0 ? 1.0 : 0.0;
  const double z = x * -0x1.6a09e667f3bcdp-1;
  const double dz = __fma(x, -0x1.6a09e667f3bcdp-1, -z) + x * 0x1.bdd3413b26456p-55;
  return 0.5 * (erfc(z) - dz * 0x1.20dd750429b6dp+0 * exp(-z * z));
}
// The y > 0 with erf(y) = a (0 < a <= 1/2) or, with complement, erfc(y) = a (2^-126 <= a < 1/2), by
// one step from an estimate y within about 2^-23 of it.
inline double __erfinv_halley(double y, double a, bool complement) restrict(cpu, amp) {
  const double g = (complement ? erfc(y) : erf(y)) - a;
  int k;
  const double d = (complement ? -0x1.20dd750429b6dp+0 : 0x1.20dd750429b6dp+0) * __exp_mid(-y * y, &k); // y < 9.3
  return d == 0.0 ? y : y - g / __fma(y, g, d);
}
// The y with erfc(y) = a for 0 < a < 2^-126, subnormal a included. Newton steps on log erfc(y) -
// log a, where nothing underflows. h' leaves out terms that move it by 2^-25 at most: the steps
// stay quadratic.
inline double __erfcinv_tiny(double a) restrict(cpu, amp) {
  const bool sub = __dhi(a) < 0x00100000u;
  double lal;
  const double l0 = __log_ext(sub ? a * 0x1p64 : a, &lal);
  const double lah = sub ? l0 - 64.0 * 0x1.62e42ffp-1 : l0;
  lal += sub ? 64.0 * 0x1.718432a1b0e26p-35 : 0.0;
  const float l = static_cast<float>(-lah);
  double y = static_cast<double>(__sqrtf(__madf(-0.5f, logf(0x1.921fb6p+1f * l), l)));
#pragma clang loop unroll(disable)
  for(int i = 0; i < 3; ++i) {
    const double ra = __rcp_d(y), sv = ra * ra;
    double r, q, lyl;
    __erfc_rs_big(sv, &r, &q);
    const double c = __div_d(r, q) - 0.5625, lyh = __log_ext(y, &lyl);
    const double yy = y * y, yl = __fma(y, y, -yy);
    const double h = (-yy - lah) + ((c - lyh) - (yl + lal + lyl));
    const double dh = __fma(__fma(-2.5, sv, 1.0), sv * ra, -__fma(2.0, y, ra));
    y -= h * __rcp_d(dh);
  }
  return y;
}
inline double __erfinv_solve(double a, bool complement) restrict(cpu, amp) {
  if(complement && a < 0x1p-126)
    return __erfcinv_tiny(a);
  const float af = static_cast<float>(a);
  float yl;
  const float yf = complement ? __erfcinvf_tail(af, &yl) : __erfinvf_small(af, &yl);
  return __erfinv_halley(static_cast<double>(yf) + static_cast<double>(yl), a, complement);
}
inline double erfinv(double x) restrict(cpu, amp) {
  if(! (x >= -1.0 && x <= 1.0))
    return __builtin_nan("");
  const double a = __builtin_fabs(x);
  if(a == 1.0)
    return x > 0.0 ? __builtin_inf() : -__builtin_inf();
  if(a == 0.0)
    return x;
  const bool complement = a > 0.5;
  const double y = __erfinv_solve(complement ? 1.0 - a : a, complement);
  return x < 0.0 ? -y : y;
}
inline double erfcinv(double q) restrict(cpu, amp) {
  if(! (q >= 0.0 && q <= 2.0))
    return __builtin_nan("");
  if(q == 0.0)
    return __builtin_inf();
  if(q == 2.0)
    return -__builtin_inf();
  const bool mid = q >= 0.5 && q <= 1.5;
  const double x = 1.0 - q, c = q < 1.0 ? q : 2.0 - q;
  const double y = __erfinv_solve(mid ? __builtin_fabs(x) : c, ! mid);
  return (mid ? x < 0.0 : q > 1.0) ? -y : y;
}
// (0 - the product, so that probit(1/2) is +0.)
inline double probit(double p) restrict(cpu, amp) {
  return 0.0 - 0x1.6a09e667f3bcdp+0 * erfcinv(2.0 * p);
}
// nanoha_libm_extra.h's Halley steps do not resolve erfc's subnormal values: q below 2^-126 takes
// __erfcinv_tiny (rare, dfma or not). erfinv needs no such case, as its a = 1 - |x| is 2^-53 at
// least.
inline double __erfcinv_e(double q) restrict(cpu, amp) {
  return q > 0.0 && q < 0x1p-126 ? __erfcinv_tiny(q) : __libm::erfcinv(q);
}
inline double __probit_e(double p) restrict(cpu, amp) {
  return 0.0 - 0x1.6a09e667f3bcdp+0 * __erfcinv_e(2.0 * p);
}

}  // namespace __fast
}  // namespace details
}  // namespace Concurrency
