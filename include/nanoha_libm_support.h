// DXBC has no 64-bit integers, so uint64_t and int64_t are pairs of 32-bit words.
#ifndef _NANOHA_LIBM_SUPPORT_H
#define _NANOHA_LIBM_SUPPORT_H

#include <concepts>
#include <cstdint>
#include <type_traits>

// NOLINTBEGIN(readability-redundant-declaration): amp.h and multi_float.h declare some of them too.
extern "C" {
unsigned __cdecl __nanoha_dxbc_double_lo(double x) restrict(amp) __attribute__((const));
unsigned __cdecl __nanoha_dxbc_double_hi(double x) restrict(amp) __attribute__((const));
double __cdecl __nanoha_dxbc_make_double(unsigned lo, unsigned hi) restrict(amp) __attribute__((const));
unsigned __cdecl __nanoha_dxbc_umul_hi(unsigned a, unsigned b) restrict(amp) __attribute__((const));
float __cdecl __nanoha_dxbc_rcp(float x) restrict(amp) __attribute__((const));
float __cdecl __nanoha_dxbc_rsq(float x) restrict(amp) __attribute__((const));
// True in the variant of a kernel for emulated accelerators (WARP, REF), where double addition
// and multiplication are cheap and dfma is slow.
bool __cdecl __nanoha_dxbc_emulated() restrict(amp) __attribute__((const));
// c itself; the backend keeps the branch on it as StructurizeCFG leaves it (a flag set in the
// arms and tested by an if after them) instead of making it one if/else.
bool __cdecl __nanoha_dxbc_keep_branch(bool c) restrict(amp) __attribute__((const));
}
// NOLINTEND(readability-redundant-declaration)

namespace Concurrency::details::__libm {

using uint32_t = unsigned int;
using int32_t = int;
using double_t = double;
using float_t = float;

inline uint32_t __dlo(double x) restrict(amp) {
  return __nanoha_dxbc_double_lo(x);
}
inline uint32_t __dhi(double x) restrict(amp) {
  return __nanoha_dxbc_double_hi(x);
}
inline double __dmake(uint32_t lo, uint32_t hi) restrict(amp) {
  return __nanoha_dxbc_make_double(lo, hi);
}
inline uint32_t __dlo(double x) restrict(cpu) {
  return static_cast<uint32_t>(__builtin_bit_cast(std::uint64_t, x));
}
inline uint32_t __dhi(double x) restrict(cpu) {
  return static_cast<uint32_t>(__builtin_bit_cast(std::uint64_t, x) >> 32u);
}
inline double __dmake(uint32_t lo, uint32_t hi) restrict(cpu) {
  return __builtin_bit_cast(double, static_cast<std::uint64_t>(hi) << 32u | lo);
}

// A branch condition whose branch the backend leaves as StructurizeCFG makes it: the if/else it
// would make instead is slower.
inline bool __keep_branch(bool c) restrict(amp) {
  return __nanoha_dxbc_keep_branch(c);
}
inline bool __keep_branch(bool c) restrict(cpu) {
  return c;
}

inline uint32_t __mulhi(uint32_t a, uint32_t b) restrict(amp) {
  return __nanoha_dxbc_umul_hi(a, b);
}
inline uint32_t __mulhi(uint32_t a, uint32_t b) restrict(cpu) {
  return static_cast<uint32_t>(static_cast<std::uint64_t>(a) * b >> 32u);
}

template<bool Signed>
struct __emulated_int64;
using uint64_t = __emulated_int64<false>;
using int64_t = __emulated_int64<true>;

// NOLINTBEGIN(google-runtime-int,*-explicit-constructor,performance-unnecessary-value-param,bugprone-signed-bitwise,bugprone-macro-parentheses,cppcoreguidelines-macro-usage,cppcoreguidelines-special-member-functions): the operations of C on its integer types.
// Overloads that take these types exactly win over the built-in operators on the converted
// __emulated_int64.
template<typename _Tp>
concept __is_int32 = std::same_as<_Tp, int> || std::same_as<_Tp, unsigned> || std::same_as<_Tp, long> || std::same_as<_Tp, unsigned long> || std::same_as<_Tp, bool>;

// As in C, an unsigned operand makes a mixed operation unsigned: int64_t converts implicitly to
// uint64_t, not the other way.
template<bool Signed>
struct __emulated_int64 {
  uint32_t lo, hi;

  __emulated_int64() = default;
  // Not trivially copyable: the x64 ABI would pass and return the 8 bytes as one 64-bit
  // integer, which survives inlining in the device code as 64-bit shifts.
  // NOLINTBEGIN(modernize-use-equals-default,cert-oop54-cpp): the default ones change the shader code.
  constexpr __emulated_int64(const __emulated_int64& o) restrict(cpu, amp) : lo(o.lo), hi(o.hi) {}
  constexpr __emulated_int64& operator=(const __emulated_int64& o) restrict(cpu, amp) {
    lo = o.lo;
    hi = o.hi;
    return *this;
  }
  // NOLINTEND(modernize-use-equals-default,cert-oop54-cpp)
  constexpr __emulated_int64(uint32_t l, uint32_t h, int) restrict(cpu, amp) : lo(l), hi(h) {}
  consteval __emulated_int64(unsigned long long v) restrict(cpu, amp) : lo(static_cast<uint32_t>(v)), hi(static_cast<uint32_t>(v >> 32)) {}
  consteval __emulated_int64(long long v) restrict(cpu, amp) : lo(static_cast<uint32_t>(v)), hi(static_cast<uint32_t>(static_cast<unsigned long long>(v) >> 32)) {}
  template<__is_int32 _Tp>
  constexpr __emulated_int64(_Tp v) restrict(cpu, amp) : lo(static_cast<uint32_t>(v)), hi(std::is_signed_v<_Tp> && v < 0 ? ~0u : 0u) {}
  template<bool _Sp>
  requires (! Signed && _Sp)
  constexpr __emulated_int64(__emulated_int64<_Sp> v) restrict(cpu, amp) : lo(v.lo), hi(v.hi) {}
  template<bool _Sp>
  requires (Signed && ! _Sp)
  constexpr explicit __emulated_int64(__emulated_int64<_Sp> v) restrict(cpu, amp) : lo(v.lo), hi(v.hi) {}

  template<std::integral _Tp>
  requires (! std::same_as<_Tp, bool> && sizeof(_Tp) <= 4)
  constexpr operator _Tp() const restrict(cpu, amp) {
    return static_cast<_Tp>(lo);
  }
  constexpr explicit operator bool() const restrict(cpu, amp) { return (lo | hi) != 0; }
  constexpr operator double() const restrict(cpu, amp) {
    if constexpr(Signed) {
      if(static_cast<int>(hi) < 0)
        return -static_cast<double>(-__emulated_int64<false>(*this));
    }
    return (static_cast<double>(hi) * 4294967296.0) + static_cast<double>(lo);
  }
  // Rounded once: the magnitude to 53 bits rounded to odd (the bits dropped in the last one), which
  // the conversion of that double to float then rounds as the whole value.
  constexpr explicit operator float() const restrict(cpu, amp) {
    bool neg = false;
    __emulated_int64<false> m(lo, hi, 0);
    if constexpr(Signed) {
      neg = static_cast<int>(hi) < 0;
      if(neg)
        m = -m;
    }
    int s = 0;
    while(s < 11 && (m.hi >> (21 + s)) != 0u) // 53 + s bits
      ++s;
    auto d = static_cast<double>(m);
    if(s != 0) {
      const __emulated_int64<false> kept = m >> s;
      const bool dropped = (m.lo & ((1u << s) - 1u)) != 0u;
      d = static_cast<double>(__emulated_int64<false>(kept.lo | (dropped ? 1u : 0u), kept.hi, 0)) * static_cast<double>(1u << s);
    }
    return static_cast<float>(neg ? -d : d);
  }

  friend constexpr __emulated_int64 operator+(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) {
    const uint32_t l = a.lo + b.lo;
    return __emulated_int64(l, a.hi + b.hi + (l < a.lo ? 1u : 0u), 0);
  }
  friend constexpr __emulated_int64 operator-(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) {
    return __emulated_int64(a.lo - b.lo, a.hi - b.hi - (a.lo < b.lo ? 1u : 0u), 0);
  }
  friend constexpr __emulated_int64 operator-(__emulated_int64 a) restrict(cpu, amp) { return __emulated_int64(0, 0, 0) - a; }
  friend constexpr __emulated_int64 operator*(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) {
    return __emulated_int64(a.lo * b.lo, __mulhi(a.lo, b.lo) + (a.lo * b.hi) + (a.hi * b.lo), 0);
  }
  template<__is_int32 _Tp>
  friend constexpr __emulated_int64 operator/(__emulated_int64 a, _Tp b) restrict(cpu, amp) {
    return __div(a, b, false);
  }
  template<__is_int32 _Tp>
  friend constexpr __emulated_int64 operator%(__emulated_int64 a, _Tp b) restrict(cpu, amp) {
    return __div(a, b, true);
  }
  template<typename _Tp>
  static constexpr __emulated_int64 __div(__emulated_int64 a, _Tp b, bool rem) restrict(cpu, amp) {
    bool neg = false;
    // NOLINTNEXTLINE(misc-const-correctness): assigned where Signed.
    bool nega = false;
    if constexpr(Signed) {
      nega = static_cast<int>(a.hi) < 0;
      if(nega)
        a = -a;
      neg = nega;
    }
    auto d = static_cast<uint32_t>(b);
    if constexpr(std::is_signed_v<_Tp>) {
      if(b < 0) {
        d = 0u - static_cast<uint32_t>(b);
        neg = ! neg;
      }
    }
    __emulated_int64 q(0, 0, 0);
    __emulated_int64 r(0, 0, 0);
    if((d & (d - 1)) == 0) {
      int k = 0;
      while((1u << k) != d)
        ++k;
      // The magnitude, unsigned: |INT64_MIN| keeps the sign bit.
      q = __emulated_int64(__emulated_int64<false>(a.lo, a.hi, 0) >> k);
      r = a & __emulated_int64(d - 1, 0, 0);
    }
    else {
      for(int i = 63; i >= 0; --i) {
        r = r << 1;
        r.lo |= (i >= 32 ? a.hi >> (i - 32) : a.lo >> i) & 1u;
        q = q << 1;
        if(r >= __emulated_int64(d, 0, 0)) {
          r = r - __emulated_int64(d, 0, 0);
          q.lo |= 1u;
        }
      }
    }
    if(rem)
      return nega ? -r : r;
    return neg ? -q : q;
  }
  friend constexpr __emulated_int64 operator&(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return __emulated_int64(a.lo & b.lo, a.hi & b.hi, 0); }
  friend constexpr __emulated_int64 operator|(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return __emulated_int64(a.lo | b.lo, a.hi | b.hi, 0); }
  friend constexpr __emulated_int64 operator^(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return __emulated_int64(a.lo ^ b.lo, a.hi ^ b.hi, 0); }
  friend constexpr __emulated_int64 operator~(__emulated_int64 a) restrict(cpu, amp) { return __emulated_int64(~a.lo, ~a.hi, 0); }
  template<__is_int32 _Np>
  friend constexpr __emulated_int64 operator<<(__emulated_int64 a, _Np n) restrict(cpu, amp) {
    if(n == 0)
      return a;
    if(n >= 32)
      return __emulated_int64(0, a.lo << (n - 32), 0);
    return __emulated_int64(a.lo << n, a.hi << n | a.lo >> (32 - n), 0);
  }
  template<__is_int32 _Np>
  friend constexpr __emulated_int64 operator>>(__emulated_int64 a, _Np n) restrict(cpu, amp) {
    if(n == 0)
      return a;
    if constexpr(Signed) {
      if(n >= 32)
        return __emulated_int64(static_cast<uint32_t>(static_cast<int>(a.hi) >> (n - 32)), static_cast<uint32_t>(static_cast<int>(a.hi) >> 31), 0);
      return __emulated_int64(a.lo >> n | a.hi << (32 - n), static_cast<uint32_t>(static_cast<int>(a.hi) >> n), 0);
    }
    else {
      if(n >= 32)
        return __emulated_int64(a.hi >> (n - 32), 0, 0);
      return __emulated_int64(a.lo >> n | a.hi << (32 - n), a.hi >> n, 0);
    }
  }
  friend constexpr bool operator==(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return a.lo == b.lo && a.hi == b.hi; }
  friend constexpr bool operator!=(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return ! (a == b); }
  friend constexpr bool operator<(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) {
    if(a.hi != b.hi) {
      if constexpr(Signed)
        return static_cast<int>(a.hi) < static_cast<int>(b.hi);
      else
        return a.hi < b.hi;
    }
    return a.lo < b.lo;
  }
  friend constexpr bool operator>(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return b < a; }
  friend constexpr bool operator<=(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return ! (b < a); }
  friend constexpr bool operator>=(__emulated_int64 a, __emulated_int64 b) restrict(cpu, amp) { return ! (a < b); }
  friend constexpr bool operator!(__emulated_int64 a) restrict(cpu, amp) { return (a.lo | a.hi) == 0; }

#define NANOHA_MIXED(OP, R) \
  template<__is_int32 _Tp> \
  friend constexpr R operator OP(__emulated_int64 a, _Tp b) restrict(cpu, amp) { \
    return a OP __emulated_int64(b); \
  } \
  template<__is_int32 _Tp> \
  friend constexpr R operator OP(_Tp a, __emulated_int64 b) restrict(cpu, amp) { \
    return __emulated_int64(a) OP b; \
  }
  NANOHA_MIXED(+, __emulated_int64)
  NANOHA_MIXED(-, __emulated_int64)
  NANOHA_MIXED(*, __emulated_int64)
  NANOHA_MIXED(&, __emulated_int64)
  NANOHA_MIXED(|, __emulated_int64)
  NANOHA_MIXED(^, __emulated_int64)
  NANOHA_MIXED(==, bool)
  NANOHA_MIXED(!=, bool)
  NANOHA_MIXED(<, bool)
  NANOHA_MIXED(<=, bool)
  NANOHA_MIXED(>, bool)
  NANOHA_MIXED(>=, bool)
#undef NANOHA_MIXED

  constexpr __emulated_int64& operator+=(__emulated_int64 b) restrict(cpu, amp) { return *this = *this + b; }
  constexpr __emulated_int64& operator-=(__emulated_int64 b) restrict(cpu, amp) { return *this = *this - b; }
  constexpr __emulated_int64& operator*=(__emulated_int64 b) restrict(cpu, amp) { return *this = *this * b; }
  constexpr __emulated_int64& operator&=(__emulated_int64 b) restrict(cpu, amp) { return *this = *this & b; }
  constexpr __emulated_int64& operator|=(__emulated_int64 b) restrict(cpu, amp) { return *this = *this | b; }
  constexpr __emulated_int64& operator^=(__emulated_int64 b) restrict(cpu, amp) { return *this = *this ^ b; }
  constexpr __emulated_int64& operator<<=(int n) restrict(cpu, amp) { return *this = *this << n; }
  constexpr __emulated_int64& operator>>=(int n) restrict(cpu, amp) { return *this = *this >> n; }
  constexpr __emulated_int64& operator++() restrict(cpu, amp) { return *this += __emulated_int64(1u); }
  constexpr __emulated_int64& operator--() restrict(cpu, amp) { return *this -= __emulated_int64(1u); }
  constexpr __emulated_int64 operator++(int) restrict(cpu, amp) {
    const __emulated_int64 old = *this;
    ++*this;
    return old;
  }
  constexpr __emulated_int64 operator--(int) restrict(cpu, amp) {
    const __emulated_int64 old = *this;
    --*this;
    return old;
  }
};
// NOLINTEND(google-runtime-int,*-explicit-constructor,performance-unnecessary-value-param,bugprone-signed-bitwise,bugprone-macro-parentheses,cppcoreguidelines-macro-usage,cppcoreguidelines-special-member-functions)

inline uint64_t asuint64(double x) restrict(cpu, amp) {
  return uint64_t(__dlo(x), __dhi(x), 0);  // NOLINT(modernize-return-braced-init-list): it changes the shader code.
}
// NOLINTNEXTLINE(performance-unnecessary-value-param)
inline int a_clz_64(uint64_t x) restrict(cpu, amp) {
  return (x.hi != 0u) ? __builtin_clz(x.hi) : 32 + __builtin_clz(x.lo);
}
// NOLINTNEXTLINE(performance-unnecessary-value-param)
inline double asdouble(uint64_t i) restrict(cpu, amp) {
  return __dmake(i.lo, i.hi);
}
inline uint32_t asuint(float x) restrict(cpu, amp) {
  return __builtin_bit_cast(uint32_t, x);
}
inline float asfloat(uint32_t i) restrict(cpu, amp) {
  return __builtin_bit_cast(float, i);
}

// Without branches: on WARP a branch costs more than the integer operations.
inline int __isnan(double x) restrict(cpu, amp) {
  return static_cast<int>(((__dhi(x) & 0x7fffffffu) | (__dlo(x) != 0u ? 1u : 0u)) > 0x7ff00000u);
}
inline int __isnan(float x) restrict(cpu, amp) {
  return static_cast<int>((asuint(x) & 0x7fffffffu) > 0x7f800000u);
}
inline int __isinf(double x) restrict(cpu, amp) {
  return static_cast<int>((((__dhi(x) & 0x7fffffffu) ^ 0x7ff00000u) | __dlo(x)) == 0u);
}
inline int __isinf(float x) restrict(cpu, amp) {
  return static_cast<int>((asuint(x) & 0x7fffffffu) == 0x7f800000u);
}
inline int __isfinite(double x) restrict(cpu, amp) {
  return static_cast<int>((__dhi(x) & 0x7fffffffu) < 0x7ff00000u);
}
inline int __isfinite(float x) restrict(cpu, amp) {
  return static_cast<int>((asuint(x) & 0x7fffffffu) < 0x7f800000u);
}
inline int __signbit(double x) restrict(cpu, amp) {
  return static_cast<int>(__dhi(x) >> 31u);
}
inline int __signbit(float x) restrict(cpu, amp) {
  return static_cast<int>(asuint(x) >> 31u);
}

inline double __fma(double a, double b, double c) restrict(cpu, amp) {
  return __builtin_elementwise_fma(a, b, c);
}
// Float code must give the same accuracy whether this is fused or not: the driver may also fuse a
// separate multiply and add.
inline float __madf(float a, float b, float c) restrict(cpu, amp) {
#pragma clang fp contract(on)
  return (a * b) + c;
}
// rintf on the host, whose C library has no roundevenf.
inline float __rintf(float x) restrict(amp) {
  return __builtin_elementwise_roundeven(x);
}
inline float __rintf(float x) restrict(cpu) {
  return __builtin_rintf(x);
}
inline float __floorf(float x) restrict(cpu, amp) {
  return __builtin_elementwise_floor(x);
}
inline float __ceilf(float x) restrict(cpu, amp) {
  return __builtin_elementwise_ceil(x);
}
inline float __truncf(float x) restrict(cpu, amp) {
  return __builtin_elementwise_trunc(x);
}
// 1 / x within 1 ulp, and a / b as the accelerator divides (a * rcp(b) or better).
inline float __rcpf(float x) restrict(amp) {
  return __nanoha_dxbc_rcp(x);
}
inline float __rcpf(float x) restrict(cpu) {
  return 1.0f / x;
}
inline float __divf(float a, float b) restrict(cpu, amp) {
  return a / b;
}
// sqrt within 1 ulp on the accelerator.
inline float __sqrtf(float x) restrict(cpu, amp) {
  return __builtin_elementwise_sqrt(x);
}
inline float __rsqf(float x) restrict(amp) {
  return __nanoha_dxbc_rsq(x);
}
inline float __rsqf(float x) restrict(cpu) {
  return 1.0f / __builtin_sqrtf(x);
}

// Floating-point environment effects (exceptions, rounding modes) do not exist in amp code.
inline float eval_as_float(float x) restrict(cpu, amp) {
  return x;
}
inline double eval_as_double(double x) restrict(cpu, amp) {
  return x;
}
inline float fp_barrierf(float x) restrict(cpu, amp) {
  return x;
}
inline double fp_barrier(double x) restrict(cpu, amp) {
  return x;
}
inline void fp_force_evalf(float) restrict(cpu, amp) {}
inline void fp_force_eval(double) restrict(cpu, amp) {}

inline double __math_oflow(uint32_t sign) restrict(cpu, amp) {
  return asdouble(uint64_t(0, (sign != 0u) ? 0xfff00000u : 0x7ff00000u, 0));
}
inline double __math_uflow(uint32_t sign) restrict(cpu, amp) {
  return asdouble(uint64_t(0, (sign != 0u) ? 0x80000000u : 0u, 0));
}
inline double __math_xflow(uint32_t sign, double y) restrict(cpu, amp) {
  return y > 1.0 || y < -1.0 ? __math_oflow(sign) : __math_uflow(sign);
}
inline double __math_divzero(uint32_t sign) restrict(cpu, amp) {
  return __math_oflow(sign);
}
inline double __math_invalid(double x) restrict(cpu, amp) {
  return x != x ? x : asdouble(uint64_t(0, 0x7ff80000u, 0));
}
inline float __math_oflowf(uint32_t sign) restrict(cpu, amp) {
  return asfloat((sign != 0u) ? 0xff800000u : 0x7f800000u);
}
inline float __math_uflowf(uint32_t sign) restrict(cpu, amp) {
  return asfloat((sign != 0u) ? 0x80000000u : 0u);
}
inline float __math_xflowf(uint32_t sign, float y) restrict(cpu, amp) {
  return y > 1.0f || y < -1.0f ? __math_oflowf(sign) : __math_uflowf(sign);
}
inline float __math_divzerof(uint32_t sign) restrict(cpu, amp) {
  return __math_oflowf(sign);
}
inline float __math_invalidf(float x) restrict(cpu, amp) {
  return x != x ? x : asfloat(0x7fc00000u);
}

} // namespace Concurrency::details::__libm

#endif  // _NANOHA_LIBM_SUPPORT_H
