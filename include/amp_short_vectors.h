#pragma once

#include <amp.h>

namespace Concurrency {
namespace graphics {

typedef unsigned int uint;
class norm;
class unorm;

class unorm {
  float __m_value;
  static float __clamp(float v) restrict(cpu) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
  // As HLSL's clamp, which MSVC's accelerator code uses: NaN gives the lower end.
  static float __clamp(float v) restrict(amp) { return __builtin_fminf(__builtin_fmaxf(v, 0.0f), 1.0f); }

 public:
  unorm() restrict(cpu, amp) : __m_value(0.0f) {}
  explicit unorm(float v) restrict(cpu, amp) : __m_value(__clamp(v)) {}
  explicit unorm(unsigned int v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}
  explicit unorm(int v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}
  explicit unorm(double v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}
  unorm(const unorm&) restrict(cpu, amp) = default;
  unorm& operator=(const unorm&) restrict(cpu, amp) = default;
  explicit unorm(const norm& v) restrict(cpu, amp);
  operator float() const restrict(cpu, amp) { return __m_value; }

  unorm& operator+=(const unorm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value + o.__m_value);
    return *this;
  }
  unorm& operator-=(const unorm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value - o.__m_value);
    return *this;
  }
  unorm& operator*=(const unorm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value * o.__m_value);
    return *this;
  }
  unorm& operator/=(const unorm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value / o.__m_value);
    return *this;
  }
  unorm& operator++() restrict(cpu, amp) {
    __m_value = __clamp(__m_value + 1.0f);
    return *this;
  }
  unorm operator++(int) restrict(cpu, amp) {
    unorm r = *this;
    ++*this;
    return r;
  }
  unorm& operator--() restrict(cpu, amp) {
    __m_value = __clamp(__m_value - 1.0f);
    return *this;
  }
  unorm operator--(int) restrict(cpu, amp) {
    unorm r = *this;
    --*this;
    return r;
  }
  friend unorm operator+(const unorm& a, const unorm& b) restrict(cpu, amp) { return unorm(a.__m_value + b.__m_value); }
  friend unorm operator-(const unorm& a, const unorm& b) restrict(cpu, amp) { return unorm(a.__m_value - b.__m_value); }
  friend unorm operator*(const unorm& a, const unorm& b) restrict(cpu, amp) { return unorm(a.__m_value * b.__m_value); }
  friend unorm operator/(const unorm& a, const unorm& b) restrict(cpu, amp) { return unorm(a.__m_value / b.__m_value); }
  friend bool operator==(const unorm& a, const unorm& b) restrict(cpu, amp) { return a.__m_value == b.__m_value; }
  friend bool operator!=(const unorm& a, const unorm& b) restrict(cpu, amp) { return a.__m_value != b.__m_value; }
  friend bool operator<(const unorm& a, const unorm& b) restrict(cpu, amp) { return a.__m_value < b.__m_value; }
  friend bool operator>(const unorm& a, const unorm& b) restrict(cpu, amp) { return a.__m_value > b.__m_value; }
  friend bool operator<=(const unorm& a, const unorm& b) restrict(cpu, amp) { return a.__m_value <= b.__m_value; }
  friend bool operator>=(const unorm& a, const unorm& b) restrict(cpu, amp) { return a.__m_value >= b.__m_value; }
};

class norm {
  float __m_value;
  static float __clamp(float v) restrict(cpu) { return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v); }
  // As HLSL's clamp, which MSVC's accelerator code uses: NaN gives the lower end.
  static float __clamp(float v) restrict(amp) { return __builtin_fminf(__builtin_fmaxf(v, -1.0f), 1.0f); }

 public:
  norm() restrict(cpu, amp) : __m_value(0.0f) {}
  explicit norm(float v) restrict(cpu, amp) : __m_value(__clamp(v)) {}
  explicit norm(unsigned int v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}
  explicit norm(int v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}
  explicit norm(double v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}
  norm(const norm&) restrict(cpu, amp) = default;
  norm& operator=(const norm&) restrict(cpu, amp) = default;
  norm(const unorm& v) restrict(cpu, amp);
  operator float() const restrict(cpu, amp) { return __m_value; }

  norm& operator+=(const norm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value + o.__m_value);
    return *this;
  }
  norm& operator-=(const norm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value - o.__m_value);
    return *this;
  }
  norm& operator*=(const norm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value * o.__m_value);
    return *this;
  }
  norm& operator/=(const norm& o) restrict(cpu, amp) {
    __m_value = __clamp(__m_value / o.__m_value);
    return *this;
  }
  norm& operator++() restrict(cpu, amp) {
    __m_value = __clamp(__m_value + 1.0f);
    return *this;
  }
  norm operator++(int) restrict(cpu, amp) {
    norm r = *this;
    ++*this;
    return r;
  }
  norm& operator--() restrict(cpu, amp) {
    __m_value = __clamp(__m_value - 1.0f);
    return *this;
  }
  norm operator--(int) restrict(cpu, amp) {
    norm r = *this;
    --*this;
    return r;
  }
  norm operator-() const restrict(cpu, amp) { return norm(-__m_value); }
  friend norm operator+(const norm& a, const norm& b) restrict(cpu, amp) { return norm(a.__m_value + b.__m_value); }
  friend norm operator-(const norm& a, const norm& b) restrict(cpu, amp) { return norm(a.__m_value - b.__m_value); }
  friend norm operator*(const norm& a, const norm& b) restrict(cpu, amp) { return norm(a.__m_value * b.__m_value); }
  friend norm operator/(const norm& a, const norm& b) restrict(cpu, amp) { return norm(a.__m_value / b.__m_value); }
  friend bool operator==(const norm& a, const norm& b) restrict(cpu, amp) { return a.__m_value == b.__m_value; }
  friend bool operator!=(const norm& a, const norm& b) restrict(cpu, amp) { return a.__m_value != b.__m_value; }
  friend bool operator<(const norm& a, const norm& b) restrict(cpu, amp) { return a.__m_value < b.__m_value; }
  friend bool operator>(const norm& a, const norm& b) restrict(cpu, amp) { return a.__m_value > b.__m_value; }
  friend bool operator<=(const norm& a, const norm& b) restrict(cpu, amp) { return a.__m_value <= b.__m_value; }
  friend bool operator>=(const norm& a, const norm& b) restrict(cpu, amp) { return a.__m_value >= b.__m_value; }
};

inline norm::norm(const unorm& v) restrict(cpu, amp) : __m_value(static_cast<float>(v)) {}
inline unorm::unorm(const norm& v) restrict(cpu, amp) : __m_value(__clamp(static_cast<float>(v))) {}

class uint_2;
class uint_3;
class uint_4;
class int_2;
class int_3;
class int_4;
class float_2;
class float_3;
class float_4;
class double_2;
class double_3;
class double_4;
class norm_2;
class norm_3;
class norm_4;
class unorm_2;
class unorm_3;
class unorm_4;

class uint_2 {
 public:
  typedef unsigned int value_type;
  static const int size = 2;

 private:
  typedef unsigned int scalar_type;
  scalar_type __m_x, __m_y;

 public:
  uint_2() restrict(cpu, amp) : __m_x(0), __m_y(0) {}
  uint_2(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  uint_2(scalar_type vx, scalar_type vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  uint_2(const uint_2&) restrict(cpu, amp) = default;
  uint_2& operator=(const uint_2&) restrict(cpu, amp) = default;
  explicit uint_2(const int_2& o) restrict(cpu, amp);
  explicit uint_2(const float_2& o) restrict(cpu, amp);
  explicit uint_2(const double_2& o) restrict(cpu, amp);
  explicit uint_2(const norm_2& o) restrict(cpu, amp);
  explicit uint_2(const unorm_2& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  uint_2 get_xy() const restrict(cpu, amp) { return uint_2(__m_x, __m_y); }
  void set_xy(const uint_2& v) restrict(cpu, amp) {
    const uint_2 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) uint_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) uint_2 rg;
  uint_2 get_yx() const restrict(cpu, amp) { return uint_2(__m_y, __m_x); }
  void set_yx(const uint_2& v) restrict(cpu, amp) {
    const uint_2 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) uint_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) uint_2 gr;

  uint_2& operator+=(const uint_2& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    return *this;
  }
  friend uint_2 operator+(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a += b; }
  uint_2& operator-=(const uint_2& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    return *this;
  }
  friend uint_2 operator-(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a -= b; }
  uint_2& operator*=(const uint_2& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    return *this;
  }
  friend uint_2 operator*(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a *= b; }
  uint_2& operator/=(const uint_2& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    return *this;
  }
  friend uint_2 operator/(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a /= b; }
  uint_2& operator%=(const uint_2& o) restrict(cpu, amp) {
    __m_x %= o.__m_x;
    __m_y %= o.__m_y;
    return *this;
  }
  friend uint_2 operator%(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a %= b; }
  uint_2& operator&=(const uint_2& o) restrict(cpu, amp) {
    __m_x &= o.__m_x;
    __m_y &= o.__m_y;
    return *this;
  }
  friend uint_2 operator&(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a &= b; }
  uint_2& operator|=(const uint_2& o) restrict(cpu, amp) {
    __m_x |= o.__m_x;
    __m_y |= o.__m_y;
    return *this;
  }
  friend uint_2 operator|(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a |= b; }
  uint_2& operator^=(const uint_2& o) restrict(cpu, amp) {
    __m_x ^= o.__m_x;
    __m_y ^= o.__m_y;
    return *this;
  }
  friend uint_2 operator^(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a ^= b; }
  uint_2& operator<<=(const uint_2& o) restrict(cpu, amp) {
    __m_x <<= o.__m_x;
    __m_y <<= o.__m_y;
    return *this;
  }
  friend uint_2 operator<<(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a <<= b; }
  uint_2& operator>>=(const uint_2& o) restrict(cpu, amp) {
    __m_x >>= o.__m_x;
    __m_y >>= o.__m_y;
    return *this;
  }
  friend uint_2 operator>>(uint_2 a, const uint_2& b) restrict(cpu, amp) { return a >>= b; }
  uint_2 operator~() const restrict(cpu, amp) { return uint_2(~__m_x, ~__m_y); }
  uint_2& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    return *this;
  }
  uint_2 operator++(int) restrict(cpu, amp) {
    uint_2 r = *this;
    ++*this;
    return r;
  }
  uint_2& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    return *this;
  }
  uint_2 operator--(int) restrict(cpu, amp) {
    uint_2 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const uint_2& a, const uint_2& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y; }
  friend bool operator!=(const uint_2& a, const uint_2& b) restrict(cpu, amp) { return ! (a == b); }
};

class int_2 {
 public:
  typedef int value_type;
  static const int size = 2;

 private:
  typedef int scalar_type;
  scalar_type __m_x, __m_y;

 public:
  int_2() restrict(cpu, amp) : __m_x(0), __m_y(0) {}
  int_2(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  int_2(scalar_type vx, scalar_type vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  int_2(const int_2&) restrict(cpu, amp) = default;
  int_2& operator=(const int_2&) restrict(cpu, amp) = default;
  explicit int_2(const uint_2& o) restrict(cpu, amp);
  explicit int_2(const float_2& o) restrict(cpu, amp);
  explicit int_2(const double_2& o) restrict(cpu, amp);
  explicit int_2(const norm_2& o) restrict(cpu, amp);
  explicit int_2(const unorm_2& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  int_2 get_xy() const restrict(cpu, amp) { return int_2(__m_x, __m_y); }
  void set_xy(const int_2& v) restrict(cpu, amp) {
    const int_2 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) int_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) int_2 rg;
  int_2 get_yx() const restrict(cpu, amp) { return int_2(__m_y, __m_x); }
  void set_yx(const int_2& v) restrict(cpu, amp) {
    const int_2 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) int_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) int_2 gr;

  int_2& operator+=(const int_2& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    return *this;
  }
  friend int_2 operator+(int_2 a, const int_2& b) restrict(cpu, amp) { return a += b; }
  int_2& operator-=(const int_2& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    return *this;
  }
  friend int_2 operator-(int_2 a, const int_2& b) restrict(cpu, amp) { return a -= b; }
  int_2& operator*=(const int_2& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    return *this;
  }
  friend int_2 operator*(int_2 a, const int_2& b) restrict(cpu, amp) { return a *= b; }
  int_2& operator/=(const int_2& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    return *this;
  }
  friend int_2 operator/(int_2 a, const int_2& b) restrict(cpu, amp) { return a /= b; }
  int_2& operator%=(const int_2& o) restrict(cpu, amp) {
    __m_x %= o.__m_x;
    __m_y %= o.__m_y;
    return *this;
  }
  friend int_2 operator%(int_2 a, const int_2& b) restrict(cpu, amp) { return a %= b; }
  int_2& operator&=(const int_2& o) restrict(cpu, amp) {
    __m_x &= o.__m_x;
    __m_y &= o.__m_y;
    return *this;
  }
  friend int_2 operator&(int_2 a, const int_2& b) restrict(cpu, amp) { return a &= b; }
  int_2& operator|=(const int_2& o) restrict(cpu, amp) {
    __m_x |= o.__m_x;
    __m_y |= o.__m_y;
    return *this;
  }
  friend int_2 operator|(int_2 a, const int_2& b) restrict(cpu, amp) { return a |= b; }
  int_2& operator^=(const int_2& o) restrict(cpu, amp) {
    __m_x ^= o.__m_x;
    __m_y ^= o.__m_y;
    return *this;
  }
  friend int_2 operator^(int_2 a, const int_2& b) restrict(cpu, amp) { return a ^= b; }
  int_2& operator<<=(const int_2& o) restrict(cpu, amp) {
    __m_x <<= o.__m_x;
    __m_y <<= o.__m_y;
    return *this;
  }
  friend int_2 operator<<(int_2 a, const int_2& b) restrict(cpu, amp) { return a <<= b; }
  int_2& operator>>=(const int_2& o) restrict(cpu, amp) {
    __m_x >>= o.__m_x;
    __m_y >>= o.__m_y;
    return *this;
  }
  friend int_2 operator>>(int_2 a, const int_2& b) restrict(cpu, amp) { return a >>= b; }
  int_2 operator-() const restrict(cpu, amp) { return int_2(-__m_x, -__m_y); }
  int_2 operator~() const restrict(cpu, amp) { return int_2(~__m_x, ~__m_y); }
  int_2& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    return *this;
  }
  int_2 operator++(int) restrict(cpu, amp) {
    int_2 r = *this;
    ++*this;
    return r;
  }
  int_2& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    return *this;
  }
  int_2 operator--(int) restrict(cpu, amp) {
    int_2 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const int_2& a, const int_2& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y; }
  friend bool operator!=(const int_2& a, const int_2& b) restrict(cpu, amp) { return ! (a == b); }
};

class float_2 {
 public:
  typedef float value_type;
  static const int size = 2;

 private:
  typedef float scalar_type;
  scalar_type __m_x, __m_y;

 public:
  float_2() restrict(cpu, amp) : __m_x(0), __m_y(0) {}
  float_2(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  float_2(scalar_type vx, scalar_type vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  float_2(const float_2&) restrict(cpu, amp) = default;
  float_2& operator=(const float_2&) restrict(cpu, amp) = default;
  explicit float_2(const uint_2& o) restrict(cpu, amp);
  explicit float_2(const int_2& o) restrict(cpu, amp);
  explicit float_2(const double_2& o) restrict(cpu, amp);
  explicit float_2(const norm_2& o) restrict(cpu, amp);
  explicit float_2(const unorm_2& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  float_2 get_xy() const restrict(cpu, amp) { return float_2(__m_x, __m_y); }
  void set_xy(const float_2& v) restrict(cpu, amp) {
    const float_2 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) float_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) float_2 rg;
  float_2 get_yx() const restrict(cpu, amp) { return float_2(__m_y, __m_x); }
  void set_yx(const float_2& v) restrict(cpu, amp) {
    const float_2 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) float_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) float_2 gr;

  float_2& operator+=(const float_2& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    return *this;
  }
  friend float_2 operator+(float_2 a, const float_2& b) restrict(cpu, amp) { return a += b; }
  float_2& operator-=(const float_2& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    return *this;
  }
  friend float_2 operator-(float_2 a, const float_2& b) restrict(cpu, amp) { return a -= b; }
  float_2& operator*=(const float_2& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    return *this;
  }
  friend float_2 operator*(float_2 a, const float_2& b) restrict(cpu, amp) { return a *= b; }
  float_2& operator/=(const float_2& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    return *this;
  }
  friend float_2 operator/(float_2 a, const float_2& b) restrict(cpu, amp) { return a /= b; }
  float_2 operator-() const restrict(cpu, amp) { return float_2(-__m_x, -__m_y); }
  float_2& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    return *this;
  }
  float_2 operator++(int) restrict(cpu, amp) {
    float_2 r = *this;
    ++*this;
    return r;
  }
  float_2& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    return *this;
  }
  float_2 operator--(int) restrict(cpu, amp) {
    float_2 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const float_2& a, const float_2& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y; }
  friend bool operator!=(const float_2& a, const float_2& b) restrict(cpu, amp) { return ! (a == b); }
};

class double_2 {
 public:
  typedef double value_type;
  static const int size = 2;

 private:
  typedef double scalar_type;
  scalar_type __m_x, __m_y;

 public:
  double_2() restrict(cpu, amp) : __m_x(0), __m_y(0) {}
  double_2(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  double_2(scalar_type vx, scalar_type vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  double_2(const double_2&) restrict(cpu, amp) = default;
  double_2& operator=(const double_2&) restrict(cpu, amp) = default;
  explicit double_2(const uint_2& o) restrict(cpu, amp);
  explicit double_2(const int_2& o) restrict(cpu, amp);
  explicit double_2(const float_2& o) restrict(cpu, amp);
  explicit double_2(const norm_2& o) restrict(cpu, amp);
  explicit double_2(const unorm_2& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  double_2 get_xy() const restrict(cpu, amp) { return double_2(__m_x, __m_y); }
  void set_xy(const double_2& v) restrict(cpu, amp) {
    const double_2 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) double_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) double_2 rg;
  double_2 get_yx() const restrict(cpu, amp) { return double_2(__m_y, __m_x); }
  void set_yx(const double_2& v) restrict(cpu, amp) {
    const double_2 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) double_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) double_2 gr;

  double_2& operator+=(const double_2& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    return *this;
  }
  friend double_2 operator+(double_2 a, const double_2& b) restrict(cpu, amp) { return a += b; }
  double_2& operator-=(const double_2& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    return *this;
  }
  friend double_2 operator-(double_2 a, const double_2& b) restrict(cpu, amp) { return a -= b; }
  double_2& operator*=(const double_2& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    return *this;
  }
  friend double_2 operator*(double_2 a, const double_2& b) restrict(cpu, amp) { return a *= b; }
  double_2& operator/=(const double_2& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    return *this;
  }
  friend double_2 operator/(double_2 a, const double_2& b) restrict(cpu, amp) { return a /= b; }
  double_2 operator-() const restrict(cpu, amp) { return double_2(-__m_x, -__m_y); }
  double_2& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    return *this;
  }
  double_2 operator++(int) restrict(cpu, amp) {
    double_2 r = *this;
    ++*this;
    return r;
  }
  double_2& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    return *this;
  }
  double_2 operator--(int) restrict(cpu, amp) {
    double_2 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const double_2& a, const double_2& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y; }
  friend bool operator!=(const double_2& a, const double_2& b) restrict(cpu, amp) { return ! (a == b); }
};

class norm_2 {
 public:
  typedef norm value_type;
  static const int size = 2;

 private:
  typedef norm scalar_type;
  scalar_type __m_x, __m_y;

 public:
  norm_2() restrict(cpu, amp) : __m_x(scalar_type()), __m_y(scalar_type()) {}
  norm_2(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  norm_2(scalar_type vx, scalar_type vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  // From float and unorm components, as MSVC's C++ AMP has them.
  explicit norm_2(float v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  norm_2(float vx, float vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  explicit norm_2(unorm v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  norm_2(unorm vx, unorm vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  norm_2(const norm_2&) restrict(cpu, amp) = default;
  norm_2& operator=(const norm_2&) restrict(cpu, amp) = default;
  explicit norm_2(const uint_2& o) restrict(cpu, amp);
  explicit norm_2(const int_2& o) restrict(cpu, amp);
  explicit norm_2(const float_2& o) restrict(cpu, amp);
  explicit norm_2(const double_2& o) restrict(cpu, amp);
  explicit norm_2(const unorm_2& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  norm_2 get_xy() const restrict(cpu, amp) { return norm_2(__m_x, __m_y); }
  void set_xy(const norm_2& v) restrict(cpu, amp) {
    const norm_2 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) norm_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) norm_2 rg;
  norm_2 get_yx() const restrict(cpu, amp) { return norm_2(__m_y, __m_x); }
  void set_yx(const norm_2& v) restrict(cpu, amp) {
    const norm_2 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) norm_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) norm_2 gr;

  norm_2& operator+=(const norm_2& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    return *this;
  }
  friend norm_2 operator+(norm_2 a, const norm_2& b) restrict(cpu, amp) { return a += b; }
  norm_2& operator-=(const norm_2& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    return *this;
  }
  friend norm_2 operator-(norm_2 a, const norm_2& b) restrict(cpu, amp) { return a -= b; }
  norm_2& operator*=(const norm_2& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    return *this;
  }
  friend norm_2 operator*(norm_2 a, const norm_2& b) restrict(cpu, amp) { return a *= b; }
  norm_2& operator/=(const norm_2& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    return *this;
  }
  friend norm_2 operator/(norm_2 a, const norm_2& b) restrict(cpu, amp) { return a /= b; }
  norm_2 operator-() const restrict(cpu, amp) { return norm_2(-__m_x, -__m_y); }
  norm_2& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    return *this;
  }
  norm_2 operator++(int) restrict(cpu, amp) {
    norm_2 r = *this;
    ++*this;
    return r;
  }
  norm_2& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    return *this;
  }
  norm_2 operator--(int) restrict(cpu, amp) {
    norm_2 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const norm_2& a, const norm_2& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y; }
  friend bool operator!=(const norm_2& a, const norm_2& b) restrict(cpu, amp) { return ! (a == b); }
};

class unorm_2 {
 public:
  typedef unorm value_type;
  static const int size = 2;

 private:
  typedef unorm scalar_type;
  scalar_type __m_x, __m_y;

 public:
  unorm_2() restrict(cpu, amp) : __m_x(scalar_type()), __m_y(scalar_type()) {}
  unorm_2(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  unorm_2(scalar_type vx, scalar_type vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  // From float components, as MSVC's C++ AMP has them.
  explicit unorm_2(float v) restrict(cpu, amp) : __m_x(v), __m_y(v) {}
  unorm_2(float vx, float vy) restrict(cpu, amp) : __m_x(vx), __m_y(vy) {}
  unorm_2(const unorm_2&) restrict(cpu, amp) = default;
  unorm_2& operator=(const unorm_2&) restrict(cpu, amp) = default;
  explicit unorm_2(const uint_2& o) restrict(cpu, amp);
  explicit unorm_2(const int_2& o) restrict(cpu, amp);
  explicit unorm_2(const float_2& o) restrict(cpu, amp);
  explicit unorm_2(const double_2& o) restrict(cpu, amp);
  explicit unorm_2(const norm_2& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  unorm_2 get_xy() const restrict(cpu, amp) { return unorm_2(__m_x, __m_y); }
  void set_xy(const unorm_2& v) restrict(cpu, amp) {
    const unorm_2 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) unorm_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) unorm_2 rg;
  unorm_2 get_yx() const restrict(cpu, amp) { return unorm_2(__m_y, __m_x); }
  void set_yx(const unorm_2& v) restrict(cpu, amp) {
    const unorm_2 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) unorm_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) unorm_2 gr;

  unorm_2& operator+=(const unorm_2& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    return *this;
  }
  friend unorm_2 operator+(unorm_2 a, const unorm_2& b) restrict(cpu, amp) { return a += b; }
  unorm_2& operator-=(const unorm_2& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    return *this;
  }
  friend unorm_2 operator-(unorm_2 a, const unorm_2& b) restrict(cpu, amp) { return a -= b; }
  unorm_2& operator*=(const unorm_2& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    return *this;
  }
  friend unorm_2 operator*(unorm_2 a, const unorm_2& b) restrict(cpu, amp) { return a *= b; }
  unorm_2& operator/=(const unorm_2& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    return *this;
  }
  friend unorm_2 operator/(unorm_2 a, const unorm_2& b) restrict(cpu, amp) { return a /= b; }
  unorm_2& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    return *this;
  }
  unorm_2 operator++(int) restrict(cpu, amp) {
    unorm_2 r = *this;
    ++*this;
    return r;
  }
  unorm_2& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    return *this;
  }
  unorm_2 operator--(int) restrict(cpu, amp) {
    unorm_2 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const unorm_2& a, const unorm_2& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y; }
  friend bool operator!=(const unorm_2& a, const unorm_2& b) restrict(cpu, amp) { return ! (a == b); }
};

class uint_3 {
 public:
  typedef unsigned int value_type;
  static const int size = 3;

 private:
  typedef unsigned int scalar_type;
  scalar_type __m_x, __m_y, __m_z;

 public:
  uint_3() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0) {}
  uint_3(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  uint_3(scalar_type vx, scalar_type vy, scalar_type vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  uint_3(const uint_3&) restrict(cpu, amp) = default;
  uint_3& operator=(const uint_3&) restrict(cpu, amp) = default;
  explicit uint_3(const int_3& o) restrict(cpu, amp);
  explicit uint_3(const float_3& o) restrict(cpu, amp);
  explicit uint_3(const double_3& o) restrict(cpu, amp);
  explicit uint_3(const norm_3& o) restrict(cpu, amp);
  explicit uint_3(const unorm_3& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  uint_2 get_xy() const restrict(cpu, amp) { return uint_2(__m_x, __m_y); }
  void set_xy(const uint_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) uint_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) uint_2 rg;
  uint_2 get_xz() const restrict(cpu, amp) { return uint_2(__m_x, __m_z); }
  void set_xz(const uint_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) uint_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) uint_2 rb;
  uint_2 get_yx() const restrict(cpu, amp) { return uint_2(__m_y, __m_x); }
  void set_yx(const uint_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) uint_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) uint_2 gr;
  uint_2 get_yz() const restrict(cpu, amp) { return uint_2(__m_y, __m_z); }
  void set_yz(const uint_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) uint_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) uint_2 gb;
  uint_2 get_zx() const restrict(cpu, amp) { return uint_2(__m_z, __m_x); }
  void set_zx(const uint_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) uint_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) uint_2 br;
  uint_2 get_zy() const restrict(cpu, amp) { return uint_2(__m_z, __m_y); }
  void set_zy(const uint_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) uint_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) uint_2 bg;
  uint_3 get_xyz() const restrict(cpu, amp) { return uint_3(__m_x, __m_y, __m_z); }
  void set_xyz(const uint_3& v) restrict(cpu, amp) {
    const uint_3 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) uint_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) uint_3 rgb;
  uint_3 get_xzy() const restrict(cpu, amp) { return uint_3(__m_x, __m_z, __m_y); }
  void set_xzy(const uint_3& v) restrict(cpu, amp) {
    const uint_3 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) uint_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) uint_3 rbg;
  uint_3 get_yxz() const restrict(cpu, amp) { return uint_3(__m_y, __m_x, __m_z); }
  void set_yxz(const uint_3& v) restrict(cpu, amp) {
    const uint_3 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) uint_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) uint_3 grb;
  uint_3 get_yzx() const restrict(cpu, amp) { return uint_3(__m_y, __m_z, __m_x); }
  void set_yzx(const uint_3& v) restrict(cpu, amp) {
    const uint_3 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) uint_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) uint_3 gbr;
  uint_3 get_zxy() const restrict(cpu, amp) { return uint_3(__m_z, __m_x, __m_y); }
  void set_zxy(const uint_3& v) restrict(cpu, amp) {
    const uint_3 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) uint_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) uint_3 brg;
  uint_3 get_zyx() const restrict(cpu, amp) { return uint_3(__m_z, __m_y, __m_x); }
  void set_zyx(const uint_3& v) restrict(cpu, amp) {
    const uint_3 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) uint_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) uint_3 bgr;

  uint_3& operator+=(const uint_3& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    return *this;
  }
  friend uint_3 operator+(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a += b; }
  uint_3& operator-=(const uint_3& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    return *this;
  }
  friend uint_3 operator-(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a -= b; }
  uint_3& operator*=(const uint_3& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    return *this;
  }
  friend uint_3 operator*(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a *= b; }
  uint_3& operator/=(const uint_3& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    return *this;
  }
  friend uint_3 operator/(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a /= b; }
  uint_3& operator%=(const uint_3& o) restrict(cpu, amp) {
    __m_x %= o.__m_x;
    __m_y %= o.__m_y;
    __m_z %= o.__m_z;
    return *this;
  }
  friend uint_3 operator%(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a %= b; }
  uint_3& operator&=(const uint_3& o) restrict(cpu, amp) {
    __m_x &= o.__m_x;
    __m_y &= o.__m_y;
    __m_z &= o.__m_z;
    return *this;
  }
  friend uint_3 operator&(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a &= b; }
  uint_3& operator|=(const uint_3& o) restrict(cpu, amp) {
    __m_x |= o.__m_x;
    __m_y |= o.__m_y;
    __m_z |= o.__m_z;
    return *this;
  }
  friend uint_3 operator|(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a |= b; }
  uint_3& operator^=(const uint_3& o) restrict(cpu, amp) {
    __m_x ^= o.__m_x;
    __m_y ^= o.__m_y;
    __m_z ^= o.__m_z;
    return *this;
  }
  friend uint_3 operator^(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a ^= b; }
  uint_3& operator<<=(const uint_3& o) restrict(cpu, amp) {
    __m_x <<= o.__m_x;
    __m_y <<= o.__m_y;
    __m_z <<= o.__m_z;
    return *this;
  }
  friend uint_3 operator<<(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a <<= b; }
  uint_3& operator>>=(const uint_3& o) restrict(cpu, amp) {
    __m_x >>= o.__m_x;
    __m_y >>= o.__m_y;
    __m_z >>= o.__m_z;
    return *this;
  }
  friend uint_3 operator>>(uint_3 a, const uint_3& b) restrict(cpu, amp) { return a >>= b; }
  uint_3 operator~() const restrict(cpu, amp) { return uint_3(~__m_x, ~__m_y, ~__m_z); }
  uint_3& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    return *this;
  }
  uint_3 operator++(int) restrict(cpu, amp) {
    uint_3 r = *this;
    ++*this;
    return r;
  }
  uint_3& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    return *this;
  }
  uint_3 operator--(int) restrict(cpu, amp) {
    uint_3 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const uint_3& a, const uint_3& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z; }
  friend bool operator!=(const uint_3& a, const uint_3& b) restrict(cpu, amp) { return ! (a == b); }
};

class int_3 {
 public:
  typedef int value_type;
  static const int size = 3;

 private:
  typedef int scalar_type;
  scalar_type __m_x, __m_y, __m_z;

 public:
  int_3() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0) {}
  int_3(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  int_3(scalar_type vx, scalar_type vy, scalar_type vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  int_3(const int_3&) restrict(cpu, amp) = default;
  int_3& operator=(const int_3&) restrict(cpu, amp) = default;
  explicit int_3(const uint_3& o) restrict(cpu, amp);
  explicit int_3(const float_3& o) restrict(cpu, amp);
  explicit int_3(const double_3& o) restrict(cpu, amp);
  explicit int_3(const norm_3& o) restrict(cpu, amp);
  explicit int_3(const unorm_3& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  int_2 get_xy() const restrict(cpu, amp) { return int_2(__m_x, __m_y); }
  void set_xy(const int_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) int_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) int_2 rg;
  int_2 get_xz() const restrict(cpu, amp) { return int_2(__m_x, __m_z); }
  void set_xz(const int_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) int_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) int_2 rb;
  int_2 get_yx() const restrict(cpu, amp) { return int_2(__m_y, __m_x); }
  void set_yx(const int_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) int_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) int_2 gr;
  int_2 get_yz() const restrict(cpu, amp) { return int_2(__m_y, __m_z); }
  void set_yz(const int_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) int_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) int_2 gb;
  int_2 get_zx() const restrict(cpu, amp) { return int_2(__m_z, __m_x); }
  void set_zx(const int_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) int_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) int_2 br;
  int_2 get_zy() const restrict(cpu, amp) { return int_2(__m_z, __m_y); }
  void set_zy(const int_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) int_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) int_2 bg;
  int_3 get_xyz() const restrict(cpu, amp) { return int_3(__m_x, __m_y, __m_z); }
  void set_xyz(const int_3& v) restrict(cpu, amp) {
    const int_3 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) int_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) int_3 rgb;
  int_3 get_xzy() const restrict(cpu, amp) { return int_3(__m_x, __m_z, __m_y); }
  void set_xzy(const int_3& v) restrict(cpu, amp) {
    const int_3 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) int_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) int_3 rbg;
  int_3 get_yxz() const restrict(cpu, amp) { return int_3(__m_y, __m_x, __m_z); }
  void set_yxz(const int_3& v) restrict(cpu, amp) {
    const int_3 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) int_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) int_3 grb;
  int_3 get_yzx() const restrict(cpu, amp) { return int_3(__m_y, __m_z, __m_x); }
  void set_yzx(const int_3& v) restrict(cpu, amp) {
    const int_3 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) int_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) int_3 gbr;
  int_3 get_zxy() const restrict(cpu, amp) { return int_3(__m_z, __m_x, __m_y); }
  void set_zxy(const int_3& v) restrict(cpu, amp) {
    const int_3 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) int_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) int_3 brg;
  int_3 get_zyx() const restrict(cpu, amp) { return int_3(__m_z, __m_y, __m_x); }
  void set_zyx(const int_3& v) restrict(cpu, amp) {
    const int_3 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) int_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) int_3 bgr;

  int_3& operator+=(const int_3& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    return *this;
  }
  friend int_3 operator+(int_3 a, const int_3& b) restrict(cpu, amp) { return a += b; }
  int_3& operator-=(const int_3& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    return *this;
  }
  friend int_3 operator-(int_3 a, const int_3& b) restrict(cpu, amp) { return a -= b; }
  int_3& operator*=(const int_3& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    return *this;
  }
  friend int_3 operator*(int_3 a, const int_3& b) restrict(cpu, amp) { return a *= b; }
  int_3& operator/=(const int_3& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    return *this;
  }
  friend int_3 operator/(int_3 a, const int_3& b) restrict(cpu, amp) { return a /= b; }
  int_3& operator%=(const int_3& o) restrict(cpu, amp) {
    __m_x %= o.__m_x;
    __m_y %= o.__m_y;
    __m_z %= o.__m_z;
    return *this;
  }
  friend int_3 operator%(int_3 a, const int_3& b) restrict(cpu, amp) { return a %= b; }
  int_3& operator&=(const int_3& o) restrict(cpu, amp) {
    __m_x &= o.__m_x;
    __m_y &= o.__m_y;
    __m_z &= o.__m_z;
    return *this;
  }
  friend int_3 operator&(int_3 a, const int_3& b) restrict(cpu, amp) { return a &= b; }
  int_3& operator|=(const int_3& o) restrict(cpu, amp) {
    __m_x |= o.__m_x;
    __m_y |= o.__m_y;
    __m_z |= o.__m_z;
    return *this;
  }
  friend int_3 operator|(int_3 a, const int_3& b) restrict(cpu, amp) { return a |= b; }
  int_3& operator^=(const int_3& o) restrict(cpu, amp) {
    __m_x ^= o.__m_x;
    __m_y ^= o.__m_y;
    __m_z ^= o.__m_z;
    return *this;
  }
  friend int_3 operator^(int_3 a, const int_3& b) restrict(cpu, amp) { return a ^= b; }
  int_3& operator<<=(const int_3& o) restrict(cpu, amp) {
    __m_x <<= o.__m_x;
    __m_y <<= o.__m_y;
    __m_z <<= o.__m_z;
    return *this;
  }
  friend int_3 operator<<(int_3 a, const int_3& b) restrict(cpu, amp) { return a <<= b; }
  int_3& operator>>=(const int_3& o) restrict(cpu, amp) {
    __m_x >>= o.__m_x;
    __m_y >>= o.__m_y;
    __m_z >>= o.__m_z;
    return *this;
  }
  friend int_3 operator>>(int_3 a, const int_3& b) restrict(cpu, amp) { return a >>= b; }
  int_3 operator-() const restrict(cpu, amp) { return int_3(-__m_x, -__m_y, -__m_z); }
  int_3 operator~() const restrict(cpu, amp) { return int_3(~__m_x, ~__m_y, ~__m_z); }
  int_3& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    return *this;
  }
  int_3 operator++(int) restrict(cpu, amp) {
    int_3 r = *this;
    ++*this;
    return r;
  }
  int_3& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    return *this;
  }
  int_3 operator--(int) restrict(cpu, amp) {
    int_3 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const int_3& a, const int_3& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z; }
  friend bool operator!=(const int_3& a, const int_3& b) restrict(cpu, amp) { return ! (a == b); }
};

class float_3 {
 public:
  typedef float value_type;
  static const int size = 3;

 private:
  typedef float scalar_type;
  scalar_type __m_x, __m_y, __m_z;

 public:
  float_3() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0) {}
  float_3(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  float_3(scalar_type vx, scalar_type vy, scalar_type vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  float_3(const float_3&) restrict(cpu, amp) = default;
  float_3& operator=(const float_3&) restrict(cpu, amp) = default;
  explicit float_3(const uint_3& o) restrict(cpu, amp);
  explicit float_3(const int_3& o) restrict(cpu, amp);
  explicit float_3(const double_3& o) restrict(cpu, amp);
  explicit float_3(const norm_3& o) restrict(cpu, amp);
  explicit float_3(const unorm_3& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  float_2 get_xy() const restrict(cpu, amp) { return float_2(__m_x, __m_y); }
  void set_xy(const float_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) float_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) float_2 rg;
  float_2 get_xz() const restrict(cpu, amp) { return float_2(__m_x, __m_z); }
  void set_xz(const float_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) float_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) float_2 rb;
  float_2 get_yx() const restrict(cpu, amp) { return float_2(__m_y, __m_x); }
  void set_yx(const float_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) float_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) float_2 gr;
  float_2 get_yz() const restrict(cpu, amp) { return float_2(__m_y, __m_z); }
  void set_yz(const float_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) float_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) float_2 gb;
  float_2 get_zx() const restrict(cpu, amp) { return float_2(__m_z, __m_x); }
  void set_zx(const float_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) float_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) float_2 br;
  float_2 get_zy() const restrict(cpu, amp) { return float_2(__m_z, __m_y); }
  void set_zy(const float_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) float_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) float_2 bg;
  float_3 get_xyz() const restrict(cpu, amp) { return float_3(__m_x, __m_y, __m_z); }
  void set_xyz(const float_3& v) restrict(cpu, amp) {
    const float_3 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) float_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) float_3 rgb;
  float_3 get_xzy() const restrict(cpu, amp) { return float_3(__m_x, __m_z, __m_y); }
  void set_xzy(const float_3& v) restrict(cpu, amp) {
    const float_3 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) float_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) float_3 rbg;
  float_3 get_yxz() const restrict(cpu, amp) { return float_3(__m_y, __m_x, __m_z); }
  void set_yxz(const float_3& v) restrict(cpu, amp) {
    const float_3 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) float_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) float_3 grb;
  float_3 get_yzx() const restrict(cpu, amp) { return float_3(__m_y, __m_z, __m_x); }
  void set_yzx(const float_3& v) restrict(cpu, amp) {
    const float_3 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) float_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) float_3 gbr;
  float_3 get_zxy() const restrict(cpu, amp) { return float_3(__m_z, __m_x, __m_y); }
  void set_zxy(const float_3& v) restrict(cpu, amp) {
    const float_3 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) float_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) float_3 brg;
  float_3 get_zyx() const restrict(cpu, amp) { return float_3(__m_z, __m_y, __m_x); }
  void set_zyx(const float_3& v) restrict(cpu, amp) {
    const float_3 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) float_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) float_3 bgr;

  float_3& operator+=(const float_3& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    return *this;
  }
  friend float_3 operator+(float_3 a, const float_3& b) restrict(cpu, amp) { return a += b; }
  float_3& operator-=(const float_3& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    return *this;
  }
  friend float_3 operator-(float_3 a, const float_3& b) restrict(cpu, amp) { return a -= b; }
  float_3& operator*=(const float_3& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    return *this;
  }
  friend float_3 operator*(float_3 a, const float_3& b) restrict(cpu, amp) { return a *= b; }
  float_3& operator/=(const float_3& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    return *this;
  }
  friend float_3 operator/(float_3 a, const float_3& b) restrict(cpu, amp) { return a /= b; }
  float_3 operator-() const restrict(cpu, amp) { return float_3(-__m_x, -__m_y, -__m_z); }
  float_3& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    return *this;
  }
  float_3 operator++(int) restrict(cpu, amp) {
    float_3 r = *this;
    ++*this;
    return r;
  }
  float_3& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    return *this;
  }
  float_3 operator--(int) restrict(cpu, amp) {
    float_3 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const float_3& a, const float_3& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z; }
  friend bool operator!=(const float_3& a, const float_3& b) restrict(cpu, amp) { return ! (a == b); }
};

class double_3 {
 public:
  typedef double value_type;
  static const int size = 3;

 private:
  typedef double scalar_type;
  scalar_type __m_x, __m_y, __m_z;

 public:
  double_3() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0) {}
  double_3(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  double_3(scalar_type vx, scalar_type vy, scalar_type vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  double_3(const double_3&) restrict(cpu, amp) = default;
  double_3& operator=(const double_3&) restrict(cpu, amp) = default;
  explicit double_3(const uint_3& o) restrict(cpu, amp);
  explicit double_3(const int_3& o) restrict(cpu, amp);
  explicit double_3(const float_3& o) restrict(cpu, amp);
  explicit double_3(const norm_3& o) restrict(cpu, amp);
  explicit double_3(const unorm_3& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  double_2 get_xy() const restrict(cpu, amp) { return double_2(__m_x, __m_y); }
  void set_xy(const double_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) double_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) double_2 rg;
  double_2 get_xz() const restrict(cpu, amp) { return double_2(__m_x, __m_z); }
  void set_xz(const double_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) double_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) double_2 rb;
  double_2 get_yx() const restrict(cpu, amp) { return double_2(__m_y, __m_x); }
  void set_yx(const double_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) double_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) double_2 gr;
  double_2 get_yz() const restrict(cpu, amp) { return double_2(__m_y, __m_z); }
  void set_yz(const double_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) double_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) double_2 gb;
  double_2 get_zx() const restrict(cpu, amp) { return double_2(__m_z, __m_x); }
  void set_zx(const double_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) double_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) double_2 br;
  double_2 get_zy() const restrict(cpu, amp) { return double_2(__m_z, __m_y); }
  void set_zy(const double_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) double_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) double_2 bg;
  double_3 get_xyz() const restrict(cpu, amp) { return double_3(__m_x, __m_y, __m_z); }
  void set_xyz(const double_3& v) restrict(cpu, amp) {
    const double_3 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) double_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) double_3 rgb;
  double_3 get_xzy() const restrict(cpu, amp) { return double_3(__m_x, __m_z, __m_y); }
  void set_xzy(const double_3& v) restrict(cpu, amp) {
    const double_3 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) double_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) double_3 rbg;
  double_3 get_yxz() const restrict(cpu, amp) { return double_3(__m_y, __m_x, __m_z); }
  void set_yxz(const double_3& v) restrict(cpu, amp) {
    const double_3 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) double_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) double_3 grb;
  double_3 get_yzx() const restrict(cpu, amp) { return double_3(__m_y, __m_z, __m_x); }
  void set_yzx(const double_3& v) restrict(cpu, amp) {
    const double_3 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) double_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) double_3 gbr;
  double_3 get_zxy() const restrict(cpu, amp) { return double_3(__m_z, __m_x, __m_y); }
  void set_zxy(const double_3& v) restrict(cpu, amp) {
    const double_3 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) double_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) double_3 brg;
  double_3 get_zyx() const restrict(cpu, amp) { return double_3(__m_z, __m_y, __m_x); }
  void set_zyx(const double_3& v) restrict(cpu, amp) {
    const double_3 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) double_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) double_3 bgr;

  double_3& operator+=(const double_3& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    return *this;
  }
  friend double_3 operator+(double_3 a, const double_3& b) restrict(cpu, amp) { return a += b; }
  double_3& operator-=(const double_3& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    return *this;
  }
  friend double_3 operator-(double_3 a, const double_3& b) restrict(cpu, amp) { return a -= b; }
  double_3& operator*=(const double_3& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    return *this;
  }
  friend double_3 operator*(double_3 a, const double_3& b) restrict(cpu, amp) { return a *= b; }
  double_3& operator/=(const double_3& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    return *this;
  }
  friend double_3 operator/(double_3 a, const double_3& b) restrict(cpu, amp) { return a /= b; }
  double_3 operator-() const restrict(cpu, amp) { return double_3(-__m_x, -__m_y, -__m_z); }
  double_3& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    return *this;
  }
  double_3 operator++(int) restrict(cpu, amp) {
    double_3 r = *this;
    ++*this;
    return r;
  }
  double_3& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    return *this;
  }
  double_3 operator--(int) restrict(cpu, amp) {
    double_3 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const double_3& a, const double_3& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z; }
  friend bool operator!=(const double_3& a, const double_3& b) restrict(cpu, amp) { return ! (a == b); }
};

class norm_3 {
 public:
  typedef norm value_type;
  static const int size = 3;

 private:
  typedef norm scalar_type;
  scalar_type __m_x, __m_y, __m_z;

 public:
  norm_3() restrict(cpu, amp) : __m_x(scalar_type()), __m_y(scalar_type()), __m_z(scalar_type()) {}
  norm_3(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  norm_3(scalar_type vx, scalar_type vy, scalar_type vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  // From float and unorm components, as MSVC's C++ AMP has them.
  explicit norm_3(float v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  norm_3(float vx, float vy, float vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  explicit norm_3(unorm v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  norm_3(unorm vx, unorm vy, unorm vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  norm_3(const norm_3&) restrict(cpu, amp) = default;
  norm_3& operator=(const norm_3&) restrict(cpu, amp) = default;
  explicit norm_3(const uint_3& o) restrict(cpu, amp);
  explicit norm_3(const int_3& o) restrict(cpu, amp);
  explicit norm_3(const float_3& o) restrict(cpu, amp);
  explicit norm_3(const double_3& o) restrict(cpu, amp);
  explicit norm_3(const unorm_3& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  norm_2 get_xy() const restrict(cpu, amp) { return norm_2(__m_x, __m_y); }
  void set_xy(const norm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) norm_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) norm_2 rg;
  norm_2 get_xz() const restrict(cpu, amp) { return norm_2(__m_x, __m_z); }
  void set_xz(const norm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) norm_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) norm_2 rb;
  norm_2 get_yx() const restrict(cpu, amp) { return norm_2(__m_y, __m_x); }
  void set_yx(const norm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) norm_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) norm_2 gr;
  norm_2 get_yz() const restrict(cpu, amp) { return norm_2(__m_y, __m_z); }
  void set_yz(const norm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) norm_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) norm_2 gb;
  norm_2 get_zx() const restrict(cpu, amp) { return norm_2(__m_z, __m_x); }
  void set_zx(const norm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) norm_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) norm_2 br;
  norm_2 get_zy() const restrict(cpu, amp) { return norm_2(__m_z, __m_y); }
  void set_zy(const norm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) norm_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) norm_2 bg;
  norm_3 get_xyz() const restrict(cpu, amp) { return norm_3(__m_x, __m_y, __m_z); }
  void set_xyz(const norm_3& v) restrict(cpu, amp) {
    const norm_3 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) norm_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) norm_3 rgb;
  norm_3 get_xzy() const restrict(cpu, amp) { return norm_3(__m_x, __m_z, __m_y); }
  void set_xzy(const norm_3& v) restrict(cpu, amp) {
    const norm_3 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) norm_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) norm_3 rbg;
  norm_3 get_yxz() const restrict(cpu, amp) { return norm_3(__m_y, __m_x, __m_z); }
  void set_yxz(const norm_3& v) restrict(cpu, amp) {
    const norm_3 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) norm_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) norm_3 grb;
  norm_3 get_yzx() const restrict(cpu, amp) { return norm_3(__m_y, __m_z, __m_x); }
  void set_yzx(const norm_3& v) restrict(cpu, amp) {
    const norm_3 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) norm_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) norm_3 gbr;
  norm_3 get_zxy() const restrict(cpu, amp) { return norm_3(__m_z, __m_x, __m_y); }
  void set_zxy(const norm_3& v) restrict(cpu, amp) {
    const norm_3 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) norm_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) norm_3 brg;
  norm_3 get_zyx() const restrict(cpu, amp) { return norm_3(__m_z, __m_y, __m_x); }
  void set_zyx(const norm_3& v) restrict(cpu, amp) {
    const norm_3 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) norm_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) norm_3 bgr;

  norm_3& operator+=(const norm_3& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    return *this;
  }
  friend norm_3 operator+(norm_3 a, const norm_3& b) restrict(cpu, amp) { return a += b; }
  norm_3& operator-=(const norm_3& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    return *this;
  }
  friend norm_3 operator-(norm_3 a, const norm_3& b) restrict(cpu, amp) { return a -= b; }
  norm_3& operator*=(const norm_3& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    return *this;
  }
  friend norm_3 operator*(norm_3 a, const norm_3& b) restrict(cpu, amp) { return a *= b; }
  norm_3& operator/=(const norm_3& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    return *this;
  }
  friend norm_3 operator/(norm_3 a, const norm_3& b) restrict(cpu, amp) { return a /= b; }
  norm_3 operator-() const restrict(cpu, amp) { return norm_3(-__m_x, -__m_y, -__m_z); }
  norm_3& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    return *this;
  }
  norm_3 operator++(int) restrict(cpu, amp) {
    norm_3 r = *this;
    ++*this;
    return r;
  }
  norm_3& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    return *this;
  }
  norm_3 operator--(int) restrict(cpu, amp) {
    norm_3 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const norm_3& a, const norm_3& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z; }
  friend bool operator!=(const norm_3& a, const norm_3& b) restrict(cpu, amp) { return ! (a == b); }
};

class unorm_3 {
 public:
  typedef unorm value_type;
  static const int size = 3;

 private:
  typedef unorm scalar_type;
  scalar_type __m_x, __m_y, __m_z;

 public:
  unorm_3() restrict(cpu, amp) : __m_x(scalar_type()), __m_y(scalar_type()), __m_z(scalar_type()) {}
  unorm_3(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  unorm_3(scalar_type vx, scalar_type vy, scalar_type vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  // From float components, as MSVC's C++ AMP has them.
  explicit unorm_3(float v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v) {}
  unorm_3(float vx, float vy, float vz) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz) {}
  unorm_3(const unorm_3&) restrict(cpu, amp) = default;
  unorm_3& operator=(const unorm_3&) restrict(cpu, amp) = default;
  explicit unorm_3(const uint_3& o) restrict(cpu, amp);
  explicit unorm_3(const int_3& o) restrict(cpu, amp);
  explicit unorm_3(const float_3& o) restrict(cpu, amp);
  explicit unorm_3(const double_3& o) restrict(cpu, amp);
  explicit unorm_3(const norm_3& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  unorm_2 get_xy() const restrict(cpu, amp) { return unorm_2(__m_x, __m_y); }
  void set_xy(const unorm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) unorm_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) unorm_2 rg;
  unorm_2 get_xz() const restrict(cpu, amp) { return unorm_2(__m_x, __m_z); }
  void set_xz(const unorm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) unorm_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) unorm_2 rb;
  unorm_2 get_yx() const restrict(cpu, amp) { return unorm_2(__m_y, __m_x); }
  void set_yx(const unorm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) unorm_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) unorm_2 gr;
  unorm_2 get_yz() const restrict(cpu, amp) { return unorm_2(__m_y, __m_z); }
  void set_yz(const unorm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) unorm_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) unorm_2 gb;
  unorm_2 get_zx() const restrict(cpu, amp) { return unorm_2(__m_z, __m_x); }
  void set_zx(const unorm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) unorm_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) unorm_2 br;
  unorm_2 get_zy() const restrict(cpu, amp) { return unorm_2(__m_z, __m_y); }
  void set_zy(const unorm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) unorm_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) unorm_2 bg;
  unorm_3 get_xyz() const restrict(cpu, amp) { return unorm_3(__m_x, __m_y, __m_z); }
  void set_xyz(const unorm_3& v) restrict(cpu, amp) {
    const unorm_3 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) unorm_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) unorm_3 rgb;
  unorm_3 get_xzy() const restrict(cpu, amp) { return unorm_3(__m_x, __m_z, __m_y); }
  void set_xzy(const unorm_3& v) restrict(cpu, amp) {
    const unorm_3 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) unorm_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) unorm_3 rbg;
  unorm_3 get_yxz() const restrict(cpu, amp) { return unorm_3(__m_y, __m_x, __m_z); }
  void set_yxz(const unorm_3& v) restrict(cpu, amp) {
    const unorm_3 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) unorm_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) unorm_3 grb;
  unorm_3 get_yzx() const restrict(cpu, amp) { return unorm_3(__m_y, __m_z, __m_x); }
  void set_yzx(const unorm_3& v) restrict(cpu, amp) {
    const unorm_3 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) unorm_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) unorm_3 gbr;
  unorm_3 get_zxy() const restrict(cpu, amp) { return unorm_3(__m_z, __m_x, __m_y); }
  void set_zxy(const unorm_3& v) restrict(cpu, amp) {
    const unorm_3 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) unorm_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) unorm_3 brg;
  unorm_3 get_zyx() const restrict(cpu, amp) { return unorm_3(__m_z, __m_y, __m_x); }
  void set_zyx(const unorm_3& v) restrict(cpu, amp) {
    const unorm_3 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) unorm_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) unorm_3 bgr;

  unorm_3& operator+=(const unorm_3& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    return *this;
  }
  friend unorm_3 operator+(unorm_3 a, const unorm_3& b) restrict(cpu, amp) { return a += b; }
  unorm_3& operator-=(const unorm_3& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    return *this;
  }
  friend unorm_3 operator-(unorm_3 a, const unorm_3& b) restrict(cpu, amp) { return a -= b; }
  unorm_3& operator*=(const unorm_3& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    return *this;
  }
  friend unorm_3 operator*(unorm_3 a, const unorm_3& b) restrict(cpu, amp) { return a *= b; }
  unorm_3& operator/=(const unorm_3& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    return *this;
  }
  friend unorm_3 operator/(unorm_3 a, const unorm_3& b) restrict(cpu, amp) { return a /= b; }
  unorm_3& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    return *this;
  }
  unorm_3 operator++(int) restrict(cpu, amp) {
    unorm_3 r = *this;
    ++*this;
    return r;
  }
  unorm_3& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    return *this;
  }
  unorm_3 operator--(int) restrict(cpu, amp) {
    unorm_3 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const unorm_3& a, const unorm_3& b) restrict(cpu, amp) { return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z; }
  friend bool operator!=(const unorm_3& a, const unorm_3& b) restrict(cpu, amp) { return ! (a == b); }
};

class uint_4 {
 public:
  typedef unsigned int value_type;
  static const int size = 4;

 private:
  typedef unsigned int scalar_type;
  scalar_type __m_x, __m_y, __m_z, __m_w;

 public:
  uint_4() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0), __m_w(0) {}
  uint_4(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  uint_4(scalar_type vx, scalar_type vy, scalar_type vz, scalar_type vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  uint_4(const uint_4&) restrict(cpu, amp) = default;
  uint_4& operator=(const uint_4&) restrict(cpu, amp) = default;
  explicit uint_4(const int_4& o) restrict(cpu, amp);
  explicit uint_4(const float_4& o) restrict(cpu, amp);
  explicit uint_4(const double_4& o) restrict(cpu, amp);
  explicit uint_4(const norm_4& o) restrict(cpu, amp);
  explicit uint_4(const unorm_4& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  scalar_type get_w() const restrict(cpu, amp) { return __m_w; }
  void set_w(scalar_type v) restrict(cpu, amp) { __m_w = v; }
  scalar_type& ref_w() restrict(cpu, amp) { return __m_w; }
  scalar_type& ref_a() restrict(cpu, amp) { return __m_w; }
  __declspec(property(get = get_w, put = set_w)) scalar_type w;
  __declspec(property(get = get_w, put = set_w)) scalar_type a;
  uint_2 get_xy() const restrict(cpu, amp) { return uint_2(__m_x, __m_y); }
  void set_xy(const uint_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) uint_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) uint_2 rg;
  uint_2 get_xz() const restrict(cpu, amp) { return uint_2(__m_x, __m_z); }
  void set_xz(const uint_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) uint_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) uint_2 rb;
  uint_2 get_xw() const restrict(cpu, amp) { return uint_2(__m_x, __m_w); }
  void set_xw(const uint_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_xw, put = set_xw)) uint_2 xw;
  __declspec(property(get = get_xw, put = set_xw)) uint_2 ra;
  uint_2 get_yx() const restrict(cpu, amp) { return uint_2(__m_y, __m_x); }
  void set_yx(const uint_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) uint_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) uint_2 gr;
  uint_2 get_yz() const restrict(cpu, amp) { return uint_2(__m_y, __m_z); }
  void set_yz(const uint_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) uint_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) uint_2 gb;
  uint_2 get_yw() const restrict(cpu, amp) { return uint_2(__m_y, __m_w); }
  void set_yw(const uint_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_yw, put = set_yw)) uint_2 yw;
  __declspec(property(get = get_yw, put = set_yw)) uint_2 ga;
  uint_2 get_zx() const restrict(cpu, amp) { return uint_2(__m_z, __m_x); }
  void set_zx(const uint_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) uint_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) uint_2 br;
  uint_2 get_zy() const restrict(cpu, amp) { return uint_2(__m_z, __m_y); }
  void set_zy(const uint_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) uint_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) uint_2 bg;
  uint_2 get_zw() const restrict(cpu, amp) { return uint_2(__m_z, __m_w); }
  void set_zw(const uint_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_zw, put = set_zw)) uint_2 zw;
  __declspec(property(get = get_zw, put = set_zw)) uint_2 ba;
  uint_2 get_wx() const restrict(cpu, amp) { return uint_2(__m_w, __m_x); }
  void set_wx(const uint_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_wx, put = set_wx)) uint_2 wx;
  __declspec(property(get = get_wx, put = set_wx)) uint_2 ar;
  uint_2 get_wy() const restrict(cpu, amp) { return uint_2(__m_w, __m_y); }
  void set_wy(const uint_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_wy, put = set_wy)) uint_2 wy;
  __declspec(property(get = get_wy, put = set_wy)) uint_2 ag;
  uint_2 get_wz() const restrict(cpu, amp) { return uint_2(__m_w, __m_z); }
  void set_wz(const uint_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_wz, put = set_wz)) uint_2 wz;
  __declspec(property(get = get_wz, put = set_wz)) uint_2 ab;
  uint_3 get_xyz() const restrict(cpu, amp) { return uint_3(__m_x, __m_y, __m_z); }
  void set_xyz(const uint_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) uint_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) uint_3 rgb;
  uint_3 get_xyw() const restrict(cpu, amp) { return uint_3(__m_x, __m_y, __m_w); }
  void set_xyw(const uint_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xyw, put = set_xyw)) uint_3 xyw;
  __declspec(property(get = get_xyw, put = set_xyw)) uint_3 rga;
  uint_3 get_xzy() const restrict(cpu, amp) { return uint_3(__m_x, __m_z, __m_y); }
  void set_xzy(const uint_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) uint_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) uint_3 rbg;
  uint_3 get_xzw() const restrict(cpu, amp) { return uint_3(__m_x, __m_z, __m_w); }
  void set_xzw(const uint_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xzw, put = set_xzw)) uint_3 xzw;
  __declspec(property(get = get_xzw, put = set_xzw)) uint_3 rba;
  uint_3 get_xwy() const restrict(cpu, amp) { return uint_3(__m_x, __m_w, __m_y); }
  void set_xwy(const uint_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xwy, put = set_xwy)) uint_3 xwy;
  __declspec(property(get = get_xwy, put = set_xwy)) uint_3 rag;
  uint_3 get_xwz() const restrict(cpu, amp) { return uint_3(__m_x, __m_w, __m_z); }
  void set_xwz(const uint_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xwz, put = set_xwz)) uint_3 xwz;
  __declspec(property(get = get_xwz, put = set_xwz)) uint_3 rab;
  uint_3 get_yxz() const restrict(cpu, amp) { return uint_3(__m_y, __m_x, __m_z); }
  void set_yxz(const uint_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) uint_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) uint_3 grb;
  uint_3 get_yxw() const restrict(cpu, amp) { return uint_3(__m_y, __m_x, __m_w); }
  void set_yxw(const uint_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yxw, put = set_yxw)) uint_3 yxw;
  __declspec(property(get = get_yxw, put = set_yxw)) uint_3 gra;
  uint_3 get_yzx() const restrict(cpu, amp) { return uint_3(__m_y, __m_z, __m_x); }
  void set_yzx(const uint_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) uint_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) uint_3 gbr;
  uint_3 get_yzw() const restrict(cpu, amp) { return uint_3(__m_y, __m_z, __m_w); }
  void set_yzw(const uint_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yzw, put = set_yzw)) uint_3 yzw;
  __declspec(property(get = get_yzw, put = set_yzw)) uint_3 gba;
  uint_3 get_ywx() const restrict(cpu, amp) { return uint_3(__m_y, __m_w, __m_x); }
  void set_ywx(const uint_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_ywx, put = set_ywx)) uint_3 ywx;
  __declspec(property(get = get_ywx, put = set_ywx)) uint_3 gar;
  uint_3 get_ywz() const restrict(cpu, amp) { return uint_3(__m_y, __m_w, __m_z); }
  void set_ywz(const uint_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_ywz, put = set_ywz)) uint_3 ywz;
  __declspec(property(get = get_ywz, put = set_ywz)) uint_3 gab;
  uint_3 get_zxy() const restrict(cpu, amp) { return uint_3(__m_z, __m_x, __m_y); }
  void set_zxy(const uint_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) uint_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) uint_3 brg;
  uint_3 get_zxw() const restrict(cpu, amp) { return uint_3(__m_z, __m_x, __m_w); }
  void set_zxw(const uint_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zxw, put = set_zxw)) uint_3 zxw;
  __declspec(property(get = get_zxw, put = set_zxw)) uint_3 bra;
  uint_3 get_zyx() const restrict(cpu, amp) { return uint_3(__m_z, __m_y, __m_x); }
  void set_zyx(const uint_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) uint_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) uint_3 bgr;
  uint_3 get_zyw() const restrict(cpu, amp) { return uint_3(__m_z, __m_y, __m_w); }
  void set_zyw(const uint_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zyw, put = set_zyw)) uint_3 zyw;
  __declspec(property(get = get_zyw, put = set_zyw)) uint_3 bga;
  uint_3 get_zwx() const restrict(cpu, amp) { return uint_3(__m_z, __m_w, __m_x); }
  void set_zwx(const uint_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zwx, put = set_zwx)) uint_3 zwx;
  __declspec(property(get = get_zwx, put = set_zwx)) uint_3 bar;
  uint_3 get_zwy() const restrict(cpu, amp) { return uint_3(__m_z, __m_w, __m_y); }
  void set_zwy(const uint_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zwy, put = set_zwy)) uint_3 zwy;
  __declspec(property(get = get_zwy, put = set_zwy)) uint_3 bag;
  uint_3 get_wxy() const restrict(cpu, amp) { return uint_3(__m_w, __m_x, __m_y); }
  void set_wxy(const uint_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wxy, put = set_wxy)) uint_3 wxy;
  __declspec(property(get = get_wxy, put = set_wxy)) uint_3 arg;
  uint_3 get_wxz() const restrict(cpu, amp) { return uint_3(__m_w, __m_x, __m_z); }
  void set_wxz(const uint_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wxz, put = set_wxz)) uint_3 wxz;
  __declspec(property(get = get_wxz, put = set_wxz)) uint_3 arb;
  uint_3 get_wyx() const restrict(cpu, amp) { return uint_3(__m_w, __m_y, __m_x); }
  void set_wyx(const uint_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wyx, put = set_wyx)) uint_3 wyx;
  __declspec(property(get = get_wyx, put = set_wyx)) uint_3 agr;
  uint_3 get_wyz() const restrict(cpu, amp) { return uint_3(__m_w, __m_y, __m_z); }
  void set_wyz(const uint_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wyz, put = set_wyz)) uint_3 wyz;
  __declspec(property(get = get_wyz, put = set_wyz)) uint_3 agb;
  uint_3 get_wzx() const restrict(cpu, amp) { return uint_3(__m_w, __m_z, __m_x); }
  void set_wzx(const uint_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wzx, put = set_wzx)) uint_3 wzx;
  __declspec(property(get = get_wzx, put = set_wzx)) uint_3 abr;
  uint_3 get_wzy() const restrict(cpu, amp) { return uint_3(__m_w, __m_z, __m_y); }
  void set_wzy(const uint_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wzy, put = set_wzy)) uint_3 wzy;
  __declspec(property(get = get_wzy, put = set_wzy)) uint_3 abg;
  uint_4 get_xyzw() const restrict(cpu, amp) { return uint_4(__m_x, __m_y, __m_z, __m_w); }
  void set_xyzw(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xyzw, put = set_xyzw)) uint_4 xyzw;
  __declspec(property(get = get_xyzw, put = set_xyzw)) uint_4 rgba;
  uint_4 get_xywz() const restrict(cpu, amp) { return uint_4(__m_x, __m_y, __m_w, __m_z); }
  void set_xywz(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xywz, put = set_xywz)) uint_4 xywz;
  __declspec(property(get = get_xywz, put = set_xywz)) uint_4 rgab;
  uint_4 get_xzyw() const restrict(cpu, amp) { return uint_4(__m_x, __m_z, __m_y, __m_w); }
  void set_xzyw(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xzyw, put = set_xzyw)) uint_4 xzyw;
  __declspec(property(get = get_xzyw, put = set_xzyw)) uint_4 rbga;
  uint_4 get_xzwy() const restrict(cpu, amp) { return uint_4(__m_x, __m_z, __m_w, __m_y); }
  void set_xzwy(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xzwy, put = set_xzwy)) uint_4 xzwy;
  __declspec(property(get = get_xzwy, put = set_xzwy)) uint_4 rbag;
  uint_4 get_xwyz() const restrict(cpu, amp) { return uint_4(__m_x, __m_w, __m_y, __m_z); }
  void set_xwyz(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xwyz, put = set_xwyz)) uint_4 xwyz;
  __declspec(property(get = get_xwyz, put = set_xwyz)) uint_4 ragb;
  uint_4 get_xwzy() const restrict(cpu, amp) { return uint_4(__m_x, __m_w, __m_z, __m_y); }
  void set_xwzy(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xwzy, put = set_xwzy)) uint_4 xwzy;
  __declspec(property(get = get_xwzy, put = set_xwzy)) uint_4 rabg;
  uint_4 get_yxzw() const restrict(cpu, amp) { return uint_4(__m_y, __m_x, __m_z, __m_w); }
  void set_yxzw(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yxzw, put = set_yxzw)) uint_4 yxzw;
  __declspec(property(get = get_yxzw, put = set_yxzw)) uint_4 grba;
  uint_4 get_yxwz() const restrict(cpu, amp) { return uint_4(__m_y, __m_x, __m_w, __m_z); }
  void set_yxwz(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_yxwz, put = set_yxwz)) uint_4 yxwz;
  __declspec(property(get = get_yxwz, put = set_yxwz)) uint_4 grab;
  uint_4 get_yzxw() const restrict(cpu, amp) { return uint_4(__m_y, __m_z, __m_x, __m_w); }
  void set_yzxw(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yzxw, put = set_yzxw)) uint_4 yzxw;
  __declspec(property(get = get_yzxw, put = set_yzxw)) uint_4 gbra;
  uint_4 get_yzwx() const restrict(cpu, amp) { return uint_4(__m_y, __m_z, __m_w, __m_x); }
  void set_yzwx(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_yzwx, put = set_yzwx)) uint_4 yzwx;
  __declspec(property(get = get_yzwx, put = set_yzwx)) uint_4 gbar;
  uint_4 get_ywxz() const restrict(cpu, amp) { return uint_4(__m_y, __m_w, __m_x, __m_z); }
  void set_ywxz(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_ywxz, put = set_ywxz)) uint_4 ywxz;
  __declspec(property(get = get_ywxz, put = set_ywxz)) uint_4 garb;
  uint_4 get_ywzx() const restrict(cpu, amp) { return uint_4(__m_y, __m_w, __m_z, __m_x); }
  void set_ywzx(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_ywzx, put = set_ywzx)) uint_4 ywzx;
  __declspec(property(get = get_ywzx, put = set_ywzx)) uint_4 gabr;
  uint_4 get_zxyw() const restrict(cpu, amp) { return uint_4(__m_z, __m_x, __m_y, __m_w); }
  void set_zxyw(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zxyw, put = set_zxyw)) uint_4 zxyw;
  __declspec(property(get = get_zxyw, put = set_zxyw)) uint_4 brga;
  uint_4 get_zxwy() const restrict(cpu, amp) { return uint_4(__m_z, __m_x, __m_w, __m_y); }
  void set_zxwy(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zxwy, put = set_zxwy)) uint_4 zxwy;
  __declspec(property(get = get_zxwy, put = set_zxwy)) uint_4 brag;
  uint_4 get_zyxw() const restrict(cpu, amp) { return uint_4(__m_z, __m_y, __m_x, __m_w); }
  void set_zyxw(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zyxw, put = set_zyxw)) uint_4 zyxw;
  __declspec(property(get = get_zyxw, put = set_zyxw)) uint_4 bgra;
  uint_4 get_zywx() const restrict(cpu, amp) { return uint_4(__m_z, __m_y, __m_w, __m_x); }
  void set_zywx(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zywx, put = set_zywx)) uint_4 zywx;
  __declspec(property(get = get_zywx, put = set_zywx)) uint_4 bgar;
  uint_4 get_zwxy() const restrict(cpu, amp) { return uint_4(__m_z, __m_w, __m_x, __m_y); }
  void set_zwxy(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zwxy, put = set_zwxy)) uint_4 zwxy;
  __declspec(property(get = get_zwxy, put = set_zwxy)) uint_4 barg;
  uint_4 get_zwyx() const restrict(cpu, amp) { return uint_4(__m_z, __m_w, __m_y, __m_x); }
  void set_zwyx(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zwyx, put = set_zwyx)) uint_4 zwyx;
  __declspec(property(get = get_zwyx, put = set_zwyx)) uint_4 bagr;
  uint_4 get_wxyz() const restrict(cpu, amp) { return uint_4(__m_w, __m_x, __m_y, __m_z); }
  void set_wxyz(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wxyz, put = set_wxyz)) uint_4 wxyz;
  __declspec(property(get = get_wxyz, put = set_wxyz)) uint_4 argb;
  uint_4 get_wxzy() const restrict(cpu, amp) { return uint_4(__m_w, __m_x, __m_z, __m_y); }
  void set_wxzy(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wxzy, put = set_wxzy)) uint_4 wxzy;
  __declspec(property(get = get_wxzy, put = set_wxzy)) uint_4 arbg;
  uint_4 get_wyxz() const restrict(cpu, amp) { return uint_4(__m_w, __m_y, __m_x, __m_z); }
  void set_wyxz(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wyxz, put = set_wyxz)) uint_4 wyxz;
  __declspec(property(get = get_wyxz, put = set_wyxz)) uint_4 agrb;
  uint_4 get_wyzx() const restrict(cpu, amp) { return uint_4(__m_w, __m_y, __m_z, __m_x); }
  void set_wyzx(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wyzx, put = set_wyzx)) uint_4 wyzx;
  __declspec(property(get = get_wyzx, put = set_wyzx)) uint_4 agbr;
  uint_4 get_wzxy() const restrict(cpu, amp) { return uint_4(__m_w, __m_z, __m_x, __m_y); }
  void set_wzxy(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wzxy, put = set_wzxy)) uint_4 wzxy;
  __declspec(property(get = get_wzxy, put = set_wzxy)) uint_4 abrg;
  uint_4 get_wzyx() const restrict(cpu, amp) { return uint_4(__m_w, __m_z, __m_y, __m_x); }
  void set_wzyx(const uint_4& v) restrict(cpu, amp) {
    const uint_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wzyx, put = set_wzyx)) uint_4 wzyx;
  __declspec(property(get = get_wzyx, put = set_wzyx)) uint_4 abgr;

  uint_4& operator+=(const uint_4& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    __m_w += o.__m_w;
    return *this;
  }
  friend uint_4 operator+(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a += b; }
  uint_4& operator-=(const uint_4& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    __m_w -= o.__m_w;
    return *this;
  }
  friend uint_4 operator-(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a -= b; }
  uint_4& operator*=(const uint_4& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    __m_w *= o.__m_w;
    return *this;
  }
  friend uint_4 operator*(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a *= b; }
  uint_4& operator/=(const uint_4& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    __m_w /= o.__m_w;
    return *this;
  }
  friend uint_4 operator/(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a /= b; }
  uint_4& operator%=(const uint_4& o) restrict(cpu, amp) {
    __m_x %= o.__m_x;
    __m_y %= o.__m_y;
    __m_z %= o.__m_z;
    __m_w %= o.__m_w;
    return *this;
  }
  friend uint_4 operator%(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a %= b; }
  uint_4& operator&=(const uint_4& o) restrict(cpu, amp) {
    __m_x &= o.__m_x;
    __m_y &= o.__m_y;
    __m_z &= o.__m_z;
    __m_w &= o.__m_w;
    return *this;
  }
  friend uint_4 operator&(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a &= b; }
  uint_4& operator|=(const uint_4& o) restrict(cpu, amp) {
    __m_x |= o.__m_x;
    __m_y |= o.__m_y;
    __m_z |= o.__m_z;
    __m_w |= o.__m_w;
    return *this;
  }
  friend uint_4 operator|(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a |= b; }
  uint_4& operator^=(const uint_4& o) restrict(cpu, amp) {
    __m_x ^= o.__m_x;
    __m_y ^= o.__m_y;
    __m_z ^= o.__m_z;
    __m_w ^= o.__m_w;
    return *this;
  }
  friend uint_4 operator^(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a ^= b; }
  uint_4& operator<<=(const uint_4& o) restrict(cpu, amp) {
    __m_x <<= o.__m_x;
    __m_y <<= o.__m_y;
    __m_z <<= o.__m_z;
    __m_w <<= o.__m_w;
    return *this;
  }
  friend uint_4 operator<<(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a <<= b; }
  uint_4& operator>>=(const uint_4& o) restrict(cpu, amp) {
    __m_x >>= o.__m_x;
    __m_y >>= o.__m_y;
    __m_z >>= o.__m_z;
    __m_w >>= o.__m_w;
    return *this;
  }
  friend uint_4 operator>>(uint_4 a, const uint_4& b) restrict(cpu, amp) { return a >>= b; }
  uint_4 operator~() const restrict(cpu, amp) { return uint_4(~__m_x, ~__m_y, ~__m_z, ~__m_w); }
  uint_4& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    ++__m_w;
    return *this;
  }
  uint_4 operator++(int) restrict(cpu, amp) {
    uint_4 r = *this;
    ++*this;
    return r;
  }
  uint_4& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    --__m_w;
    return *this;
  }
  uint_4 operator--(int) restrict(cpu, amp) {
    uint_4 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const uint_4& a, const uint_4& b) restrict(cpu, amp) {
    return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z && a.__m_w == b.__m_w;
  }
  friend bool operator!=(const uint_4& a, const uint_4& b) restrict(cpu, amp) { return ! (a == b); }
};

class int_4 {
 public:
  typedef int value_type;
  static const int size = 4;

 private:
  typedef int scalar_type;
  scalar_type __m_x, __m_y, __m_z, __m_w;

 public:
  int_4() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0), __m_w(0) {}
  int_4(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  int_4(scalar_type vx, scalar_type vy, scalar_type vz, scalar_type vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  int_4(const int_4&) restrict(cpu, amp) = default;
  int_4& operator=(const int_4&) restrict(cpu, amp) = default;
  explicit int_4(const uint_4& o) restrict(cpu, amp);
  explicit int_4(const float_4& o) restrict(cpu, amp);
  explicit int_4(const double_4& o) restrict(cpu, amp);
  explicit int_4(const norm_4& o) restrict(cpu, amp);
  explicit int_4(const unorm_4& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  scalar_type get_w() const restrict(cpu, amp) { return __m_w; }
  void set_w(scalar_type v) restrict(cpu, amp) { __m_w = v; }
  scalar_type& ref_w() restrict(cpu, amp) { return __m_w; }
  scalar_type& ref_a() restrict(cpu, amp) { return __m_w; }
  __declspec(property(get = get_w, put = set_w)) scalar_type w;
  __declspec(property(get = get_w, put = set_w)) scalar_type a;
  int_2 get_xy() const restrict(cpu, amp) { return int_2(__m_x, __m_y); }
  void set_xy(const int_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) int_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) int_2 rg;
  int_2 get_xz() const restrict(cpu, amp) { return int_2(__m_x, __m_z); }
  void set_xz(const int_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) int_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) int_2 rb;
  int_2 get_xw() const restrict(cpu, amp) { return int_2(__m_x, __m_w); }
  void set_xw(const int_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_xw, put = set_xw)) int_2 xw;
  __declspec(property(get = get_xw, put = set_xw)) int_2 ra;
  int_2 get_yx() const restrict(cpu, amp) { return int_2(__m_y, __m_x); }
  void set_yx(const int_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) int_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) int_2 gr;
  int_2 get_yz() const restrict(cpu, amp) { return int_2(__m_y, __m_z); }
  void set_yz(const int_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) int_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) int_2 gb;
  int_2 get_yw() const restrict(cpu, amp) { return int_2(__m_y, __m_w); }
  void set_yw(const int_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_yw, put = set_yw)) int_2 yw;
  __declspec(property(get = get_yw, put = set_yw)) int_2 ga;
  int_2 get_zx() const restrict(cpu, amp) { return int_2(__m_z, __m_x); }
  void set_zx(const int_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) int_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) int_2 br;
  int_2 get_zy() const restrict(cpu, amp) { return int_2(__m_z, __m_y); }
  void set_zy(const int_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) int_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) int_2 bg;
  int_2 get_zw() const restrict(cpu, amp) { return int_2(__m_z, __m_w); }
  void set_zw(const int_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_zw, put = set_zw)) int_2 zw;
  __declspec(property(get = get_zw, put = set_zw)) int_2 ba;
  int_2 get_wx() const restrict(cpu, amp) { return int_2(__m_w, __m_x); }
  void set_wx(const int_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_wx, put = set_wx)) int_2 wx;
  __declspec(property(get = get_wx, put = set_wx)) int_2 ar;
  int_2 get_wy() const restrict(cpu, amp) { return int_2(__m_w, __m_y); }
  void set_wy(const int_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_wy, put = set_wy)) int_2 wy;
  __declspec(property(get = get_wy, put = set_wy)) int_2 ag;
  int_2 get_wz() const restrict(cpu, amp) { return int_2(__m_w, __m_z); }
  void set_wz(const int_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_wz, put = set_wz)) int_2 wz;
  __declspec(property(get = get_wz, put = set_wz)) int_2 ab;
  int_3 get_xyz() const restrict(cpu, amp) { return int_3(__m_x, __m_y, __m_z); }
  void set_xyz(const int_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) int_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) int_3 rgb;
  int_3 get_xyw() const restrict(cpu, amp) { return int_3(__m_x, __m_y, __m_w); }
  void set_xyw(const int_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xyw, put = set_xyw)) int_3 xyw;
  __declspec(property(get = get_xyw, put = set_xyw)) int_3 rga;
  int_3 get_xzy() const restrict(cpu, amp) { return int_3(__m_x, __m_z, __m_y); }
  void set_xzy(const int_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) int_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) int_3 rbg;
  int_3 get_xzw() const restrict(cpu, amp) { return int_3(__m_x, __m_z, __m_w); }
  void set_xzw(const int_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xzw, put = set_xzw)) int_3 xzw;
  __declspec(property(get = get_xzw, put = set_xzw)) int_3 rba;
  int_3 get_xwy() const restrict(cpu, amp) { return int_3(__m_x, __m_w, __m_y); }
  void set_xwy(const int_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xwy, put = set_xwy)) int_3 xwy;
  __declspec(property(get = get_xwy, put = set_xwy)) int_3 rag;
  int_3 get_xwz() const restrict(cpu, amp) { return int_3(__m_x, __m_w, __m_z); }
  void set_xwz(const int_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xwz, put = set_xwz)) int_3 xwz;
  __declspec(property(get = get_xwz, put = set_xwz)) int_3 rab;
  int_3 get_yxz() const restrict(cpu, amp) { return int_3(__m_y, __m_x, __m_z); }
  void set_yxz(const int_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) int_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) int_3 grb;
  int_3 get_yxw() const restrict(cpu, amp) { return int_3(__m_y, __m_x, __m_w); }
  void set_yxw(const int_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yxw, put = set_yxw)) int_3 yxw;
  __declspec(property(get = get_yxw, put = set_yxw)) int_3 gra;
  int_3 get_yzx() const restrict(cpu, amp) { return int_3(__m_y, __m_z, __m_x); }
  void set_yzx(const int_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) int_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) int_3 gbr;
  int_3 get_yzw() const restrict(cpu, amp) { return int_3(__m_y, __m_z, __m_w); }
  void set_yzw(const int_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yzw, put = set_yzw)) int_3 yzw;
  __declspec(property(get = get_yzw, put = set_yzw)) int_3 gba;
  int_3 get_ywx() const restrict(cpu, amp) { return int_3(__m_y, __m_w, __m_x); }
  void set_ywx(const int_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_ywx, put = set_ywx)) int_3 ywx;
  __declspec(property(get = get_ywx, put = set_ywx)) int_3 gar;
  int_3 get_ywz() const restrict(cpu, amp) { return int_3(__m_y, __m_w, __m_z); }
  void set_ywz(const int_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_ywz, put = set_ywz)) int_3 ywz;
  __declspec(property(get = get_ywz, put = set_ywz)) int_3 gab;
  int_3 get_zxy() const restrict(cpu, amp) { return int_3(__m_z, __m_x, __m_y); }
  void set_zxy(const int_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) int_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) int_3 brg;
  int_3 get_zxw() const restrict(cpu, amp) { return int_3(__m_z, __m_x, __m_w); }
  void set_zxw(const int_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zxw, put = set_zxw)) int_3 zxw;
  __declspec(property(get = get_zxw, put = set_zxw)) int_3 bra;
  int_3 get_zyx() const restrict(cpu, amp) { return int_3(__m_z, __m_y, __m_x); }
  void set_zyx(const int_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) int_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) int_3 bgr;
  int_3 get_zyw() const restrict(cpu, amp) { return int_3(__m_z, __m_y, __m_w); }
  void set_zyw(const int_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zyw, put = set_zyw)) int_3 zyw;
  __declspec(property(get = get_zyw, put = set_zyw)) int_3 bga;
  int_3 get_zwx() const restrict(cpu, amp) { return int_3(__m_z, __m_w, __m_x); }
  void set_zwx(const int_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zwx, put = set_zwx)) int_3 zwx;
  __declspec(property(get = get_zwx, put = set_zwx)) int_3 bar;
  int_3 get_zwy() const restrict(cpu, amp) { return int_3(__m_z, __m_w, __m_y); }
  void set_zwy(const int_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zwy, put = set_zwy)) int_3 zwy;
  __declspec(property(get = get_zwy, put = set_zwy)) int_3 bag;
  int_3 get_wxy() const restrict(cpu, amp) { return int_3(__m_w, __m_x, __m_y); }
  void set_wxy(const int_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wxy, put = set_wxy)) int_3 wxy;
  __declspec(property(get = get_wxy, put = set_wxy)) int_3 arg;
  int_3 get_wxz() const restrict(cpu, amp) { return int_3(__m_w, __m_x, __m_z); }
  void set_wxz(const int_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wxz, put = set_wxz)) int_3 wxz;
  __declspec(property(get = get_wxz, put = set_wxz)) int_3 arb;
  int_3 get_wyx() const restrict(cpu, amp) { return int_3(__m_w, __m_y, __m_x); }
  void set_wyx(const int_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wyx, put = set_wyx)) int_3 wyx;
  __declspec(property(get = get_wyx, put = set_wyx)) int_3 agr;
  int_3 get_wyz() const restrict(cpu, amp) { return int_3(__m_w, __m_y, __m_z); }
  void set_wyz(const int_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wyz, put = set_wyz)) int_3 wyz;
  __declspec(property(get = get_wyz, put = set_wyz)) int_3 agb;
  int_3 get_wzx() const restrict(cpu, amp) { return int_3(__m_w, __m_z, __m_x); }
  void set_wzx(const int_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wzx, put = set_wzx)) int_3 wzx;
  __declspec(property(get = get_wzx, put = set_wzx)) int_3 abr;
  int_3 get_wzy() const restrict(cpu, amp) { return int_3(__m_w, __m_z, __m_y); }
  void set_wzy(const int_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wzy, put = set_wzy)) int_3 wzy;
  __declspec(property(get = get_wzy, put = set_wzy)) int_3 abg;
  int_4 get_xyzw() const restrict(cpu, amp) { return int_4(__m_x, __m_y, __m_z, __m_w); }
  void set_xyzw(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xyzw, put = set_xyzw)) int_4 xyzw;
  __declspec(property(get = get_xyzw, put = set_xyzw)) int_4 rgba;
  int_4 get_xywz() const restrict(cpu, amp) { return int_4(__m_x, __m_y, __m_w, __m_z); }
  void set_xywz(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xywz, put = set_xywz)) int_4 xywz;
  __declspec(property(get = get_xywz, put = set_xywz)) int_4 rgab;
  int_4 get_xzyw() const restrict(cpu, amp) { return int_4(__m_x, __m_z, __m_y, __m_w); }
  void set_xzyw(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xzyw, put = set_xzyw)) int_4 xzyw;
  __declspec(property(get = get_xzyw, put = set_xzyw)) int_4 rbga;
  int_4 get_xzwy() const restrict(cpu, amp) { return int_4(__m_x, __m_z, __m_w, __m_y); }
  void set_xzwy(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xzwy, put = set_xzwy)) int_4 xzwy;
  __declspec(property(get = get_xzwy, put = set_xzwy)) int_4 rbag;
  int_4 get_xwyz() const restrict(cpu, amp) { return int_4(__m_x, __m_w, __m_y, __m_z); }
  void set_xwyz(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xwyz, put = set_xwyz)) int_4 xwyz;
  __declspec(property(get = get_xwyz, put = set_xwyz)) int_4 ragb;
  int_4 get_xwzy() const restrict(cpu, amp) { return int_4(__m_x, __m_w, __m_z, __m_y); }
  void set_xwzy(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xwzy, put = set_xwzy)) int_4 xwzy;
  __declspec(property(get = get_xwzy, put = set_xwzy)) int_4 rabg;
  int_4 get_yxzw() const restrict(cpu, amp) { return int_4(__m_y, __m_x, __m_z, __m_w); }
  void set_yxzw(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yxzw, put = set_yxzw)) int_4 yxzw;
  __declspec(property(get = get_yxzw, put = set_yxzw)) int_4 grba;
  int_4 get_yxwz() const restrict(cpu, amp) { return int_4(__m_y, __m_x, __m_w, __m_z); }
  void set_yxwz(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_yxwz, put = set_yxwz)) int_4 yxwz;
  __declspec(property(get = get_yxwz, put = set_yxwz)) int_4 grab;
  int_4 get_yzxw() const restrict(cpu, amp) { return int_4(__m_y, __m_z, __m_x, __m_w); }
  void set_yzxw(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yzxw, put = set_yzxw)) int_4 yzxw;
  __declspec(property(get = get_yzxw, put = set_yzxw)) int_4 gbra;
  int_4 get_yzwx() const restrict(cpu, amp) { return int_4(__m_y, __m_z, __m_w, __m_x); }
  void set_yzwx(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_yzwx, put = set_yzwx)) int_4 yzwx;
  __declspec(property(get = get_yzwx, put = set_yzwx)) int_4 gbar;
  int_4 get_ywxz() const restrict(cpu, amp) { return int_4(__m_y, __m_w, __m_x, __m_z); }
  void set_ywxz(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_ywxz, put = set_ywxz)) int_4 ywxz;
  __declspec(property(get = get_ywxz, put = set_ywxz)) int_4 garb;
  int_4 get_ywzx() const restrict(cpu, amp) { return int_4(__m_y, __m_w, __m_z, __m_x); }
  void set_ywzx(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_ywzx, put = set_ywzx)) int_4 ywzx;
  __declspec(property(get = get_ywzx, put = set_ywzx)) int_4 gabr;
  int_4 get_zxyw() const restrict(cpu, amp) { return int_4(__m_z, __m_x, __m_y, __m_w); }
  void set_zxyw(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zxyw, put = set_zxyw)) int_4 zxyw;
  __declspec(property(get = get_zxyw, put = set_zxyw)) int_4 brga;
  int_4 get_zxwy() const restrict(cpu, amp) { return int_4(__m_z, __m_x, __m_w, __m_y); }
  void set_zxwy(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zxwy, put = set_zxwy)) int_4 zxwy;
  __declspec(property(get = get_zxwy, put = set_zxwy)) int_4 brag;
  int_4 get_zyxw() const restrict(cpu, amp) { return int_4(__m_z, __m_y, __m_x, __m_w); }
  void set_zyxw(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zyxw, put = set_zyxw)) int_4 zyxw;
  __declspec(property(get = get_zyxw, put = set_zyxw)) int_4 bgra;
  int_4 get_zywx() const restrict(cpu, amp) { return int_4(__m_z, __m_y, __m_w, __m_x); }
  void set_zywx(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zywx, put = set_zywx)) int_4 zywx;
  __declspec(property(get = get_zywx, put = set_zywx)) int_4 bgar;
  int_4 get_zwxy() const restrict(cpu, amp) { return int_4(__m_z, __m_w, __m_x, __m_y); }
  void set_zwxy(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zwxy, put = set_zwxy)) int_4 zwxy;
  __declspec(property(get = get_zwxy, put = set_zwxy)) int_4 barg;
  int_4 get_zwyx() const restrict(cpu, amp) { return int_4(__m_z, __m_w, __m_y, __m_x); }
  void set_zwyx(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zwyx, put = set_zwyx)) int_4 zwyx;
  __declspec(property(get = get_zwyx, put = set_zwyx)) int_4 bagr;
  int_4 get_wxyz() const restrict(cpu, amp) { return int_4(__m_w, __m_x, __m_y, __m_z); }
  void set_wxyz(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wxyz, put = set_wxyz)) int_4 wxyz;
  __declspec(property(get = get_wxyz, put = set_wxyz)) int_4 argb;
  int_4 get_wxzy() const restrict(cpu, amp) { return int_4(__m_w, __m_x, __m_z, __m_y); }
  void set_wxzy(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wxzy, put = set_wxzy)) int_4 wxzy;
  __declspec(property(get = get_wxzy, put = set_wxzy)) int_4 arbg;
  int_4 get_wyxz() const restrict(cpu, amp) { return int_4(__m_w, __m_y, __m_x, __m_z); }
  void set_wyxz(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wyxz, put = set_wyxz)) int_4 wyxz;
  __declspec(property(get = get_wyxz, put = set_wyxz)) int_4 agrb;
  int_4 get_wyzx() const restrict(cpu, amp) { return int_4(__m_w, __m_y, __m_z, __m_x); }
  void set_wyzx(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wyzx, put = set_wyzx)) int_4 wyzx;
  __declspec(property(get = get_wyzx, put = set_wyzx)) int_4 agbr;
  int_4 get_wzxy() const restrict(cpu, amp) { return int_4(__m_w, __m_z, __m_x, __m_y); }
  void set_wzxy(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wzxy, put = set_wzxy)) int_4 wzxy;
  __declspec(property(get = get_wzxy, put = set_wzxy)) int_4 abrg;
  int_4 get_wzyx() const restrict(cpu, amp) { return int_4(__m_w, __m_z, __m_y, __m_x); }
  void set_wzyx(const int_4& v) restrict(cpu, amp) {
    const int_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wzyx, put = set_wzyx)) int_4 wzyx;
  __declspec(property(get = get_wzyx, put = set_wzyx)) int_4 abgr;

  int_4& operator+=(const int_4& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    __m_w += o.__m_w;
    return *this;
  }
  friend int_4 operator+(int_4 a, const int_4& b) restrict(cpu, amp) { return a += b; }
  int_4& operator-=(const int_4& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    __m_w -= o.__m_w;
    return *this;
  }
  friend int_4 operator-(int_4 a, const int_4& b) restrict(cpu, amp) { return a -= b; }
  int_4& operator*=(const int_4& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    __m_w *= o.__m_w;
    return *this;
  }
  friend int_4 operator*(int_4 a, const int_4& b) restrict(cpu, amp) { return a *= b; }
  int_4& operator/=(const int_4& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    __m_w /= o.__m_w;
    return *this;
  }
  friend int_4 operator/(int_4 a, const int_4& b) restrict(cpu, amp) { return a /= b; }
  int_4& operator%=(const int_4& o) restrict(cpu, amp) {
    __m_x %= o.__m_x;
    __m_y %= o.__m_y;
    __m_z %= o.__m_z;
    __m_w %= o.__m_w;
    return *this;
  }
  friend int_4 operator%(int_4 a, const int_4& b) restrict(cpu, amp) { return a %= b; }
  int_4& operator&=(const int_4& o) restrict(cpu, amp) {
    __m_x &= o.__m_x;
    __m_y &= o.__m_y;
    __m_z &= o.__m_z;
    __m_w &= o.__m_w;
    return *this;
  }
  friend int_4 operator&(int_4 a, const int_4& b) restrict(cpu, amp) { return a &= b; }
  int_4& operator|=(const int_4& o) restrict(cpu, amp) {
    __m_x |= o.__m_x;
    __m_y |= o.__m_y;
    __m_z |= o.__m_z;
    __m_w |= o.__m_w;
    return *this;
  }
  friend int_4 operator|(int_4 a, const int_4& b) restrict(cpu, amp) { return a |= b; }
  int_4& operator^=(const int_4& o) restrict(cpu, amp) {
    __m_x ^= o.__m_x;
    __m_y ^= o.__m_y;
    __m_z ^= o.__m_z;
    __m_w ^= o.__m_w;
    return *this;
  }
  friend int_4 operator^(int_4 a, const int_4& b) restrict(cpu, amp) { return a ^= b; }
  int_4& operator<<=(const int_4& o) restrict(cpu, amp) {
    __m_x <<= o.__m_x;
    __m_y <<= o.__m_y;
    __m_z <<= o.__m_z;
    __m_w <<= o.__m_w;
    return *this;
  }
  friend int_4 operator<<(int_4 a, const int_4& b) restrict(cpu, amp) { return a <<= b; }
  int_4& operator>>=(const int_4& o) restrict(cpu, amp) {
    __m_x >>= o.__m_x;
    __m_y >>= o.__m_y;
    __m_z >>= o.__m_z;
    __m_w >>= o.__m_w;
    return *this;
  }
  friend int_4 operator>>(int_4 a, const int_4& b) restrict(cpu, amp) { return a >>= b; }
  int_4 operator-() const restrict(cpu, amp) { return int_4(-__m_x, -__m_y, -__m_z, -__m_w); }
  int_4 operator~() const restrict(cpu, amp) { return int_4(~__m_x, ~__m_y, ~__m_z, ~__m_w); }
  int_4& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    ++__m_w;
    return *this;
  }
  int_4 operator++(int) restrict(cpu, amp) {
    int_4 r = *this;
    ++*this;
    return r;
  }
  int_4& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    --__m_w;
    return *this;
  }
  int_4 operator--(int) restrict(cpu, amp) {
    int_4 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const int_4& a, const int_4& b) restrict(cpu, amp) {
    return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z && a.__m_w == b.__m_w;
  }
  friend bool operator!=(const int_4& a, const int_4& b) restrict(cpu, amp) { return ! (a == b); }
};

class float_4 {
 public:
  typedef float value_type;
  static const int size = 4;

 private:
  typedef float scalar_type;
  scalar_type __m_x, __m_y, __m_z, __m_w;

 public:
  float_4() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0), __m_w(0) {}
  float_4(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  float_4(scalar_type vx, scalar_type vy, scalar_type vz, scalar_type vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  float_4(const float_4&) restrict(cpu, amp) = default;
  float_4& operator=(const float_4&) restrict(cpu, amp) = default;
  explicit float_4(const uint_4& o) restrict(cpu, amp);
  explicit float_4(const int_4& o) restrict(cpu, amp);
  explicit float_4(const double_4& o) restrict(cpu, amp);
  explicit float_4(const norm_4& o) restrict(cpu, amp);
  explicit float_4(const unorm_4& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  scalar_type get_w() const restrict(cpu, amp) { return __m_w; }
  void set_w(scalar_type v) restrict(cpu, amp) { __m_w = v; }
  scalar_type& ref_w() restrict(cpu, amp) { return __m_w; }
  scalar_type& ref_a() restrict(cpu, amp) { return __m_w; }
  __declspec(property(get = get_w, put = set_w)) scalar_type w;
  __declspec(property(get = get_w, put = set_w)) scalar_type a;
  float_2 get_xy() const restrict(cpu, amp) { return float_2(__m_x, __m_y); }
  void set_xy(const float_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) float_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) float_2 rg;
  float_2 get_xz() const restrict(cpu, amp) { return float_2(__m_x, __m_z); }
  void set_xz(const float_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) float_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) float_2 rb;
  float_2 get_xw() const restrict(cpu, amp) { return float_2(__m_x, __m_w); }
  void set_xw(const float_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_xw, put = set_xw)) float_2 xw;
  __declspec(property(get = get_xw, put = set_xw)) float_2 ra;
  float_2 get_yx() const restrict(cpu, amp) { return float_2(__m_y, __m_x); }
  void set_yx(const float_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) float_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) float_2 gr;
  float_2 get_yz() const restrict(cpu, amp) { return float_2(__m_y, __m_z); }
  void set_yz(const float_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) float_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) float_2 gb;
  float_2 get_yw() const restrict(cpu, amp) { return float_2(__m_y, __m_w); }
  void set_yw(const float_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_yw, put = set_yw)) float_2 yw;
  __declspec(property(get = get_yw, put = set_yw)) float_2 ga;
  float_2 get_zx() const restrict(cpu, amp) { return float_2(__m_z, __m_x); }
  void set_zx(const float_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) float_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) float_2 br;
  float_2 get_zy() const restrict(cpu, amp) { return float_2(__m_z, __m_y); }
  void set_zy(const float_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) float_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) float_2 bg;
  float_2 get_zw() const restrict(cpu, amp) { return float_2(__m_z, __m_w); }
  void set_zw(const float_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_zw, put = set_zw)) float_2 zw;
  __declspec(property(get = get_zw, put = set_zw)) float_2 ba;
  float_2 get_wx() const restrict(cpu, amp) { return float_2(__m_w, __m_x); }
  void set_wx(const float_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_wx, put = set_wx)) float_2 wx;
  __declspec(property(get = get_wx, put = set_wx)) float_2 ar;
  float_2 get_wy() const restrict(cpu, amp) { return float_2(__m_w, __m_y); }
  void set_wy(const float_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_wy, put = set_wy)) float_2 wy;
  __declspec(property(get = get_wy, put = set_wy)) float_2 ag;
  float_2 get_wz() const restrict(cpu, amp) { return float_2(__m_w, __m_z); }
  void set_wz(const float_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_wz, put = set_wz)) float_2 wz;
  __declspec(property(get = get_wz, put = set_wz)) float_2 ab;
  float_3 get_xyz() const restrict(cpu, amp) { return float_3(__m_x, __m_y, __m_z); }
  void set_xyz(const float_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) float_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) float_3 rgb;
  float_3 get_xyw() const restrict(cpu, amp) { return float_3(__m_x, __m_y, __m_w); }
  void set_xyw(const float_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xyw, put = set_xyw)) float_3 xyw;
  __declspec(property(get = get_xyw, put = set_xyw)) float_3 rga;
  float_3 get_xzy() const restrict(cpu, amp) { return float_3(__m_x, __m_z, __m_y); }
  void set_xzy(const float_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) float_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) float_3 rbg;
  float_3 get_xzw() const restrict(cpu, amp) { return float_3(__m_x, __m_z, __m_w); }
  void set_xzw(const float_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xzw, put = set_xzw)) float_3 xzw;
  __declspec(property(get = get_xzw, put = set_xzw)) float_3 rba;
  float_3 get_xwy() const restrict(cpu, amp) { return float_3(__m_x, __m_w, __m_y); }
  void set_xwy(const float_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xwy, put = set_xwy)) float_3 xwy;
  __declspec(property(get = get_xwy, put = set_xwy)) float_3 rag;
  float_3 get_xwz() const restrict(cpu, amp) { return float_3(__m_x, __m_w, __m_z); }
  void set_xwz(const float_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xwz, put = set_xwz)) float_3 xwz;
  __declspec(property(get = get_xwz, put = set_xwz)) float_3 rab;
  float_3 get_yxz() const restrict(cpu, amp) { return float_3(__m_y, __m_x, __m_z); }
  void set_yxz(const float_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) float_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) float_3 grb;
  float_3 get_yxw() const restrict(cpu, amp) { return float_3(__m_y, __m_x, __m_w); }
  void set_yxw(const float_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yxw, put = set_yxw)) float_3 yxw;
  __declspec(property(get = get_yxw, put = set_yxw)) float_3 gra;
  float_3 get_yzx() const restrict(cpu, amp) { return float_3(__m_y, __m_z, __m_x); }
  void set_yzx(const float_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) float_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) float_3 gbr;
  float_3 get_yzw() const restrict(cpu, amp) { return float_3(__m_y, __m_z, __m_w); }
  void set_yzw(const float_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yzw, put = set_yzw)) float_3 yzw;
  __declspec(property(get = get_yzw, put = set_yzw)) float_3 gba;
  float_3 get_ywx() const restrict(cpu, amp) { return float_3(__m_y, __m_w, __m_x); }
  void set_ywx(const float_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_ywx, put = set_ywx)) float_3 ywx;
  __declspec(property(get = get_ywx, put = set_ywx)) float_3 gar;
  float_3 get_ywz() const restrict(cpu, amp) { return float_3(__m_y, __m_w, __m_z); }
  void set_ywz(const float_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_ywz, put = set_ywz)) float_3 ywz;
  __declspec(property(get = get_ywz, put = set_ywz)) float_3 gab;
  float_3 get_zxy() const restrict(cpu, amp) { return float_3(__m_z, __m_x, __m_y); }
  void set_zxy(const float_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) float_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) float_3 brg;
  float_3 get_zxw() const restrict(cpu, amp) { return float_3(__m_z, __m_x, __m_w); }
  void set_zxw(const float_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zxw, put = set_zxw)) float_3 zxw;
  __declspec(property(get = get_zxw, put = set_zxw)) float_3 bra;
  float_3 get_zyx() const restrict(cpu, amp) { return float_3(__m_z, __m_y, __m_x); }
  void set_zyx(const float_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) float_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) float_3 bgr;
  float_3 get_zyw() const restrict(cpu, amp) { return float_3(__m_z, __m_y, __m_w); }
  void set_zyw(const float_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zyw, put = set_zyw)) float_3 zyw;
  __declspec(property(get = get_zyw, put = set_zyw)) float_3 bga;
  float_3 get_zwx() const restrict(cpu, amp) { return float_3(__m_z, __m_w, __m_x); }
  void set_zwx(const float_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zwx, put = set_zwx)) float_3 zwx;
  __declspec(property(get = get_zwx, put = set_zwx)) float_3 bar;
  float_3 get_zwy() const restrict(cpu, amp) { return float_3(__m_z, __m_w, __m_y); }
  void set_zwy(const float_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zwy, put = set_zwy)) float_3 zwy;
  __declspec(property(get = get_zwy, put = set_zwy)) float_3 bag;
  float_3 get_wxy() const restrict(cpu, amp) { return float_3(__m_w, __m_x, __m_y); }
  void set_wxy(const float_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wxy, put = set_wxy)) float_3 wxy;
  __declspec(property(get = get_wxy, put = set_wxy)) float_3 arg;
  float_3 get_wxz() const restrict(cpu, amp) { return float_3(__m_w, __m_x, __m_z); }
  void set_wxz(const float_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wxz, put = set_wxz)) float_3 wxz;
  __declspec(property(get = get_wxz, put = set_wxz)) float_3 arb;
  float_3 get_wyx() const restrict(cpu, amp) { return float_3(__m_w, __m_y, __m_x); }
  void set_wyx(const float_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wyx, put = set_wyx)) float_3 wyx;
  __declspec(property(get = get_wyx, put = set_wyx)) float_3 agr;
  float_3 get_wyz() const restrict(cpu, amp) { return float_3(__m_w, __m_y, __m_z); }
  void set_wyz(const float_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wyz, put = set_wyz)) float_3 wyz;
  __declspec(property(get = get_wyz, put = set_wyz)) float_3 agb;
  float_3 get_wzx() const restrict(cpu, amp) { return float_3(__m_w, __m_z, __m_x); }
  void set_wzx(const float_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wzx, put = set_wzx)) float_3 wzx;
  __declspec(property(get = get_wzx, put = set_wzx)) float_3 abr;
  float_3 get_wzy() const restrict(cpu, amp) { return float_3(__m_w, __m_z, __m_y); }
  void set_wzy(const float_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wzy, put = set_wzy)) float_3 wzy;
  __declspec(property(get = get_wzy, put = set_wzy)) float_3 abg;
  float_4 get_xyzw() const restrict(cpu, amp) { return float_4(__m_x, __m_y, __m_z, __m_w); }
  void set_xyzw(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xyzw, put = set_xyzw)) float_4 xyzw;
  __declspec(property(get = get_xyzw, put = set_xyzw)) float_4 rgba;
  float_4 get_xywz() const restrict(cpu, amp) { return float_4(__m_x, __m_y, __m_w, __m_z); }
  void set_xywz(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xywz, put = set_xywz)) float_4 xywz;
  __declspec(property(get = get_xywz, put = set_xywz)) float_4 rgab;
  float_4 get_xzyw() const restrict(cpu, amp) { return float_4(__m_x, __m_z, __m_y, __m_w); }
  void set_xzyw(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xzyw, put = set_xzyw)) float_4 xzyw;
  __declspec(property(get = get_xzyw, put = set_xzyw)) float_4 rbga;
  float_4 get_xzwy() const restrict(cpu, amp) { return float_4(__m_x, __m_z, __m_w, __m_y); }
  void set_xzwy(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xzwy, put = set_xzwy)) float_4 xzwy;
  __declspec(property(get = get_xzwy, put = set_xzwy)) float_4 rbag;
  float_4 get_xwyz() const restrict(cpu, amp) { return float_4(__m_x, __m_w, __m_y, __m_z); }
  void set_xwyz(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xwyz, put = set_xwyz)) float_4 xwyz;
  __declspec(property(get = get_xwyz, put = set_xwyz)) float_4 ragb;
  float_4 get_xwzy() const restrict(cpu, amp) { return float_4(__m_x, __m_w, __m_z, __m_y); }
  void set_xwzy(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xwzy, put = set_xwzy)) float_4 xwzy;
  __declspec(property(get = get_xwzy, put = set_xwzy)) float_4 rabg;
  float_4 get_yxzw() const restrict(cpu, amp) { return float_4(__m_y, __m_x, __m_z, __m_w); }
  void set_yxzw(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yxzw, put = set_yxzw)) float_4 yxzw;
  __declspec(property(get = get_yxzw, put = set_yxzw)) float_4 grba;
  float_4 get_yxwz() const restrict(cpu, amp) { return float_4(__m_y, __m_x, __m_w, __m_z); }
  void set_yxwz(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_yxwz, put = set_yxwz)) float_4 yxwz;
  __declspec(property(get = get_yxwz, put = set_yxwz)) float_4 grab;
  float_4 get_yzxw() const restrict(cpu, amp) { return float_4(__m_y, __m_z, __m_x, __m_w); }
  void set_yzxw(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yzxw, put = set_yzxw)) float_4 yzxw;
  __declspec(property(get = get_yzxw, put = set_yzxw)) float_4 gbra;
  float_4 get_yzwx() const restrict(cpu, amp) { return float_4(__m_y, __m_z, __m_w, __m_x); }
  void set_yzwx(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_yzwx, put = set_yzwx)) float_4 yzwx;
  __declspec(property(get = get_yzwx, put = set_yzwx)) float_4 gbar;
  float_4 get_ywxz() const restrict(cpu, amp) { return float_4(__m_y, __m_w, __m_x, __m_z); }
  void set_ywxz(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_ywxz, put = set_ywxz)) float_4 ywxz;
  __declspec(property(get = get_ywxz, put = set_ywxz)) float_4 garb;
  float_4 get_ywzx() const restrict(cpu, amp) { return float_4(__m_y, __m_w, __m_z, __m_x); }
  void set_ywzx(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_ywzx, put = set_ywzx)) float_4 ywzx;
  __declspec(property(get = get_ywzx, put = set_ywzx)) float_4 gabr;
  float_4 get_zxyw() const restrict(cpu, amp) { return float_4(__m_z, __m_x, __m_y, __m_w); }
  void set_zxyw(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zxyw, put = set_zxyw)) float_4 zxyw;
  __declspec(property(get = get_zxyw, put = set_zxyw)) float_4 brga;
  float_4 get_zxwy() const restrict(cpu, amp) { return float_4(__m_z, __m_x, __m_w, __m_y); }
  void set_zxwy(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zxwy, put = set_zxwy)) float_4 zxwy;
  __declspec(property(get = get_zxwy, put = set_zxwy)) float_4 brag;
  float_4 get_zyxw() const restrict(cpu, amp) { return float_4(__m_z, __m_y, __m_x, __m_w); }
  void set_zyxw(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zyxw, put = set_zyxw)) float_4 zyxw;
  __declspec(property(get = get_zyxw, put = set_zyxw)) float_4 bgra;
  float_4 get_zywx() const restrict(cpu, amp) { return float_4(__m_z, __m_y, __m_w, __m_x); }
  void set_zywx(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zywx, put = set_zywx)) float_4 zywx;
  __declspec(property(get = get_zywx, put = set_zywx)) float_4 bgar;
  float_4 get_zwxy() const restrict(cpu, amp) { return float_4(__m_z, __m_w, __m_x, __m_y); }
  void set_zwxy(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zwxy, put = set_zwxy)) float_4 zwxy;
  __declspec(property(get = get_zwxy, put = set_zwxy)) float_4 barg;
  float_4 get_zwyx() const restrict(cpu, amp) { return float_4(__m_z, __m_w, __m_y, __m_x); }
  void set_zwyx(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zwyx, put = set_zwyx)) float_4 zwyx;
  __declspec(property(get = get_zwyx, put = set_zwyx)) float_4 bagr;
  float_4 get_wxyz() const restrict(cpu, amp) { return float_4(__m_w, __m_x, __m_y, __m_z); }
  void set_wxyz(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wxyz, put = set_wxyz)) float_4 wxyz;
  __declspec(property(get = get_wxyz, put = set_wxyz)) float_4 argb;
  float_4 get_wxzy() const restrict(cpu, amp) { return float_4(__m_w, __m_x, __m_z, __m_y); }
  void set_wxzy(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wxzy, put = set_wxzy)) float_4 wxzy;
  __declspec(property(get = get_wxzy, put = set_wxzy)) float_4 arbg;
  float_4 get_wyxz() const restrict(cpu, amp) { return float_4(__m_w, __m_y, __m_x, __m_z); }
  void set_wyxz(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wyxz, put = set_wyxz)) float_4 wyxz;
  __declspec(property(get = get_wyxz, put = set_wyxz)) float_4 agrb;
  float_4 get_wyzx() const restrict(cpu, amp) { return float_4(__m_w, __m_y, __m_z, __m_x); }
  void set_wyzx(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wyzx, put = set_wyzx)) float_4 wyzx;
  __declspec(property(get = get_wyzx, put = set_wyzx)) float_4 agbr;
  float_4 get_wzxy() const restrict(cpu, amp) { return float_4(__m_w, __m_z, __m_x, __m_y); }
  void set_wzxy(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wzxy, put = set_wzxy)) float_4 wzxy;
  __declspec(property(get = get_wzxy, put = set_wzxy)) float_4 abrg;
  float_4 get_wzyx() const restrict(cpu, amp) { return float_4(__m_w, __m_z, __m_y, __m_x); }
  void set_wzyx(const float_4& v) restrict(cpu, amp) {
    const float_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wzyx, put = set_wzyx)) float_4 wzyx;
  __declspec(property(get = get_wzyx, put = set_wzyx)) float_4 abgr;

  float_4& operator+=(const float_4& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    __m_w += o.__m_w;
    return *this;
  }
  friend float_4 operator+(float_4 a, const float_4& b) restrict(cpu, amp) { return a += b; }
  float_4& operator-=(const float_4& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    __m_w -= o.__m_w;
    return *this;
  }
  friend float_4 operator-(float_4 a, const float_4& b) restrict(cpu, amp) { return a -= b; }
  float_4& operator*=(const float_4& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    __m_w *= o.__m_w;
    return *this;
  }
  friend float_4 operator*(float_4 a, const float_4& b) restrict(cpu, amp) { return a *= b; }
  float_4& operator/=(const float_4& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    __m_w /= o.__m_w;
    return *this;
  }
  friend float_4 operator/(float_4 a, const float_4& b) restrict(cpu, amp) { return a /= b; }
  float_4 operator-() const restrict(cpu, amp) { return float_4(-__m_x, -__m_y, -__m_z, -__m_w); }
  float_4& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    ++__m_w;
    return *this;
  }
  float_4 operator++(int) restrict(cpu, amp) {
    float_4 r = *this;
    ++*this;
    return r;
  }
  float_4& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    --__m_w;
    return *this;
  }
  float_4 operator--(int) restrict(cpu, amp) {
    float_4 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const float_4& a, const float_4& b) restrict(cpu, amp) {
    return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z && a.__m_w == b.__m_w;
  }
  friend bool operator!=(const float_4& a, const float_4& b) restrict(cpu, amp) { return ! (a == b); }
};

class double_4 {
 public:
  typedef double value_type;
  static const int size = 4;

 private:
  typedef double scalar_type;
  scalar_type __m_x, __m_y, __m_z, __m_w;

 public:
  double_4() restrict(cpu, amp) : __m_x(0), __m_y(0), __m_z(0), __m_w(0) {}
  double_4(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  double_4(scalar_type vx, scalar_type vy, scalar_type vz, scalar_type vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  double_4(const double_4&) restrict(cpu, amp) = default;
  double_4& operator=(const double_4&) restrict(cpu, amp) = default;
  explicit double_4(const uint_4& o) restrict(cpu, amp);
  explicit double_4(const int_4& o) restrict(cpu, amp);
  explicit double_4(const float_4& o) restrict(cpu, amp);
  explicit double_4(const norm_4& o) restrict(cpu, amp);
  explicit double_4(const unorm_4& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  scalar_type get_w() const restrict(cpu, amp) { return __m_w; }
  void set_w(scalar_type v) restrict(cpu, amp) { __m_w = v; }
  scalar_type& ref_w() restrict(cpu, amp) { return __m_w; }
  scalar_type& ref_a() restrict(cpu, amp) { return __m_w; }
  __declspec(property(get = get_w, put = set_w)) scalar_type w;
  __declspec(property(get = get_w, put = set_w)) scalar_type a;
  double_2 get_xy() const restrict(cpu, amp) { return double_2(__m_x, __m_y); }
  void set_xy(const double_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) double_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) double_2 rg;
  double_2 get_xz() const restrict(cpu, amp) { return double_2(__m_x, __m_z); }
  void set_xz(const double_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) double_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) double_2 rb;
  double_2 get_xw() const restrict(cpu, amp) { return double_2(__m_x, __m_w); }
  void set_xw(const double_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_xw, put = set_xw)) double_2 xw;
  __declspec(property(get = get_xw, put = set_xw)) double_2 ra;
  double_2 get_yx() const restrict(cpu, amp) { return double_2(__m_y, __m_x); }
  void set_yx(const double_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) double_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) double_2 gr;
  double_2 get_yz() const restrict(cpu, amp) { return double_2(__m_y, __m_z); }
  void set_yz(const double_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) double_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) double_2 gb;
  double_2 get_yw() const restrict(cpu, amp) { return double_2(__m_y, __m_w); }
  void set_yw(const double_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_yw, put = set_yw)) double_2 yw;
  __declspec(property(get = get_yw, put = set_yw)) double_2 ga;
  double_2 get_zx() const restrict(cpu, amp) { return double_2(__m_z, __m_x); }
  void set_zx(const double_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) double_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) double_2 br;
  double_2 get_zy() const restrict(cpu, amp) { return double_2(__m_z, __m_y); }
  void set_zy(const double_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) double_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) double_2 bg;
  double_2 get_zw() const restrict(cpu, amp) { return double_2(__m_z, __m_w); }
  void set_zw(const double_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_zw, put = set_zw)) double_2 zw;
  __declspec(property(get = get_zw, put = set_zw)) double_2 ba;
  double_2 get_wx() const restrict(cpu, amp) { return double_2(__m_w, __m_x); }
  void set_wx(const double_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_wx, put = set_wx)) double_2 wx;
  __declspec(property(get = get_wx, put = set_wx)) double_2 ar;
  double_2 get_wy() const restrict(cpu, amp) { return double_2(__m_w, __m_y); }
  void set_wy(const double_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_wy, put = set_wy)) double_2 wy;
  __declspec(property(get = get_wy, put = set_wy)) double_2 ag;
  double_2 get_wz() const restrict(cpu, amp) { return double_2(__m_w, __m_z); }
  void set_wz(const double_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_wz, put = set_wz)) double_2 wz;
  __declspec(property(get = get_wz, put = set_wz)) double_2 ab;
  double_3 get_xyz() const restrict(cpu, amp) { return double_3(__m_x, __m_y, __m_z); }
  void set_xyz(const double_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) double_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) double_3 rgb;
  double_3 get_xyw() const restrict(cpu, amp) { return double_3(__m_x, __m_y, __m_w); }
  void set_xyw(const double_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xyw, put = set_xyw)) double_3 xyw;
  __declspec(property(get = get_xyw, put = set_xyw)) double_3 rga;
  double_3 get_xzy() const restrict(cpu, amp) { return double_3(__m_x, __m_z, __m_y); }
  void set_xzy(const double_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) double_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) double_3 rbg;
  double_3 get_xzw() const restrict(cpu, amp) { return double_3(__m_x, __m_z, __m_w); }
  void set_xzw(const double_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xzw, put = set_xzw)) double_3 xzw;
  __declspec(property(get = get_xzw, put = set_xzw)) double_3 rba;
  double_3 get_xwy() const restrict(cpu, amp) { return double_3(__m_x, __m_w, __m_y); }
  void set_xwy(const double_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xwy, put = set_xwy)) double_3 xwy;
  __declspec(property(get = get_xwy, put = set_xwy)) double_3 rag;
  double_3 get_xwz() const restrict(cpu, amp) { return double_3(__m_x, __m_w, __m_z); }
  void set_xwz(const double_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xwz, put = set_xwz)) double_3 xwz;
  __declspec(property(get = get_xwz, put = set_xwz)) double_3 rab;
  double_3 get_yxz() const restrict(cpu, amp) { return double_3(__m_y, __m_x, __m_z); }
  void set_yxz(const double_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) double_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) double_3 grb;
  double_3 get_yxw() const restrict(cpu, amp) { return double_3(__m_y, __m_x, __m_w); }
  void set_yxw(const double_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yxw, put = set_yxw)) double_3 yxw;
  __declspec(property(get = get_yxw, put = set_yxw)) double_3 gra;
  double_3 get_yzx() const restrict(cpu, amp) { return double_3(__m_y, __m_z, __m_x); }
  void set_yzx(const double_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) double_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) double_3 gbr;
  double_3 get_yzw() const restrict(cpu, amp) { return double_3(__m_y, __m_z, __m_w); }
  void set_yzw(const double_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yzw, put = set_yzw)) double_3 yzw;
  __declspec(property(get = get_yzw, put = set_yzw)) double_3 gba;
  double_3 get_ywx() const restrict(cpu, amp) { return double_3(__m_y, __m_w, __m_x); }
  void set_ywx(const double_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_ywx, put = set_ywx)) double_3 ywx;
  __declspec(property(get = get_ywx, put = set_ywx)) double_3 gar;
  double_3 get_ywz() const restrict(cpu, amp) { return double_3(__m_y, __m_w, __m_z); }
  void set_ywz(const double_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_ywz, put = set_ywz)) double_3 ywz;
  __declspec(property(get = get_ywz, put = set_ywz)) double_3 gab;
  double_3 get_zxy() const restrict(cpu, amp) { return double_3(__m_z, __m_x, __m_y); }
  void set_zxy(const double_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) double_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) double_3 brg;
  double_3 get_zxw() const restrict(cpu, amp) { return double_3(__m_z, __m_x, __m_w); }
  void set_zxw(const double_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zxw, put = set_zxw)) double_3 zxw;
  __declspec(property(get = get_zxw, put = set_zxw)) double_3 bra;
  double_3 get_zyx() const restrict(cpu, amp) { return double_3(__m_z, __m_y, __m_x); }
  void set_zyx(const double_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) double_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) double_3 bgr;
  double_3 get_zyw() const restrict(cpu, amp) { return double_3(__m_z, __m_y, __m_w); }
  void set_zyw(const double_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zyw, put = set_zyw)) double_3 zyw;
  __declspec(property(get = get_zyw, put = set_zyw)) double_3 bga;
  double_3 get_zwx() const restrict(cpu, amp) { return double_3(__m_z, __m_w, __m_x); }
  void set_zwx(const double_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zwx, put = set_zwx)) double_3 zwx;
  __declspec(property(get = get_zwx, put = set_zwx)) double_3 bar;
  double_3 get_zwy() const restrict(cpu, amp) { return double_3(__m_z, __m_w, __m_y); }
  void set_zwy(const double_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zwy, put = set_zwy)) double_3 zwy;
  __declspec(property(get = get_zwy, put = set_zwy)) double_3 bag;
  double_3 get_wxy() const restrict(cpu, amp) { return double_3(__m_w, __m_x, __m_y); }
  void set_wxy(const double_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wxy, put = set_wxy)) double_3 wxy;
  __declspec(property(get = get_wxy, put = set_wxy)) double_3 arg;
  double_3 get_wxz() const restrict(cpu, amp) { return double_3(__m_w, __m_x, __m_z); }
  void set_wxz(const double_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wxz, put = set_wxz)) double_3 wxz;
  __declspec(property(get = get_wxz, put = set_wxz)) double_3 arb;
  double_3 get_wyx() const restrict(cpu, amp) { return double_3(__m_w, __m_y, __m_x); }
  void set_wyx(const double_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wyx, put = set_wyx)) double_3 wyx;
  __declspec(property(get = get_wyx, put = set_wyx)) double_3 agr;
  double_3 get_wyz() const restrict(cpu, amp) { return double_3(__m_w, __m_y, __m_z); }
  void set_wyz(const double_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wyz, put = set_wyz)) double_3 wyz;
  __declspec(property(get = get_wyz, put = set_wyz)) double_3 agb;
  double_3 get_wzx() const restrict(cpu, amp) { return double_3(__m_w, __m_z, __m_x); }
  void set_wzx(const double_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wzx, put = set_wzx)) double_3 wzx;
  __declspec(property(get = get_wzx, put = set_wzx)) double_3 abr;
  double_3 get_wzy() const restrict(cpu, amp) { return double_3(__m_w, __m_z, __m_y); }
  void set_wzy(const double_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wzy, put = set_wzy)) double_3 wzy;
  __declspec(property(get = get_wzy, put = set_wzy)) double_3 abg;
  double_4 get_xyzw() const restrict(cpu, amp) { return double_4(__m_x, __m_y, __m_z, __m_w); }
  void set_xyzw(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xyzw, put = set_xyzw)) double_4 xyzw;
  __declspec(property(get = get_xyzw, put = set_xyzw)) double_4 rgba;
  double_4 get_xywz() const restrict(cpu, amp) { return double_4(__m_x, __m_y, __m_w, __m_z); }
  void set_xywz(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xywz, put = set_xywz)) double_4 xywz;
  __declspec(property(get = get_xywz, put = set_xywz)) double_4 rgab;
  double_4 get_xzyw() const restrict(cpu, amp) { return double_4(__m_x, __m_z, __m_y, __m_w); }
  void set_xzyw(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xzyw, put = set_xzyw)) double_4 xzyw;
  __declspec(property(get = get_xzyw, put = set_xzyw)) double_4 rbga;
  double_4 get_xzwy() const restrict(cpu, amp) { return double_4(__m_x, __m_z, __m_w, __m_y); }
  void set_xzwy(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xzwy, put = set_xzwy)) double_4 xzwy;
  __declspec(property(get = get_xzwy, put = set_xzwy)) double_4 rbag;
  double_4 get_xwyz() const restrict(cpu, amp) { return double_4(__m_x, __m_w, __m_y, __m_z); }
  void set_xwyz(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xwyz, put = set_xwyz)) double_4 xwyz;
  __declspec(property(get = get_xwyz, put = set_xwyz)) double_4 ragb;
  double_4 get_xwzy() const restrict(cpu, amp) { return double_4(__m_x, __m_w, __m_z, __m_y); }
  void set_xwzy(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xwzy, put = set_xwzy)) double_4 xwzy;
  __declspec(property(get = get_xwzy, put = set_xwzy)) double_4 rabg;
  double_4 get_yxzw() const restrict(cpu, amp) { return double_4(__m_y, __m_x, __m_z, __m_w); }
  void set_yxzw(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yxzw, put = set_yxzw)) double_4 yxzw;
  __declspec(property(get = get_yxzw, put = set_yxzw)) double_4 grba;
  double_4 get_yxwz() const restrict(cpu, amp) { return double_4(__m_y, __m_x, __m_w, __m_z); }
  void set_yxwz(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_yxwz, put = set_yxwz)) double_4 yxwz;
  __declspec(property(get = get_yxwz, put = set_yxwz)) double_4 grab;
  double_4 get_yzxw() const restrict(cpu, amp) { return double_4(__m_y, __m_z, __m_x, __m_w); }
  void set_yzxw(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yzxw, put = set_yzxw)) double_4 yzxw;
  __declspec(property(get = get_yzxw, put = set_yzxw)) double_4 gbra;
  double_4 get_yzwx() const restrict(cpu, amp) { return double_4(__m_y, __m_z, __m_w, __m_x); }
  void set_yzwx(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_yzwx, put = set_yzwx)) double_4 yzwx;
  __declspec(property(get = get_yzwx, put = set_yzwx)) double_4 gbar;
  double_4 get_ywxz() const restrict(cpu, amp) { return double_4(__m_y, __m_w, __m_x, __m_z); }
  void set_ywxz(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_ywxz, put = set_ywxz)) double_4 ywxz;
  __declspec(property(get = get_ywxz, put = set_ywxz)) double_4 garb;
  double_4 get_ywzx() const restrict(cpu, amp) { return double_4(__m_y, __m_w, __m_z, __m_x); }
  void set_ywzx(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_ywzx, put = set_ywzx)) double_4 ywzx;
  __declspec(property(get = get_ywzx, put = set_ywzx)) double_4 gabr;
  double_4 get_zxyw() const restrict(cpu, amp) { return double_4(__m_z, __m_x, __m_y, __m_w); }
  void set_zxyw(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zxyw, put = set_zxyw)) double_4 zxyw;
  __declspec(property(get = get_zxyw, put = set_zxyw)) double_4 brga;
  double_4 get_zxwy() const restrict(cpu, amp) { return double_4(__m_z, __m_x, __m_w, __m_y); }
  void set_zxwy(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zxwy, put = set_zxwy)) double_4 zxwy;
  __declspec(property(get = get_zxwy, put = set_zxwy)) double_4 brag;
  double_4 get_zyxw() const restrict(cpu, amp) { return double_4(__m_z, __m_y, __m_x, __m_w); }
  void set_zyxw(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zyxw, put = set_zyxw)) double_4 zyxw;
  __declspec(property(get = get_zyxw, put = set_zyxw)) double_4 bgra;
  double_4 get_zywx() const restrict(cpu, amp) { return double_4(__m_z, __m_y, __m_w, __m_x); }
  void set_zywx(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zywx, put = set_zywx)) double_4 zywx;
  __declspec(property(get = get_zywx, put = set_zywx)) double_4 bgar;
  double_4 get_zwxy() const restrict(cpu, amp) { return double_4(__m_z, __m_w, __m_x, __m_y); }
  void set_zwxy(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zwxy, put = set_zwxy)) double_4 zwxy;
  __declspec(property(get = get_zwxy, put = set_zwxy)) double_4 barg;
  double_4 get_zwyx() const restrict(cpu, amp) { return double_4(__m_z, __m_w, __m_y, __m_x); }
  void set_zwyx(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zwyx, put = set_zwyx)) double_4 zwyx;
  __declspec(property(get = get_zwyx, put = set_zwyx)) double_4 bagr;
  double_4 get_wxyz() const restrict(cpu, amp) { return double_4(__m_w, __m_x, __m_y, __m_z); }
  void set_wxyz(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wxyz, put = set_wxyz)) double_4 wxyz;
  __declspec(property(get = get_wxyz, put = set_wxyz)) double_4 argb;
  double_4 get_wxzy() const restrict(cpu, amp) { return double_4(__m_w, __m_x, __m_z, __m_y); }
  void set_wxzy(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wxzy, put = set_wxzy)) double_4 wxzy;
  __declspec(property(get = get_wxzy, put = set_wxzy)) double_4 arbg;
  double_4 get_wyxz() const restrict(cpu, amp) { return double_4(__m_w, __m_y, __m_x, __m_z); }
  void set_wyxz(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wyxz, put = set_wyxz)) double_4 wyxz;
  __declspec(property(get = get_wyxz, put = set_wyxz)) double_4 agrb;
  double_4 get_wyzx() const restrict(cpu, amp) { return double_4(__m_w, __m_y, __m_z, __m_x); }
  void set_wyzx(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wyzx, put = set_wyzx)) double_4 wyzx;
  __declspec(property(get = get_wyzx, put = set_wyzx)) double_4 agbr;
  double_4 get_wzxy() const restrict(cpu, amp) { return double_4(__m_w, __m_z, __m_x, __m_y); }
  void set_wzxy(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wzxy, put = set_wzxy)) double_4 wzxy;
  __declspec(property(get = get_wzxy, put = set_wzxy)) double_4 abrg;
  double_4 get_wzyx() const restrict(cpu, amp) { return double_4(__m_w, __m_z, __m_y, __m_x); }
  void set_wzyx(const double_4& v) restrict(cpu, amp) {
    const double_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wzyx, put = set_wzyx)) double_4 wzyx;
  __declspec(property(get = get_wzyx, put = set_wzyx)) double_4 abgr;

  double_4& operator+=(const double_4& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    __m_w += o.__m_w;
    return *this;
  }
  friend double_4 operator+(double_4 a, const double_4& b) restrict(cpu, amp) { return a += b; }
  double_4& operator-=(const double_4& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    __m_w -= o.__m_w;
    return *this;
  }
  friend double_4 operator-(double_4 a, const double_4& b) restrict(cpu, amp) { return a -= b; }
  double_4& operator*=(const double_4& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    __m_w *= o.__m_w;
    return *this;
  }
  friend double_4 operator*(double_4 a, const double_4& b) restrict(cpu, amp) { return a *= b; }
  double_4& operator/=(const double_4& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    __m_w /= o.__m_w;
    return *this;
  }
  friend double_4 operator/(double_4 a, const double_4& b) restrict(cpu, amp) { return a /= b; }
  double_4 operator-() const restrict(cpu, amp) { return double_4(-__m_x, -__m_y, -__m_z, -__m_w); }
  double_4& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    ++__m_w;
    return *this;
  }
  double_4 operator++(int) restrict(cpu, amp) {
    double_4 r = *this;
    ++*this;
    return r;
  }
  double_4& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    --__m_w;
    return *this;
  }
  double_4 operator--(int) restrict(cpu, amp) {
    double_4 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const double_4& a, const double_4& b) restrict(cpu, amp) {
    return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z && a.__m_w == b.__m_w;
  }
  friend bool operator!=(const double_4& a, const double_4& b) restrict(cpu, amp) { return ! (a == b); }
};

class norm_4 {
 public:
  typedef norm value_type;
  static const int size = 4;

 private:
  typedef norm scalar_type;
  scalar_type __m_x, __m_y, __m_z, __m_w;

 public:
  norm_4() restrict(cpu, amp) : __m_x(scalar_type()), __m_y(scalar_type()), __m_z(scalar_type()), __m_w(scalar_type()) {}
  norm_4(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  norm_4(scalar_type vx, scalar_type vy, scalar_type vz, scalar_type vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  // From float and unorm components, as MSVC's C++ AMP has them.
  explicit norm_4(float v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  norm_4(float vx, float vy, float vz, float vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  explicit norm_4(unorm v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  norm_4(unorm vx, unorm vy, unorm vz, unorm vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  norm_4(const norm_4&) restrict(cpu, amp) = default;
  norm_4& operator=(const norm_4&) restrict(cpu, amp) = default;
  explicit norm_4(const uint_4& o) restrict(cpu, amp);
  explicit norm_4(const int_4& o) restrict(cpu, amp);
  explicit norm_4(const float_4& o) restrict(cpu, amp);
  explicit norm_4(const double_4& o) restrict(cpu, amp);
  explicit norm_4(const unorm_4& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  scalar_type get_w() const restrict(cpu, amp) { return __m_w; }
  void set_w(scalar_type v) restrict(cpu, amp) { __m_w = v; }
  scalar_type& ref_w() restrict(cpu, amp) { return __m_w; }
  scalar_type& ref_a() restrict(cpu, amp) { return __m_w; }
  __declspec(property(get = get_w, put = set_w)) scalar_type w;
  __declspec(property(get = get_w, put = set_w)) scalar_type a;
  norm_2 get_xy() const restrict(cpu, amp) { return norm_2(__m_x, __m_y); }
  void set_xy(const norm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) norm_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) norm_2 rg;
  norm_2 get_xz() const restrict(cpu, amp) { return norm_2(__m_x, __m_z); }
  void set_xz(const norm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) norm_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) norm_2 rb;
  norm_2 get_xw() const restrict(cpu, amp) { return norm_2(__m_x, __m_w); }
  void set_xw(const norm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_xw, put = set_xw)) norm_2 xw;
  __declspec(property(get = get_xw, put = set_xw)) norm_2 ra;
  norm_2 get_yx() const restrict(cpu, amp) { return norm_2(__m_y, __m_x); }
  void set_yx(const norm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) norm_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) norm_2 gr;
  norm_2 get_yz() const restrict(cpu, amp) { return norm_2(__m_y, __m_z); }
  void set_yz(const norm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) norm_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) norm_2 gb;
  norm_2 get_yw() const restrict(cpu, amp) { return norm_2(__m_y, __m_w); }
  void set_yw(const norm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_yw, put = set_yw)) norm_2 yw;
  __declspec(property(get = get_yw, put = set_yw)) norm_2 ga;
  norm_2 get_zx() const restrict(cpu, amp) { return norm_2(__m_z, __m_x); }
  void set_zx(const norm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) norm_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) norm_2 br;
  norm_2 get_zy() const restrict(cpu, amp) { return norm_2(__m_z, __m_y); }
  void set_zy(const norm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) norm_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) norm_2 bg;
  norm_2 get_zw() const restrict(cpu, amp) { return norm_2(__m_z, __m_w); }
  void set_zw(const norm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_zw, put = set_zw)) norm_2 zw;
  __declspec(property(get = get_zw, put = set_zw)) norm_2 ba;
  norm_2 get_wx() const restrict(cpu, amp) { return norm_2(__m_w, __m_x); }
  void set_wx(const norm_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_wx, put = set_wx)) norm_2 wx;
  __declspec(property(get = get_wx, put = set_wx)) norm_2 ar;
  norm_2 get_wy() const restrict(cpu, amp) { return norm_2(__m_w, __m_y); }
  void set_wy(const norm_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_wy, put = set_wy)) norm_2 wy;
  __declspec(property(get = get_wy, put = set_wy)) norm_2 ag;
  norm_2 get_wz() const restrict(cpu, amp) { return norm_2(__m_w, __m_z); }
  void set_wz(const norm_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_wz, put = set_wz)) norm_2 wz;
  __declspec(property(get = get_wz, put = set_wz)) norm_2 ab;
  norm_3 get_xyz() const restrict(cpu, amp) { return norm_3(__m_x, __m_y, __m_z); }
  void set_xyz(const norm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) norm_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) norm_3 rgb;
  norm_3 get_xyw() const restrict(cpu, amp) { return norm_3(__m_x, __m_y, __m_w); }
  void set_xyw(const norm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xyw, put = set_xyw)) norm_3 xyw;
  __declspec(property(get = get_xyw, put = set_xyw)) norm_3 rga;
  norm_3 get_xzy() const restrict(cpu, amp) { return norm_3(__m_x, __m_z, __m_y); }
  void set_xzy(const norm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) norm_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) norm_3 rbg;
  norm_3 get_xzw() const restrict(cpu, amp) { return norm_3(__m_x, __m_z, __m_w); }
  void set_xzw(const norm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xzw, put = set_xzw)) norm_3 xzw;
  __declspec(property(get = get_xzw, put = set_xzw)) norm_3 rba;
  norm_3 get_xwy() const restrict(cpu, amp) { return norm_3(__m_x, __m_w, __m_y); }
  void set_xwy(const norm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xwy, put = set_xwy)) norm_3 xwy;
  __declspec(property(get = get_xwy, put = set_xwy)) norm_3 rag;
  norm_3 get_xwz() const restrict(cpu, amp) { return norm_3(__m_x, __m_w, __m_z); }
  void set_xwz(const norm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xwz, put = set_xwz)) norm_3 xwz;
  __declspec(property(get = get_xwz, put = set_xwz)) norm_3 rab;
  norm_3 get_yxz() const restrict(cpu, amp) { return norm_3(__m_y, __m_x, __m_z); }
  void set_yxz(const norm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) norm_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) norm_3 grb;
  norm_3 get_yxw() const restrict(cpu, amp) { return norm_3(__m_y, __m_x, __m_w); }
  void set_yxw(const norm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yxw, put = set_yxw)) norm_3 yxw;
  __declspec(property(get = get_yxw, put = set_yxw)) norm_3 gra;
  norm_3 get_yzx() const restrict(cpu, amp) { return norm_3(__m_y, __m_z, __m_x); }
  void set_yzx(const norm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) norm_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) norm_3 gbr;
  norm_3 get_yzw() const restrict(cpu, amp) { return norm_3(__m_y, __m_z, __m_w); }
  void set_yzw(const norm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yzw, put = set_yzw)) norm_3 yzw;
  __declspec(property(get = get_yzw, put = set_yzw)) norm_3 gba;
  norm_3 get_ywx() const restrict(cpu, amp) { return norm_3(__m_y, __m_w, __m_x); }
  void set_ywx(const norm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_ywx, put = set_ywx)) norm_3 ywx;
  __declspec(property(get = get_ywx, put = set_ywx)) norm_3 gar;
  norm_3 get_ywz() const restrict(cpu, amp) { return norm_3(__m_y, __m_w, __m_z); }
  void set_ywz(const norm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_ywz, put = set_ywz)) norm_3 ywz;
  __declspec(property(get = get_ywz, put = set_ywz)) norm_3 gab;
  norm_3 get_zxy() const restrict(cpu, amp) { return norm_3(__m_z, __m_x, __m_y); }
  void set_zxy(const norm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) norm_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) norm_3 brg;
  norm_3 get_zxw() const restrict(cpu, amp) { return norm_3(__m_z, __m_x, __m_w); }
  void set_zxw(const norm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zxw, put = set_zxw)) norm_3 zxw;
  __declspec(property(get = get_zxw, put = set_zxw)) norm_3 bra;
  norm_3 get_zyx() const restrict(cpu, amp) { return norm_3(__m_z, __m_y, __m_x); }
  void set_zyx(const norm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) norm_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) norm_3 bgr;
  norm_3 get_zyw() const restrict(cpu, amp) { return norm_3(__m_z, __m_y, __m_w); }
  void set_zyw(const norm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zyw, put = set_zyw)) norm_3 zyw;
  __declspec(property(get = get_zyw, put = set_zyw)) norm_3 bga;
  norm_3 get_zwx() const restrict(cpu, amp) { return norm_3(__m_z, __m_w, __m_x); }
  void set_zwx(const norm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zwx, put = set_zwx)) norm_3 zwx;
  __declspec(property(get = get_zwx, put = set_zwx)) norm_3 bar;
  norm_3 get_zwy() const restrict(cpu, amp) { return norm_3(__m_z, __m_w, __m_y); }
  void set_zwy(const norm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zwy, put = set_zwy)) norm_3 zwy;
  __declspec(property(get = get_zwy, put = set_zwy)) norm_3 bag;
  norm_3 get_wxy() const restrict(cpu, amp) { return norm_3(__m_w, __m_x, __m_y); }
  void set_wxy(const norm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wxy, put = set_wxy)) norm_3 wxy;
  __declspec(property(get = get_wxy, put = set_wxy)) norm_3 arg;
  norm_3 get_wxz() const restrict(cpu, amp) { return norm_3(__m_w, __m_x, __m_z); }
  void set_wxz(const norm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wxz, put = set_wxz)) norm_3 wxz;
  __declspec(property(get = get_wxz, put = set_wxz)) norm_3 arb;
  norm_3 get_wyx() const restrict(cpu, amp) { return norm_3(__m_w, __m_y, __m_x); }
  void set_wyx(const norm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wyx, put = set_wyx)) norm_3 wyx;
  __declspec(property(get = get_wyx, put = set_wyx)) norm_3 agr;
  norm_3 get_wyz() const restrict(cpu, amp) { return norm_3(__m_w, __m_y, __m_z); }
  void set_wyz(const norm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wyz, put = set_wyz)) norm_3 wyz;
  __declspec(property(get = get_wyz, put = set_wyz)) norm_3 agb;
  norm_3 get_wzx() const restrict(cpu, amp) { return norm_3(__m_w, __m_z, __m_x); }
  void set_wzx(const norm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wzx, put = set_wzx)) norm_3 wzx;
  __declspec(property(get = get_wzx, put = set_wzx)) norm_3 abr;
  norm_3 get_wzy() const restrict(cpu, amp) { return norm_3(__m_w, __m_z, __m_y); }
  void set_wzy(const norm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wzy, put = set_wzy)) norm_3 wzy;
  __declspec(property(get = get_wzy, put = set_wzy)) norm_3 abg;
  norm_4 get_xyzw() const restrict(cpu, amp) { return norm_4(__m_x, __m_y, __m_z, __m_w); }
  void set_xyzw(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xyzw, put = set_xyzw)) norm_4 xyzw;
  __declspec(property(get = get_xyzw, put = set_xyzw)) norm_4 rgba;
  norm_4 get_xywz() const restrict(cpu, amp) { return norm_4(__m_x, __m_y, __m_w, __m_z); }
  void set_xywz(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xywz, put = set_xywz)) norm_4 xywz;
  __declspec(property(get = get_xywz, put = set_xywz)) norm_4 rgab;
  norm_4 get_xzyw() const restrict(cpu, amp) { return norm_4(__m_x, __m_z, __m_y, __m_w); }
  void set_xzyw(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xzyw, put = set_xzyw)) norm_4 xzyw;
  __declspec(property(get = get_xzyw, put = set_xzyw)) norm_4 rbga;
  norm_4 get_xzwy() const restrict(cpu, amp) { return norm_4(__m_x, __m_z, __m_w, __m_y); }
  void set_xzwy(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xzwy, put = set_xzwy)) norm_4 xzwy;
  __declspec(property(get = get_xzwy, put = set_xzwy)) norm_4 rbag;
  norm_4 get_xwyz() const restrict(cpu, amp) { return norm_4(__m_x, __m_w, __m_y, __m_z); }
  void set_xwyz(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xwyz, put = set_xwyz)) norm_4 xwyz;
  __declspec(property(get = get_xwyz, put = set_xwyz)) norm_4 ragb;
  norm_4 get_xwzy() const restrict(cpu, amp) { return norm_4(__m_x, __m_w, __m_z, __m_y); }
  void set_xwzy(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xwzy, put = set_xwzy)) norm_4 xwzy;
  __declspec(property(get = get_xwzy, put = set_xwzy)) norm_4 rabg;
  norm_4 get_yxzw() const restrict(cpu, amp) { return norm_4(__m_y, __m_x, __m_z, __m_w); }
  void set_yxzw(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yxzw, put = set_yxzw)) norm_4 yxzw;
  __declspec(property(get = get_yxzw, put = set_yxzw)) norm_4 grba;
  norm_4 get_yxwz() const restrict(cpu, amp) { return norm_4(__m_y, __m_x, __m_w, __m_z); }
  void set_yxwz(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_yxwz, put = set_yxwz)) norm_4 yxwz;
  __declspec(property(get = get_yxwz, put = set_yxwz)) norm_4 grab;
  norm_4 get_yzxw() const restrict(cpu, amp) { return norm_4(__m_y, __m_z, __m_x, __m_w); }
  void set_yzxw(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yzxw, put = set_yzxw)) norm_4 yzxw;
  __declspec(property(get = get_yzxw, put = set_yzxw)) norm_4 gbra;
  norm_4 get_yzwx() const restrict(cpu, amp) { return norm_4(__m_y, __m_z, __m_w, __m_x); }
  void set_yzwx(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_yzwx, put = set_yzwx)) norm_4 yzwx;
  __declspec(property(get = get_yzwx, put = set_yzwx)) norm_4 gbar;
  norm_4 get_ywxz() const restrict(cpu, amp) { return norm_4(__m_y, __m_w, __m_x, __m_z); }
  void set_ywxz(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_ywxz, put = set_ywxz)) norm_4 ywxz;
  __declspec(property(get = get_ywxz, put = set_ywxz)) norm_4 garb;
  norm_4 get_ywzx() const restrict(cpu, amp) { return norm_4(__m_y, __m_w, __m_z, __m_x); }
  void set_ywzx(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_ywzx, put = set_ywzx)) norm_4 ywzx;
  __declspec(property(get = get_ywzx, put = set_ywzx)) norm_4 gabr;
  norm_4 get_zxyw() const restrict(cpu, amp) { return norm_4(__m_z, __m_x, __m_y, __m_w); }
  void set_zxyw(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zxyw, put = set_zxyw)) norm_4 zxyw;
  __declspec(property(get = get_zxyw, put = set_zxyw)) norm_4 brga;
  norm_4 get_zxwy() const restrict(cpu, amp) { return norm_4(__m_z, __m_x, __m_w, __m_y); }
  void set_zxwy(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zxwy, put = set_zxwy)) norm_4 zxwy;
  __declspec(property(get = get_zxwy, put = set_zxwy)) norm_4 brag;
  norm_4 get_zyxw() const restrict(cpu, amp) { return norm_4(__m_z, __m_y, __m_x, __m_w); }
  void set_zyxw(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zyxw, put = set_zyxw)) norm_4 zyxw;
  __declspec(property(get = get_zyxw, put = set_zyxw)) norm_4 bgra;
  norm_4 get_zywx() const restrict(cpu, amp) { return norm_4(__m_z, __m_y, __m_w, __m_x); }
  void set_zywx(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zywx, put = set_zywx)) norm_4 zywx;
  __declspec(property(get = get_zywx, put = set_zywx)) norm_4 bgar;
  norm_4 get_zwxy() const restrict(cpu, amp) { return norm_4(__m_z, __m_w, __m_x, __m_y); }
  void set_zwxy(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zwxy, put = set_zwxy)) norm_4 zwxy;
  __declspec(property(get = get_zwxy, put = set_zwxy)) norm_4 barg;
  norm_4 get_zwyx() const restrict(cpu, amp) { return norm_4(__m_z, __m_w, __m_y, __m_x); }
  void set_zwyx(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zwyx, put = set_zwyx)) norm_4 zwyx;
  __declspec(property(get = get_zwyx, put = set_zwyx)) norm_4 bagr;
  norm_4 get_wxyz() const restrict(cpu, amp) { return norm_4(__m_w, __m_x, __m_y, __m_z); }
  void set_wxyz(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wxyz, put = set_wxyz)) norm_4 wxyz;
  __declspec(property(get = get_wxyz, put = set_wxyz)) norm_4 argb;
  norm_4 get_wxzy() const restrict(cpu, amp) { return norm_4(__m_w, __m_x, __m_z, __m_y); }
  void set_wxzy(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wxzy, put = set_wxzy)) norm_4 wxzy;
  __declspec(property(get = get_wxzy, put = set_wxzy)) norm_4 arbg;
  norm_4 get_wyxz() const restrict(cpu, amp) { return norm_4(__m_w, __m_y, __m_x, __m_z); }
  void set_wyxz(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wyxz, put = set_wyxz)) norm_4 wyxz;
  __declspec(property(get = get_wyxz, put = set_wyxz)) norm_4 agrb;
  norm_4 get_wyzx() const restrict(cpu, amp) { return norm_4(__m_w, __m_y, __m_z, __m_x); }
  void set_wyzx(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wyzx, put = set_wyzx)) norm_4 wyzx;
  __declspec(property(get = get_wyzx, put = set_wyzx)) norm_4 agbr;
  norm_4 get_wzxy() const restrict(cpu, amp) { return norm_4(__m_w, __m_z, __m_x, __m_y); }
  void set_wzxy(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wzxy, put = set_wzxy)) norm_4 wzxy;
  __declspec(property(get = get_wzxy, put = set_wzxy)) norm_4 abrg;
  norm_4 get_wzyx() const restrict(cpu, amp) { return norm_4(__m_w, __m_z, __m_y, __m_x); }
  void set_wzyx(const norm_4& v) restrict(cpu, amp) {
    const norm_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wzyx, put = set_wzyx)) norm_4 wzyx;
  __declspec(property(get = get_wzyx, put = set_wzyx)) norm_4 abgr;

  norm_4& operator+=(const norm_4& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    __m_w += o.__m_w;
    return *this;
  }
  friend norm_4 operator+(norm_4 a, const norm_4& b) restrict(cpu, amp) { return a += b; }
  norm_4& operator-=(const norm_4& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    __m_w -= o.__m_w;
    return *this;
  }
  friend norm_4 operator-(norm_4 a, const norm_4& b) restrict(cpu, amp) { return a -= b; }
  norm_4& operator*=(const norm_4& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    __m_w *= o.__m_w;
    return *this;
  }
  friend norm_4 operator*(norm_4 a, const norm_4& b) restrict(cpu, amp) { return a *= b; }
  norm_4& operator/=(const norm_4& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    __m_w /= o.__m_w;
    return *this;
  }
  friend norm_4 operator/(norm_4 a, const norm_4& b) restrict(cpu, amp) { return a /= b; }
  norm_4 operator-() const restrict(cpu, amp) { return norm_4(-__m_x, -__m_y, -__m_z, -__m_w); }
  norm_4& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    ++__m_w;
    return *this;
  }
  norm_4 operator++(int) restrict(cpu, amp) {
    norm_4 r = *this;
    ++*this;
    return r;
  }
  norm_4& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    --__m_w;
    return *this;
  }
  norm_4 operator--(int) restrict(cpu, amp) {
    norm_4 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const norm_4& a, const norm_4& b) restrict(cpu, amp) {
    return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z && a.__m_w == b.__m_w;
  }
  friend bool operator!=(const norm_4& a, const norm_4& b) restrict(cpu, amp) { return ! (a == b); }
};

class unorm_4 {
 public:
  typedef unorm value_type;
  static const int size = 4;

 private:
  typedef unorm scalar_type;
  scalar_type __m_x, __m_y, __m_z, __m_w;

 public:
  unorm_4() restrict(cpu, amp) : __m_x(scalar_type()), __m_y(scalar_type()), __m_z(scalar_type()), __m_w(scalar_type()) {}
  unorm_4(scalar_type v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  unorm_4(scalar_type vx, scalar_type vy, scalar_type vz, scalar_type vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  // From float components, as MSVC's C++ AMP has them.
  explicit unorm_4(float v) restrict(cpu, amp) : __m_x(v), __m_y(v), __m_z(v), __m_w(v) {}
  unorm_4(float vx, float vy, float vz, float vw) restrict(cpu, amp) : __m_x(vx), __m_y(vy), __m_z(vz), __m_w(vw) {}
  unorm_4(const unorm_4&) restrict(cpu, amp) = default;
  unorm_4& operator=(const unorm_4&) restrict(cpu, amp) = default;
  explicit unorm_4(const uint_4& o) restrict(cpu, amp);
  explicit unorm_4(const int_4& o) restrict(cpu, amp);
  explicit unorm_4(const float_4& o) restrict(cpu, amp);
  explicit unorm_4(const double_4& o) restrict(cpu, amp);
  explicit unorm_4(const norm_4& o) restrict(cpu, amp);

  scalar_type get_x() const restrict(cpu, amp) { return __m_x; }
  void set_x(scalar_type v) restrict(cpu, amp) { __m_x = v; }
  scalar_type& ref_x() restrict(cpu, amp) { return __m_x; }
  scalar_type& ref_r() restrict(cpu, amp) { return __m_x; }
  __declspec(property(get = get_x, put = set_x)) scalar_type x;
  __declspec(property(get = get_x, put = set_x)) scalar_type r;
  scalar_type get_y() const restrict(cpu, amp) { return __m_y; }
  void set_y(scalar_type v) restrict(cpu, amp) { __m_y = v; }
  scalar_type& ref_y() restrict(cpu, amp) { return __m_y; }
  scalar_type& ref_g() restrict(cpu, amp) { return __m_y; }
  __declspec(property(get = get_y, put = set_y)) scalar_type y;
  __declspec(property(get = get_y, put = set_y)) scalar_type g;
  scalar_type get_z() const restrict(cpu, amp) { return __m_z; }
  void set_z(scalar_type v) restrict(cpu, amp) { __m_z = v; }
  scalar_type& ref_z() restrict(cpu, amp) { return __m_z; }
  scalar_type& ref_b() restrict(cpu, amp) { return __m_z; }
  __declspec(property(get = get_z, put = set_z)) scalar_type z;
  __declspec(property(get = get_z, put = set_z)) scalar_type b;
  scalar_type get_w() const restrict(cpu, amp) { return __m_w; }
  void set_w(scalar_type v) restrict(cpu, amp) { __m_w = v; }
  scalar_type& ref_w() restrict(cpu, amp) { return __m_w; }
  scalar_type& ref_a() restrict(cpu, amp) { return __m_w; }
  __declspec(property(get = get_w, put = set_w)) scalar_type w;
  __declspec(property(get = get_w, put = set_w)) scalar_type a;
  unorm_2 get_xy() const restrict(cpu, amp) { return unorm_2(__m_x, __m_y); }
  void set_xy(const unorm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_xy, put = set_xy)) unorm_2 xy;
  __declspec(property(get = get_xy, put = set_xy)) unorm_2 rg;
  unorm_2 get_xz() const restrict(cpu, amp) { return unorm_2(__m_x, __m_z); }
  void set_xz(const unorm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_xz, put = set_xz)) unorm_2 xz;
  __declspec(property(get = get_xz, put = set_xz)) unorm_2 rb;
  unorm_2 get_xw() const restrict(cpu, amp) { return unorm_2(__m_x, __m_w); }
  void set_xw(const unorm_2& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_xw, put = set_xw)) unorm_2 xw;
  __declspec(property(get = get_xw, put = set_xw)) unorm_2 ra;
  unorm_2 get_yx() const restrict(cpu, amp) { return unorm_2(__m_y, __m_x); }
  void set_yx(const unorm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_yx, put = set_yx)) unorm_2 yx;
  __declspec(property(get = get_yx, put = set_yx)) unorm_2 gr;
  unorm_2 get_yz() const restrict(cpu, amp) { return unorm_2(__m_y, __m_z); }
  void set_yz(const unorm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_yz, put = set_yz)) unorm_2 yz;
  __declspec(property(get = get_yz, put = set_yz)) unorm_2 gb;
  unorm_2 get_yw() const restrict(cpu, amp) { return unorm_2(__m_y, __m_w); }
  void set_yw(const unorm_2& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_yw, put = set_yw)) unorm_2 yw;
  __declspec(property(get = get_yw, put = set_yw)) unorm_2 ga;
  unorm_2 get_zx() const restrict(cpu, amp) { return unorm_2(__m_z, __m_x); }
  void set_zx(const unorm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_zx, put = set_zx)) unorm_2 zx;
  __declspec(property(get = get_zx, put = set_zx)) unorm_2 br;
  unorm_2 get_zy() const restrict(cpu, amp) { return unorm_2(__m_z, __m_y); }
  void set_zy(const unorm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_zy, put = set_zy)) unorm_2 zy;
  __declspec(property(get = get_zy, put = set_zy)) unorm_2 bg;
  unorm_2 get_zw() const restrict(cpu, amp) { return unorm_2(__m_z, __m_w); }
  void set_zw(const unorm_2& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
  }
  __declspec(property(get = get_zw, put = set_zw)) unorm_2 zw;
  __declspec(property(get = get_zw, put = set_zw)) unorm_2 ba;
  unorm_2 get_wx() const restrict(cpu, amp) { return unorm_2(__m_w, __m_x); }
  void set_wx(const unorm_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
  }
  __declspec(property(get = get_wx, put = set_wx)) unorm_2 wx;
  __declspec(property(get = get_wx, put = set_wx)) unorm_2 ar;
  unorm_2 get_wy() const restrict(cpu, amp) { return unorm_2(__m_w, __m_y); }
  void set_wy(const unorm_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
  }
  __declspec(property(get = get_wy, put = set_wy)) unorm_2 wy;
  __declspec(property(get = get_wy, put = set_wy)) unorm_2 ag;
  unorm_2 get_wz() const restrict(cpu, amp) { return unorm_2(__m_w, __m_z); }
  void set_wz(const unorm_2& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
  }
  __declspec(property(get = get_wz, put = set_wz)) unorm_2 wz;
  __declspec(property(get = get_wz, put = set_wz)) unorm_2 ab;
  unorm_3 get_xyz() const restrict(cpu, amp) { return unorm_3(__m_x, __m_y, __m_z); }
  void set_xyz(const unorm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xyz, put = set_xyz)) unorm_3 xyz;
  __declspec(property(get = get_xyz, put = set_xyz)) unorm_3 rgb;
  unorm_3 get_xyw() const restrict(cpu, amp) { return unorm_3(__m_x, __m_y, __m_w); }
  void set_xyw(const unorm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xyw, put = set_xyw)) unorm_3 xyw;
  __declspec(property(get = get_xyw, put = set_xyw)) unorm_3 rga;
  unorm_3 get_xzy() const restrict(cpu, amp) { return unorm_3(__m_x, __m_z, __m_y); }
  void set_xzy(const unorm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xzy, put = set_xzy)) unorm_3 xzy;
  __declspec(property(get = get_xzy, put = set_xzy)) unorm_3 rbg;
  unorm_3 get_xzw() const restrict(cpu, amp) { return unorm_3(__m_x, __m_z, __m_w); }
  void set_xzw(const unorm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_xzw, put = set_xzw)) unorm_3 xzw;
  __declspec(property(get = get_xzw, put = set_xzw)) unorm_3 rba;
  unorm_3 get_xwy() const restrict(cpu, amp) { return unorm_3(__m_x, __m_w, __m_y); }
  void set_xwy(const unorm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_xwy, put = set_xwy)) unorm_3 xwy;
  __declspec(property(get = get_xwy, put = set_xwy)) unorm_3 rag;
  unorm_3 get_xwz() const restrict(cpu, amp) { return unorm_3(__m_x, __m_w, __m_z); }
  void set_xwz(const unorm_3& v) restrict(cpu, amp) {
    __m_x = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_xwz, put = set_xwz)) unorm_3 xwz;
  __declspec(property(get = get_xwz, put = set_xwz)) unorm_3 rab;
  unorm_3 get_yxz() const restrict(cpu, amp) { return unorm_3(__m_y, __m_x, __m_z); }
  void set_yxz(const unorm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_yxz, put = set_yxz)) unorm_3 yxz;
  __declspec(property(get = get_yxz, put = set_yxz)) unorm_3 grb;
  unorm_3 get_yxw() const restrict(cpu, amp) { return unorm_3(__m_y, __m_x, __m_w); }
  void set_yxw(const unorm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yxw, put = set_yxw)) unorm_3 yxw;
  __declspec(property(get = get_yxw, put = set_yxw)) unorm_3 gra;
  unorm_3 get_yzx() const restrict(cpu, amp) { return unorm_3(__m_y, __m_z, __m_x); }
  void set_yzx(const unorm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_yzx, put = set_yzx)) unorm_3 yzx;
  __declspec(property(get = get_yzx, put = set_yzx)) unorm_3 gbr;
  unorm_3 get_yzw() const restrict(cpu, amp) { return unorm_3(__m_y, __m_z, __m_w); }
  void set_yzw(const unorm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_z = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_yzw, put = set_yzw)) unorm_3 yzw;
  __declspec(property(get = get_yzw, put = set_yzw)) unorm_3 gba;
  unorm_3 get_ywx() const restrict(cpu, amp) { return unorm_3(__m_y, __m_w, __m_x); }
  void set_ywx(const unorm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_ywx, put = set_ywx)) unorm_3 ywx;
  __declspec(property(get = get_ywx, put = set_ywx)) unorm_3 gar;
  unorm_3 get_ywz() const restrict(cpu, amp) { return unorm_3(__m_y, __m_w, __m_z); }
  void set_ywz(const unorm_3& v) restrict(cpu, amp) {
    __m_y = v.get_x();
    __m_w = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_ywz, put = set_ywz)) unorm_3 ywz;
  __declspec(property(get = get_ywz, put = set_ywz)) unorm_3 gab;
  unorm_3 get_zxy() const restrict(cpu, amp) { return unorm_3(__m_z, __m_x, __m_y); }
  void set_zxy(const unorm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zxy, put = set_zxy)) unorm_3 zxy;
  __declspec(property(get = get_zxy, put = set_zxy)) unorm_3 brg;
  unorm_3 get_zxw() const restrict(cpu, amp) { return unorm_3(__m_z, __m_x, __m_w); }
  void set_zxw(const unorm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_x = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zxw, put = set_zxw)) unorm_3 zxw;
  __declspec(property(get = get_zxw, put = set_zxw)) unorm_3 bra;
  unorm_3 get_zyx() const restrict(cpu, amp) { return unorm_3(__m_z, __m_y, __m_x); }
  void set_zyx(const unorm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zyx, put = set_zyx)) unorm_3 zyx;
  __declspec(property(get = get_zyx, put = set_zyx)) unorm_3 bgr;
  unorm_3 get_zyw() const restrict(cpu, amp) { return unorm_3(__m_z, __m_y, __m_w); }
  void set_zyw(const unorm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_y = v.get_y();
    __m_w = v.get_z();
  }
  __declspec(property(get = get_zyw, put = set_zyw)) unorm_3 zyw;
  __declspec(property(get = get_zyw, put = set_zyw)) unorm_3 bga;
  unorm_3 get_zwx() const restrict(cpu, amp) { return unorm_3(__m_z, __m_w, __m_x); }
  void set_zwx(const unorm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_zwx, put = set_zwx)) unorm_3 zwx;
  __declspec(property(get = get_zwx, put = set_zwx)) unorm_3 bar;
  unorm_3 get_zwy() const restrict(cpu, amp) { return unorm_3(__m_z, __m_w, __m_y); }
  void set_zwy(const unorm_3& v) restrict(cpu, amp) {
    __m_z = v.get_x();
    __m_w = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_zwy, put = set_zwy)) unorm_3 zwy;
  __declspec(property(get = get_zwy, put = set_zwy)) unorm_3 bag;
  unorm_3 get_wxy() const restrict(cpu, amp) { return unorm_3(__m_w, __m_x, __m_y); }
  void set_wxy(const unorm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wxy, put = set_wxy)) unorm_3 wxy;
  __declspec(property(get = get_wxy, put = set_wxy)) unorm_3 arg;
  unorm_3 get_wxz() const restrict(cpu, amp) { return unorm_3(__m_w, __m_x, __m_z); }
  void set_wxz(const unorm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_x = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wxz, put = set_wxz)) unorm_3 wxz;
  __declspec(property(get = get_wxz, put = set_wxz)) unorm_3 arb;
  unorm_3 get_wyx() const restrict(cpu, amp) { return unorm_3(__m_w, __m_y, __m_x); }
  void set_wyx(const unorm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wyx, put = set_wyx)) unorm_3 wyx;
  __declspec(property(get = get_wyx, put = set_wyx)) unorm_3 agr;
  unorm_3 get_wyz() const restrict(cpu, amp) { return unorm_3(__m_w, __m_y, __m_z); }
  void set_wyz(const unorm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_y = v.get_y();
    __m_z = v.get_z();
  }
  __declspec(property(get = get_wyz, put = set_wyz)) unorm_3 wyz;
  __declspec(property(get = get_wyz, put = set_wyz)) unorm_3 agb;
  unorm_3 get_wzx() const restrict(cpu, amp) { return unorm_3(__m_w, __m_z, __m_x); }
  void set_wzx(const unorm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_x = v.get_z();
  }
  __declspec(property(get = get_wzx, put = set_wzx)) unorm_3 wzx;
  __declspec(property(get = get_wzx, put = set_wzx)) unorm_3 abr;
  unorm_3 get_wzy() const restrict(cpu, amp) { return unorm_3(__m_w, __m_z, __m_y); }
  void set_wzy(const unorm_3& v) restrict(cpu, amp) {
    __m_w = v.get_x();
    __m_z = v.get_y();
    __m_y = v.get_z();
  }
  __declspec(property(get = get_wzy, put = set_wzy)) unorm_3 wzy;
  __declspec(property(get = get_wzy, put = set_wzy)) unorm_3 abg;
  unorm_4 get_xyzw() const restrict(cpu, amp) { return unorm_4(__m_x, __m_y, __m_z, __m_w); }
  void set_xyzw(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xyzw, put = set_xyzw)) unorm_4 xyzw;
  __declspec(property(get = get_xyzw, put = set_xyzw)) unorm_4 rgba;
  unorm_4 get_xywz() const restrict(cpu, amp) { return unorm_4(__m_x, __m_y, __m_w, __m_z); }
  void set_xywz(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_x = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xywz, put = set_xywz)) unorm_4 xywz;
  __declspec(property(get = get_xywz, put = set_xywz)) unorm_4 rgab;
  unorm_4 get_xzyw() const restrict(cpu, amp) { return unorm_4(__m_x, __m_z, __m_y, __m_w); }
  void set_xzyw(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_xzyw, put = set_xzyw)) unorm_4 xzyw;
  __declspec(property(get = get_xzyw, put = set_xzyw)) unorm_4 rbga;
  unorm_4 get_xzwy() const restrict(cpu, amp) { return unorm_4(__m_x, __m_z, __m_w, __m_y); }
  void set_xzwy(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_x = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xzwy, put = set_xzwy)) unorm_4 xzwy;
  __declspec(property(get = get_xzwy, put = set_xzwy)) unorm_4 rbag;
  unorm_4 get_xwyz() const restrict(cpu, amp) { return unorm_4(__m_x, __m_w, __m_y, __m_z); }
  void set_xwyz(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_xwyz, put = set_xwyz)) unorm_4 xwyz;
  __declspec(property(get = get_xwyz, put = set_xwyz)) unorm_4 ragb;
  unorm_4 get_xwzy() const restrict(cpu, amp) { return unorm_4(__m_x, __m_w, __m_z, __m_y); }
  void set_xwzy(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_x = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_xwzy, put = set_xwzy)) unorm_4 xwzy;
  __declspec(property(get = get_xwzy, put = set_xwzy)) unorm_4 rabg;
  unorm_4 get_yxzw() const restrict(cpu, amp) { return unorm_4(__m_y, __m_x, __m_z, __m_w); }
  void set_yxzw(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yxzw, put = set_yxzw)) unorm_4 yxzw;
  __declspec(property(get = get_yxzw, put = set_yxzw)) unorm_4 grba;
  unorm_4 get_yxwz() const restrict(cpu, amp) { return unorm_4(__m_y, __m_x, __m_w, __m_z); }
  void set_yxwz(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_y = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_yxwz, put = set_yxwz)) unorm_4 yxwz;
  __declspec(property(get = get_yxwz, put = set_yxwz)) unorm_4 grab;
  unorm_4 get_yzxw() const restrict(cpu, amp) { return unorm_4(__m_y, __m_z, __m_x, __m_w); }
  void set_yzxw(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_yzxw, put = set_yzxw)) unorm_4 yzxw;
  __declspec(property(get = get_yzxw, put = set_yzxw)) unorm_4 gbra;
  unorm_4 get_yzwx() const restrict(cpu, amp) { return unorm_4(__m_y, __m_z, __m_w, __m_x); }
  void set_yzwx(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_y = t.get_x();
    __m_z = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_yzwx, put = set_yzwx)) unorm_4 yzwx;
  __declspec(property(get = get_yzwx, put = set_yzwx)) unorm_4 gbar;
  unorm_4 get_ywxz() const restrict(cpu, amp) { return unorm_4(__m_y, __m_w, __m_x, __m_z); }
  void set_ywxz(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_ywxz, put = set_ywxz)) unorm_4 ywxz;
  __declspec(property(get = get_ywxz, put = set_ywxz)) unorm_4 garb;
  unorm_4 get_ywzx() const restrict(cpu, amp) { return unorm_4(__m_y, __m_w, __m_z, __m_x); }
  void set_ywzx(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_y = t.get_x();
    __m_w = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_ywzx, put = set_ywzx)) unorm_4 ywzx;
  __declspec(property(get = get_ywzx, put = set_ywzx)) unorm_4 gabr;
  unorm_4 get_zxyw() const restrict(cpu, amp) { return unorm_4(__m_z, __m_x, __m_y, __m_w); }
  void set_zxyw(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zxyw, put = set_zxyw)) unorm_4 zxyw;
  __declspec(property(get = get_zxyw, put = set_zxyw)) unorm_4 brga;
  unorm_4 get_zxwy() const restrict(cpu, amp) { return unorm_4(__m_z, __m_x, __m_w, __m_y); }
  void set_zxwy(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_z = t.get_x();
    __m_x = t.get_y();
    __m_w = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zxwy, put = set_zxwy)) unorm_4 zxwy;
  __declspec(property(get = get_zxwy, put = set_zxwy)) unorm_4 brag;
  unorm_4 get_zyxw() const restrict(cpu, amp) { return unorm_4(__m_z, __m_y, __m_x, __m_w); }
  void set_zyxw(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_w = t.get_w();
  }
  __declspec(property(get = get_zyxw, put = set_zyxw)) unorm_4 zyxw;
  __declspec(property(get = get_zyxw, put = set_zyxw)) unorm_4 bgra;
  unorm_4 get_zywx() const restrict(cpu, amp) { return unorm_4(__m_z, __m_y, __m_w, __m_x); }
  void set_zywx(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_z = t.get_x();
    __m_y = t.get_y();
    __m_w = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zywx, put = set_zywx)) unorm_4 zywx;
  __declspec(property(get = get_zywx, put = set_zywx)) unorm_4 bgar;
  unorm_4 get_zwxy() const restrict(cpu, amp) { return unorm_4(__m_z, __m_w, __m_x, __m_y); }
  void set_zwxy(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_zwxy, put = set_zwxy)) unorm_4 zwxy;
  __declspec(property(get = get_zwxy, put = set_zwxy)) unorm_4 barg;
  unorm_4 get_zwyx() const restrict(cpu, amp) { return unorm_4(__m_z, __m_w, __m_y, __m_x); }
  void set_zwyx(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_z = t.get_x();
    __m_w = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_zwyx, put = set_zwyx)) unorm_4 zwyx;
  __declspec(property(get = get_zwyx, put = set_zwyx)) unorm_4 bagr;
  unorm_4 get_wxyz() const restrict(cpu, amp) { return unorm_4(__m_w, __m_x, __m_y, __m_z); }
  void set_wxyz(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_y = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wxyz, put = set_wxyz)) unorm_4 wxyz;
  __declspec(property(get = get_wxyz, put = set_wxyz)) unorm_4 argb;
  unorm_4 get_wxzy() const restrict(cpu, amp) { return unorm_4(__m_w, __m_x, __m_z, __m_y); }
  void set_wxzy(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_w = t.get_x();
    __m_x = t.get_y();
    __m_z = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wxzy, put = set_wxzy)) unorm_4 wxzy;
  __declspec(property(get = get_wxzy, put = set_wxzy)) unorm_4 arbg;
  unorm_4 get_wyxz() const restrict(cpu, amp) { return unorm_4(__m_w, __m_y, __m_x, __m_z); }
  void set_wyxz(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_x = t.get_z();
    __m_z = t.get_w();
  }
  __declspec(property(get = get_wyxz, put = set_wyxz)) unorm_4 wyxz;
  __declspec(property(get = get_wyxz, put = set_wyxz)) unorm_4 agrb;
  unorm_4 get_wyzx() const restrict(cpu, amp) { return unorm_4(__m_w, __m_y, __m_z, __m_x); }
  void set_wyzx(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_w = t.get_x();
    __m_y = t.get_y();
    __m_z = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wyzx, put = set_wyzx)) unorm_4 wyzx;
  __declspec(property(get = get_wyzx, put = set_wyzx)) unorm_4 agbr;
  unorm_4 get_wzxy() const restrict(cpu, amp) { return unorm_4(__m_w, __m_z, __m_x, __m_y); }
  void set_wzxy(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_x = t.get_z();
    __m_y = t.get_w();
  }
  __declspec(property(get = get_wzxy, put = set_wzxy)) unorm_4 wzxy;
  __declspec(property(get = get_wzxy, put = set_wzxy)) unorm_4 abrg;
  unorm_4 get_wzyx() const restrict(cpu, amp) { return unorm_4(__m_w, __m_z, __m_y, __m_x); }
  void set_wzyx(const unorm_4& v) restrict(cpu, amp) {
    const unorm_4 t = v;
    __m_w = t.get_x();
    __m_z = t.get_y();
    __m_y = t.get_z();
    __m_x = t.get_w();
  }
  __declspec(property(get = get_wzyx, put = set_wzyx)) unorm_4 wzyx;
  __declspec(property(get = get_wzyx, put = set_wzyx)) unorm_4 abgr;

  unorm_4& operator+=(const unorm_4& o) restrict(cpu, amp) {
    __m_x += o.__m_x;
    __m_y += o.__m_y;
    __m_z += o.__m_z;
    __m_w += o.__m_w;
    return *this;
  }
  friend unorm_4 operator+(unorm_4 a, const unorm_4& b) restrict(cpu, amp) { return a += b; }
  unorm_4& operator-=(const unorm_4& o) restrict(cpu, amp) {
    __m_x -= o.__m_x;
    __m_y -= o.__m_y;
    __m_z -= o.__m_z;
    __m_w -= o.__m_w;
    return *this;
  }
  friend unorm_4 operator-(unorm_4 a, const unorm_4& b) restrict(cpu, amp) { return a -= b; }
  unorm_4& operator*=(const unorm_4& o) restrict(cpu, amp) {
    __m_x *= o.__m_x;
    __m_y *= o.__m_y;
    __m_z *= o.__m_z;
    __m_w *= o.__m_w;
    return *this;
  }
  friend unorm_4 operator*(unorm_4 a, const unorm_4& b) restrict(cpu, amp) { return a *= b; }
  unorm_4& operator/=(const unorm_4& o) restrict(cpu, amp) {
    __m_x /= o.__m_x;
    __m_y /= o.__m_y;
    __m_z /= o.__m_z;
    __m_w /= o.__m_w;
    return *this;
  }
  friend unorm_4 operator/(unorm_4 a, const unorm_4& b) restrict(cpu, amp) { return a /= b; }
  unorm_4& operator++() restrict(cpu, amp) {
    ++__m_x;
    ++__m_y;
    ++__m_z;
    ++__m_w;
    return *this;
  }
  unorm_4 operator++(int) restrict(cpu, amp) {
    unorm_4 r = *this;
    ++*this;
    return r;
  }
  unorm_4& operator--() restrict(cpu, amp) {
    --__m_x;
    --__m_y;
    --__m_z;
    --__m_w;
    return *this;
  }
  unorm_4 operator--(int) restrict(cpu, amp) {
    unorm_4 r = *this;
    --*this;
    return r;
  }
  friend bool operator==(const unorm_4& a, const unorm_4& b) restrict(cpu, amp) {
    return a.__m_x == b.__m_x && a.__m_y == b.__m_y && a.__m_z == b.__m_z && a.__m_w == b.__m_w;
  }
  friend bool operator!=(const unorm_4& a, const unorm_4& b) restrict(cpu, amp) { return ! (a == b); }
};

inline uint_2::uint_2(const int_2& o) restrict(cpu, amp) :
    uint_2(static_cast<unsigned int>(static_cast<int>(o.get_x())), static_cast<unsigned int>(static_cast<int>(o.get_y()))) {}
inline uint_2::uint_2(const float_2& o) restrict(cpu, amp) :
    uint_2(static_cast<unsigned int>(static_cast<float>(o.get_x())), static_cast<unsigned int>(static_cast<float>(o.get_y()))) {}
inline uint_2::uint_2(const double_2& o) restrict(cpu, amp) :
    uint_2(static_cast<unsigned int>(static_cast<double>(o.get_x())), static_cast<unsigned int>(static_cast<double>(o.get_y()))) {}
inline uint_2::uint_2(const norm_2& o) restrict(cpu, amp) :
    uint_2(static_cast<unsigned int>(static_cast<float>(o.get_x())), static_cast<unsigned int>(static_cast<float>(o.get_y()))) {}
inline uint_2::uint_2(const unorm_2& o) restrict(cpu, amp) :
    uint_2(static_cast<unsigned int>(static_cast<float>(o.get_x())), static_cast<unsigned int>(static_cast<float>(o.get_y()))) {}
inline uint_3::uint_3(const int_3& o) restrict(cpu, amp) :
    uint_3(
        static_cast<unsigned int>(static_cast<int>(o.get_x())),
        static_cast<unsigned int>(static_cast<int>(o.get_y())),
        static_cast<unsigned int>(static_cast<int>(o.get_z()))) {}
inline uint_3::uint_3(const float_3& o) restrict(cpu, amp) :
    uint_3(
        static_cast<unsigned int>(static_cast<float>(o.get_x())),
        static_cast<unsigned int>(static_cast<float>(o.get_y())),
        static_cast<unsigned int>(static_cast<float>(o.get_z()))) {}
inline uint_3::uint_3(const double_3& o) restrict(cpu, amp) :
    uint_3(
        static_cast<unsigned int>(static_cast<double>(o.get_x())),
        static_cast<unsigned int>(static_cast<double>(o.get_y())),
        static_cast<unsigned int>(static_cast<double>(o.get_z()))) {}
inline uint_3::uint_3(const norm_3& o) restrict(cpu, amp) :
    uint_3(
        static_cast<unsigned int>(static_cast<float>(o.get_x())),
        static_cast<unsigned int>(static_cast<float>(o.get_y())),
        static_cast<unsigned int>(static_cast<float>(o.get_z()))) {}
inline uint_3::uint_3(const unorm_3& o) restrict(cpu, amp) :
    uint_3(
        static_cast<unsigned int>(static_cast<float>(o.get_x())),
        static_cast<unsigned int>(static_cast<float>(o.get_y())),
        static_cast<unsigned int>(static_cast<float>(o.get_z()))) {}
inline uint_4::uint_4(const int_4& o) restrict(cpu, amp) :
    uint_4(
        static_cast<unsigned int>(static_cast<int>(o.get_x())),
        static_cast<unsigned int>(static_cast<int>(o.get_y())),
        static_cast<unsigned int>(static_cast<int>(o.get_z())),
        static_cast<unsigned int>(static_cast<int>(o.get_w()))) {}
inline uint_4::uint_4(const float_4& o) restrict(cpu, amp) :
    uint_4(
        static_cast<unsigned int>(static_cast<float>(o.get_x())),
        static_cast<unsigned int>(static_cast<float>(o.get_y())),
        static_cast<unsigned int>(static_cast<float>(o.get_z())),
        static_cast<unsigned int>(static_cast<float>(o.get_w()))) {}
inline uint_4::uint_4(const double_4& o) restrict(cpu, amp) :
    uint_4(
        static_cast<unsigned int>(static_cast<double>(o.get_x())),
        static_cast<unsigned int>(static_cast<double>(o.get_y())),
        static_cast<unsigned int>(static_cast<double>(o.get_z())),
        static_cast<unsigned int>(static_cast<double>(o.get_w()))) {}
inline uint_4::uint_4(const norm_4& o) restrict(cpu, amp) :
    uint_4(
        static_cast<unsigned int>(static_cast<float>(o.get_x())),
        static_cast<unsigned int>(static_cast<float>(o.get_y())),
        static_cast<unsigned int>(static_cast<float>(o.get_z())),
        static_cast<unsigned int>(static_cast<float>(o.get_w()))) {}
inline uint_4::uint_4(const unorm_4& o) restrict(cpu, amp) :
    uint_4(
        static_cast<unsigned int>(static_cast<float>(o.get_x())),
        static_cast<unsigned int>(static_cast<float>(o.get_y())),
        static_cast<unsigned int>(static_cast<float>(o.get_z())),
        static_cast<unsigned int>(static_cast<float>(o.get_w()))) {}
inline int_2::int_2(const uint_2& o) restrict(cpu, amp) :
    int_2(static_cast<int>(static_cast<unsigned int>(o.get_x())), static_cast<int>(static_cast<unsigned int>(o.get_y()))) {}
inline int_2::int_2(const float_2& o) restrict(cpu, amp) : int_2(static_cast<int>(static_cast<float>(o.get_x())), static_cast<int>(static_cast<float>(o.get_y()))) {}
inline int_2::int_2(const double_2& o) restrict(cpu, amp) :
    int_2(static_cast<int>(static_cast<double>(o.get_x())), static_cast<int>(static_cast<double>(o.get_y()))) {}
inline int_2::int_2(const norm_2& o) restrict(cpu, amp) : int_2(static_cast<int>(static_cast<float>(o.get_x())), static_cast<int>(static_cast<float>(o.get_y()))) {}
inline int_2::int_2(const unorm_2& o) restrict(cpu, amp) : int_2(static_cast<int>(static_cast<float>(o.get_x())), static_cast<int>(static_cast<float>(o.get_y()))) {}
inline int_3::int_3(const uint_3& o) restrict(cpu, amp) :
    int_3(
        static_cast<int>(static_cast<unsigned int>(o.get_x())),
        static_cast<int>(static_cast<unsigned int>(o.get_y())),
        static_cast<int>(static_cast<unsigned int>(o.get_z()))) {}
inline int_3::int_3(const float_3& o) restrict(cpu, amp) :
    int_3(static_cast<int>(static_cast<float>(o.get_x())), static_cast<int>(static_cast<float>(o.get_y())), static_cast<int>(static_cast<float>(o.get_z()))) {}
inline int_3::int_3(const double_3& o) restrict(cpu, amp) :
    int_3(static_cast<int>(static_cast<double>(o.get_x())), static_cast<int>(static_cast<double>(o.get_y())), static_cast<int>(static_cast<double>(o.get_z()))) {}
inline int_3::int_3(const norm_3& o) restrict(cpu, amp) :
    int_3(static_cast<int>(static_cast<float>(o.get_x())), static_cast<int>(static_cast<float>(o.get_y())), static_cast<int>(static_cast<float>(o.get_z()))) {}
inline int_3::int_3(const unorm_3& o) restrict(cpu, amp) :
    int_3(static_cast<int>(static_cast<float>(o.get_x())), static_cast<int>(static_cast<float>(o.get_y())), static_cast<int>(static_cast<float>(o.get_z()))) {}
inline int_4::int_4(const uint_4& o) restrict(cpu, amp) :
    int_4(
        static_cast<int>(static_cast<unsigned int>(o.get_x())),
        static_cast<int>(static_cast<unsigned int>(o.get_y())),
        static_cast<int>(static_cast<unsigned int>(o.get_z())),
        static_cast<int>(static_cast<unsigned int>(o.get_w()))) {}
inline int_4::int_4(const float_4& o) restrict(cpu, amp) :
    int_4(
        static_cast<int>(static_cast<float>(o.get_x())),
        static_cast<int>(static_cast<float>(o.get_y())),
        static_cast<int>(static_cast<float>(o.get_z())),
        static_cast<int>(static_cast<float>(o.get_w()))) {}
inline int_4::int_4(const double_4& o) restrict(cpu, amp) :
    int_4(
        static_cast<int>(static_cast<double>(o.get_x())),
        static_cast<int>(static_cast<double>(o.get_y())),
        static_cast<int>(static_cast<double>(o.get_z())),
        static_cast<int>(static_cast<double>(o.get_w()))) {}
inline int_4::int_4(const norm_4& o) restrict(cpu, amp) :
    int_4(
        static_cast<int>(static_cast<float>(o.get_x())),
        static_cast<int>(static_cast<float>(o.get_y())),
        static_cast<int>(static_cast<float>(o.get_z())),
        static_cast<int>(static_cast<float>(o.get_w()))) {}
inline int_4::int_4(const unorm_4& o) restrict(cpu, amp) :
    int_4(
        static_cast<int>(static_cast<float>(o.get_x())),
        static_cast<int>(static_cast<float>(o.get_y())),
        static_cast<int>(static_cast<float>(o.get_z())),
        static_cast<int>(static_cast<float>(o.get_w()))) {}
inline float_2::float_2(const uint_2& o) restrict(cpu, amp) :
    float_2(static_cast<float>(static_cast<unsigned int>(o.get_x())), static_cast<float>(static_cast<unsigned int>(o.get_y()))) {}
inline float_2::float_2(const int_2& o) restrict(cpu, amp) :
    float_2(static_cast<float>(static_cast<int>(o.get_x())), static_cast<float>(static_cast<int>(o.get_y()))) {}
inline float_2::float_2(const double_2& o) restrict(cpu, amp) :
    float_2(static_cast<float>(static_cast<double>(o.get_x())), static_cast<float>(static_cast<double>(o.get_y()))) {}
inline float_2::float_2(const norm_2& o) restrict(cpu, amp) :
    float_2(static_cast<float>(static_cast<float>(o.get_x())), static_cast<float>(static_cast<float>(o.get_y()))) {}
inline float_2::float_2(const unorm_2& o) restrict(cpu, amp) :
    float_2(static_cast<float>(static_cast<float>(o.get_x())), static_cast<float>(static_cast<float>(o.get_y()))) {}
inline float_3::float_3(const uint_3& o) restrict(cpu, amp) :
    float_3(
        static_cast<float>(static_cast<unsigned int>(o.get_x())),
        static_cast<float>(static_cast<unsigned int>(o.get_y())),
        static_cast<float>(static_cast<unsigned int>(o.get_z()))) {}
inline float_3::float_3(const int_3& o) restrict(cpu, amp) :
    float_3(static_cast<float>(static_cast<int>(o.get_x())), static_cast<float>(static_cast<int>(o.get_y())), static_cast<float>(static_cast<int>(o.get_z()))) {}
inline float_3::float_3(const double_3& o) restrict(cpu, amp) :
    float_3(
        static_cast<float>(static_cast<double>(o.get_x())), static_cast<float>(static_cast<double>(o.get_y())), static_cast<float>(static_cast<double>(o.get_z()))) {}
inline float_3::float_3(const norm_3& o) restrict(cpu, amp) :
    float_3(static_cast<float>(static_cast<float>(o.get_x())), static_cast<float>(static_cast<float>(o.get_y())), static_cast<float>(static_cast<float>(o.get_z()))) {
}
inline float_3::float_3(const unorm_3& o) restrict(cpu, amp) :
    float_3(static_cast<float>(static_cast<float>(o.get_x())), static_cast<float>(static_cast<float>(o.get_y())), static_cast<float>(static_cast<float>(o.get_z()))) {
}
inline float_4::float_4(const uint_4& o) restrict(cpu, amp) :
    float_4(
        static_cast<float>(static_cast<unsigned int>(o.get_x())),
        static_cast<float>(static_cast<unsigned int>(o.get_y())),
        static_cast<float>(static_cast<unsigned int>(o.get_z())),
        static_cast<float>(static_cast<unsigned int>(o.get_w()))) {}
inline float_4::float_4(const int_4& o) restrict(cpu, amp) :
    float_4(
        static_cast<float>(static_cast<int>(o.get_x())),
        static_cast<float>(static_cast<int>(o.get_y())),
        static_cast<float>(static_cast<int>(o.get_z())),
        static_cast<float>(static_cast<int>(o.get_w()))) {}
inline float_4::float_4(const double_4& o) restrict(cpu, amp) :
    float_4(
        static_cast<float>(static_cast<double>(o.get_x())),
        static_cast<float>(static_cast<double>(o.get_y())),
        static_cast<float>(static_cast<double>(o.get_z())),
        static_cast<float>(static_cast<double>(o.get_w()))) {}
inline float_4::float_4(const norm_4& o) restrict(cpu, amp) :
    float_4(
        static_cast<float>(static_cast<float>(o.get_x())),
        static_cast<float>(static_cast<float>(o.get_y())),
        static_cast<float>(static_cast<float>(o.get_z())),
        static_cast<float>(static_cast<float>(o.get_w()))) {}
inline float_4::float_4(const unorm_4& o) restrict(cpu, amp) :
    float_4(
        static_cast<float>(static_cast<float>(o.get_x())),
        static_cast<float>(static_cast<float>(o.get_y())),
        static_cast<float>(static_cast<float>(o.get_z())),
        static_cast<float>(static_cast<float>(o.get_w()))) {}
inline double_2::double_2(const uint_2& o) restrict(cpu, amp) :
    double_2(static_cast<double>(static_cast<unsigned int>(o.get_x())), static_cast<double>(static_cast<unsigned int>(o.get_y()))) {}
inline double_2::double_2(const int_2& o) restrict(cpu, amp) :
    double_2(static_cast<double>(static_cast<int>(o.get_x())), static_cast<double>(static_cast<int>(o.get_y()))) {}
inline double_2::double_2(const float_2& o) restrict(cpu, amp) :
    double_2(static_cast<double>(static_cast<float>(o.get_x())), static_cast<double>(static_cast<float>(o.get_y()))) {}
inline double_2::double_2(const norm_2& o) restrict(cpu, amp) :
    double_2(static_cast<double>(static_cast<float>(o.get_x())), static_cast<double>(static_cast<float>(o.get_y()))) {}
inline double_2::double_2(const unorm_2& o) restrict(cpu, amp) :
    double_2(static_cast<double>(static_cast<float>(o.get_x())), static_cast<double>(static_cast<float>(o.get_y()))) {}
inline double_3::double_3(const uint_3& o) restrict(cpu, amp) :
    double_3(
        static_cast<double>(static_cast<unsigned int>(o.get_x())),
        static_cast<double>(static_cast<unsigned int>(o.get_y())),
        static_cast<double>(static_cast<unsigned int>(o.get_z()))) {}
inline double_3::double_3(const int_3& o) restrict(cpu, amp) :
    double_3(static_cast<double>(static_cast<int>(o.get_x())), static_cast<double>(static_cast<int>(o.get_y())), static_cast<double>(static_cast<int>(o.get_z()))) {}
inline double_3::double_3(const float_3& o) restrict(cpu, amp) :
    double_3(
        static_cast<double>(static_cast<float>(o.get_x())), static_cast<double>(static_cast<float>(o.get_y())), static_cast<double>(static_cast<float>(o.get_z()))) {}
inline double_3::double_3(const norm_3& o) restrict(cpu, amp) :
    double_3(
        static_cast<double>(static_cast<float>(o.get_x())), static_cast<double>(static_cast<float>(o.get_y())), static_cast<double>(static_cast<float>(o.get_z()))) {}
inline double_3::double_3(const unorm_3& o) restrict(cpu, amp) :
    double_3(
        static_cast<double>(static_cast<float>(o.get_x())), static_cast<double>(static_cast<float>(o.get_y())), static_cast<double>(static_cast<float>(o.get_z()))) {}
inline double_4::double_4(const uint_4& o) restrict(cpu, amp) :
    double_4(
        static_cast<double>(static_cast<unsigned int>(o.get_x())),
        static_cast<double>(static_cast<unsigned int>(o.get_y())),
        static_cast<double>(static_cast<unsigned int>(o.get_z())),
        static_cast<double>(static_cast<unsigned int>(o.get_w()))) {}
inline double_4::double_4(const int_4& o) restrict(cpu, amp) :
    double_4(
        static_cast<double>(static_cast<int>(o.get_x())),
        static_cast<double>(static_cast<int>(o.get_y())),
        static_cast<double>(static_cast<int>(o.get_z())),
        static_cast<double>(static_cast<int>(o.get_w()))) {}
inline double_4::double_4(const float_4& o) restrict(cpu, amp) :
    double_4(
        static_cast<double>(static_cast<float>(o.get_x())),
        static_cast<double>(static_cast<float>(o.get_y())),
        static_cast<double>(static_cast<float>(o.get_z())),
        static_cast<double>(static_cast<float>(o.get_w()))) {}
inline double_4::double_4(const norm_4& o) restrict(cpu, amp) :
    double_4(
        static_cast<double>(static_cast<float>(o.get_x())),
        static_cast<double>(static_cast<float>(o.get_y())),
        static_cast<double>(static_cast<float>(o.get_z())),
        static_cast<double>(static_cast<float>(o.get_w()))) {}
inline double_4::double_4(const unorm_4& o) restrict(cpu, amp) :
    double_4(
        static_cast<double>(static_cast<float>(o.get_x())),
        static_cast<double>(static_cast<float>(o.get_y())),
        static_cast<double>(static_cast<float>(o.get_z())),
        static_cast<double>(static_cast<float>(o.get_w()))) {}
inline norm_2::norm_2(const uint_2& o) restrict(cpu, amp) :
    norm_2(static_cast<norm>(static_cast<unsigned int>(o.get_x())), static_cast<norm>(static_cast<unsigned int>(o.get_y()))) {}
inline norm_2::norm_2(const int_2& o) restrict(cpu, amp) : norm_2(static_cast<norm>(static_cast<int>(o.get_x())), static_cast<norm>(static_cast<int>(o.get_y()))) {}
inline norm_2::norm_2(const float_2& o) restrict(cpu, amp) :
    norm_2(static_cast<norm>(static_cast<float>(o.get_x())), static_cast<norm>(static_cast<float>(o.get_y()))) {}
inline norm_2::norm_2(const double_2& o) restrict(cpu, amp) :
    norm_2(static_cast<norm>(static_cast<double>(o.get_x())), static_cast<norm>(static_cast<double>(o.get_y()))) {}
inline norm_2::norm_2(const unorm_2& o) restrict(cpu, amp) :
    norm_2(static_cast<norm>(static_cast<float>(o.get_x())), static_cast<norm>(static_cast<float>(o.get_y()))) {}
inline norm_3::norm_3(const uint_3& o) restrict(cpu, amp) :
    norm_3(
        static_cast<norm>(static_cast<unsigned int>(o.get_x())),
        static_cast<norm>(static_cast<unsigned int>(o.get_y())),
        static_cast<norm>(static_cast<unsigned int>(o.get_z()))) {}
inline norm_3::norm_3(const int_3& o) restrict(cpu, amp) :
    norm_3(static_cast<norm>(static_cast<int>(o.get_x())), static_cast<norm>(static_cast<int>(o.get_y())), static_cast<norm>(static_cast<int>(o.get_z()))) {}
inline norm_3::norm_3(const float_3& o) restrict(cpu, amp) :
    norm_3(static_cast<norm>(static_cast<float>(o.get_x())), static_cast<norm>(static_cast<float>(o.get_y())), static_cast<norm>(static_cast<float>(o.get_z()))) {}
inline norm_3::norm_3(const double_3& o) restrict(cpu, amp) :
    norm_3(static_cast<norm>(static_cast<double>(o.get_x())), static_cast<norm>(static_cast<double>(o.get_y())), static_cast<norm>(static_cast<double>(o.get_z()))) {}
inline norm_3::norm_3(const unorm_3& o) restrict(cpu, amp) :
    norm_3(static_cast<norm>(static_cast<float>(o.get_x())), static_cast<norm>(static_cast<float>(o.get_y())), static_cast<norm>(static_cast<float>(o.get_z()))) {}
inline norm_4::norm_4(const uint_4& o) restrict(cpu, amp) :
    norm_4(
        static_cast<norm>(static_cast<unsigned int>(o.get_x())),
        static_cast<norm>(static_cast<unsigned int>(o.get_y())),
        static_cast<norm>(static_cast<unsigned int>(o.get_z())),
        static_cast<norm>(static_cast<unsigned int>(o.get_w()))) {}
inline norm_4::norm_4(const int_4& o) restrict(cpu, amp) :
    norm_4(
        static_cast<norm>(static_cast<int>(o.get_x())),
        static_cast<norm>(static_cast<int>(o.get_y())),
        static_cast<norm>(static_cast<int>(o.get_z())),
        static_cast<norm>(static_cast<int>(o.get_w()))) {}
inline norm_4::norm_4(const float_4& o) restrict(cpu, amp) :
    norm_4(
        static_cast<norm>(static_cast<float>(o.get_x())),
        static_cast<norm>(static_cast<float>(o.get_y())),
        static_cast<norm>(static_cast<float>(o.get_z())),
        static_cast<norm>(static_cast<float>(o.get_w()))) {}
inline norm_4::norm_4(const double_4& o) restrict(cpu, amp) :
    norm_4(
        static_cast<norm>(static_cast<double>(o.get_x())),
        static_cast<norm>(static_cast<double>(o.get_y())),
        static_cast<norm>(static_cast<double>(o.get_z())),
        static_cast<norm>(static_cast<double>(o.get_w()))) {}
inline norm_4::norm_4(const unorm_4& o) restrict(cpu, amp) :
    norm_4(
        static_cast<norm>(static_cast<float>(o.get_x())),
        static_cast<norm>(static_cast<float>(o.get_y())),
        static_cast<norm>(static_cast<float>(o.get_z())),
        static_cast<norm>(static_cast<float>(o.get_w()))) {}
inline unorm_2::unorm_2(const uint_2& o) restrict(cpu, amp) :
    unorm_2(static_cast<unorm>(static_cast<unsigned int>(o.get_x())), static_cast<unorm>(static_cast<unsigned int>(o.get_y()))) {}
inline unorm_2::unorm_2(const int_2& o) restrict(cpu, amp) :
    unorm_2(static_cast<unorm>(static_cast<int>(o.get_x())), static_cast<unorm>(static_cast<int>(o.get_y()))) {}
inline unorm_2::unorm_2(const float_2& o) restrict(cpu, amp) :
    unorm_2(static_cast<unorm>(static_cast<float>(o.get_x())), static_cast<unorm>(static_cast<float>(o.get_y()))) {}
inline unorm_2::unorm_2(const double_2& o) restrict(cpu, amp) :
    unorm_2(static_cast<unorm>(static_cast<double>(o.get_x())), static_cast<unorm>(static_cast<double>(o.get_y()))) {}
inline unorm_2::unorm_2(const norm_2& o) restrict(cpu, amp) :
    unorm_2(static_cast<unorm>(static_cast<float>(o.get_x())), static_cast<unorm>(static_cast<float>(o.get_y()))) {}
inline unorm_3::unorm_3(const uint_3& o) restrict(cpu, amp) :
    unorm_3(
        static_cast<unorm>(static_cast<unsigned int>(o.get_x())),
        static_cast<unorm>(static_cast<unsigned int>(o.get_y())),
        static_cast<unorm>(static_cast<unsigned int>(o.get_z()))) {}
inline unorm_3::unorm_3(const int_3& o) restrict(cpu, amp) :
    unorm_3(static_cast<unorm>(static_cast<int>(o.get_x())), static_cast<unorm>(static_cast<int>(o.get_y())), static_cast<unorm>(static_cast<int>(o.get_z()))) {}
inline unorm_3::unorm_3(const float_3& o) restrict(cpu, amp) :
    unorm_3(static_cast<unorm>(static_cast<float>(o.get_x())), static_cast<unorm>(static_cast<float>(o.get_y())), static_cast<unorm>(static_cast<float>(o.get_z()))) {
}
inline unorm_3::unorm_3(const double_3& o) restrict(cpu, amp) :
    unorm_3(
        static_cast<unorm>(static_cast<double>(o.get_x())), static_cast<unorm>(static_cast<double>(o.get_y())), static_cast<unorm>(static_cast<double>(o.get_z()))) {}
inline unorm_3::unorm_3(const norm_3& o) restrict(cpu, amp) :
    unorm_3(static_cast<unorm>(static_cast<float>(o.get_x())), static_cast<unorm>(static_cast<float>(o.get_y())), static_cast<unorm>(static_cast<float>(o.get_z()))) {
}
inline unorm_4::unorm_4(const uint_4& o) restrict(cpu, amp) :
    unorm_4(
        static_cast<unorm>(static_cast<unsigned int>(o.get_x())),
        static_cast<unorm>(static_cast<unsigned int>(o.get_y())),
        static_cast<unorm>(static_cast<unsigned int>(o.get_z())),
        static_cast<unorm>(static_cast<unsigned int>(o.get_w()))) {}
inline unorm_4::unorm_4(const int_4& o) restrict(cpu, amp) :
    unorm_4(
        static_cast<unorm>(static_cast<int>(o.get_x())),
        static_cast<unorm>(static_cast<int>(o.get_y())),
        static_cast<unorm>(static_cast<int>(o.get_z())),
        static_cast<unorm>(static_cast<int>(o.get_w()))) {}
inline unorm_4::unorm_4(const float_4& o) restrict(cpu, amp) :
    unorm_4(
        static_cast<unorm>(static_cast<float>(o.get_x())),
        static_cast<unorm>(static_cast<float>(o.get_y())),
        static_cast<unorm>(static_cast<float>(o.get_z())),
        static_cast<unorm>(static_cast<float>(o.get_w()))) {}
inline unorm_4::unorm_4(const double_4& o) restrict(cpu, amp) :
    unorm_4(
        static_cast<unorm>(static_cast<double>(o.get_x())),
        static_cast<unorm>(static_cast<double>(o.get_y())),
        static_cast<unorm>(static_cast<double>(o.get_z())),
        static_cast<unorm>(static_cast<double>(o.get_w()))) {}
inline unorm_4::unorm_4(const norm_4& o) restrict(cpu, amp) :
    unorm_4(
        static_cast<unorm>(static_cast<float>(o.get_x())),
        static_cast<unorm>(static_cast<float>(o.get_y())),
        static_cast<unorm>(static_cast<float>(o.get_z())),
        static_cast<unorm>(static_cast<float>(o.get_w()))) {}

template<typename _Tp, int _Np>
struct short_vector {};
template<>
struct short_vector<unsigned int, 1> {
  typedef unsigned int type;
};
template<>
struct short_vector<unsigned int, 2> {
  typedef uint_2 type;
};
template<>
struct short_vector<unsigned int, 3> {
  typedef uint_3 type;
};
template<>
struct short_vector<unsigned int, 4> {
  typedef uint_4 type;
};
template<>
struct short_vector<int, 1> {
  typedef int type;
};
template<>
struct short_vector<int, 2> {
  typedef int_2 type;
};
template<>
struct short_vector<int, 3> {
  typedef int_3 type;
};
template<>
struct short_vector<int, 4> {
  typedef int_4 type;
};
template<>
struct short_vector<float, 1> {
  typedef float type;
};
template<>
struct short_vector<float, 2> {
  typedef float_2 type;
};
template<>
struct short_vector<float, 3> {
  typedef float_3 type;
};
template<>
struct short_vector<float, 4> {
  typedef float_4 type;
};
template<>
struct short_vector<double, 1> {
  typedef double type;
};
template<>
struct short_vector<double, 2> {
  typedef double_2 type;
};
template<>
struct short_vector<double, 3> {
  typedef double_3 type;
};
template<>
struct short_vector<double, 4> {
  typedef double_4 type;
};
template<>
struct short_vector<norm, 1> {
  typedef norm type;
};
template<>
struct short_vector<norm, 2> {
  typedef norm_2 type;
};
template<>
struct short_vector<norm, 3> {
  typedef norm_3 type;
};
template<>
struct short_vector<norm, 4> {
  typedef norm_4 type;
};
template<>
struct short_vector<unorm, 1> {
  typedef unorm type;
};
template<>
struct short_vector<unorm, 2> {
  typedef unorm_2 type;
};
template<>
struct short_vector<unorm, 3> {
  typedef unorm_3 type;
};
template<>
struct short_vector<unorm, 4> {
  typedef unorm_4 type;
};

template<typename _Tp>
struct short_vector_traits {};
template<>
struct short_vector_traits<unsigned int> {
  typedef unsigned int value_type;
  static const int size = 1;
};
template<>
struct short_vector_traits<uint_2> {
  typedef unsigned int value_type;
  static const int size = 2;
};
template<>
struct short_vector_traits<uint_3> {
  typedef unsigned int value_type;
  static const int size = 3;
};
template<>
struct short_vector_traits<uint_4> {
  typedef unsigned int value_type;
  static const int size = 4;
};
template<>
struct short_vector_traits<int> {
  typedef int value_type;
  static const int size = 1;
};
template<>
struct short_vector_traits<int_2> {
  typedef int value_type;
  static const int size = 2;
};
template<>
struct short_vector_traits<int_3> {
  typedef int value_type;
  static const int size = 3;
};
template<>
struct short_vector_traits<int_4> {
  typedef int value_type;
  static const int size = 4;
};
template<>
struct short_vector_traits<float> {
  typedef float value_type;
  static const int size = 1;
};
template<>
struct short_vector_traits<float_2> {
  typedef float value_type;
  static const int size = 2;
};
template<>
struct short_vector_traits<float_3> {
  typedef float value_type;
  static const int size = 3;
};
template<>
struct short_vector_traits<float_4> {
  typedef float value_type;
  static const int size = 4;
};
template<>
struct short_vector_traits<double> {
  typedef double value_type;
  static const int size = 1;
};
template<>
struct short_vector_traits<double_2> {
  typedef double value_type;
  static const int size = 2;
};
template<>
struct short_vector_traits<double_3> {
  typedef double value_type;
  static const int size = 3;
};
template<>
struct short_vector_traits<double_4> {
  typedef double value_type;
  static const int size = 4;
};
template<>
struct short_vector_traits<norm> {
  typedef norm value_type;
  static const int size = 1;
};
template<>
struct short_vector_traits<norm_2> {
  typedef norm value_type;
  static const int size = 2;
};
template<>
struct short_vector_traits<norm_3> {
  typedef norm value_type;
  static const int size = 3;
};
template<>
struct short_vector_traits<norm_4> {
  typedef norm value_type;
  static const int size = 4;
};
template<>
struct short_vector_traits<unorm> {
  typedef unorm value_type;
  static const int size = 1;
};
template<>
struct short_vector_traits<unorm_2> {
  typedef unorm value_type;
  static const int size = 2;
};
template<>
struct short_vector_traits<unorm_3> {
  typedef unorm value_type;
  static const int size = 3;
};
template<>
struct short_vector_traits<unorm_4> {
  typedef unorm value_type;
  static const int size = 4;
};

namespace direct3d {
typedef uint_2 uint2;
typedef uint_3 uint3;
typedef uint_4 uint4;
typedef int_2 int2;
typedef int_3 int3;
typedef int_4 int4;
typedef float_2 float2;
typedef float_3 float3;
typedef float_4 float4;
typedef double_2 double2;
typedef double_3 double3;
typedef double_4 double4;
typedef norm_2 norm2;
typedef norm_3 norm3;
typedef norm_4 norm4;
typedef unorm_2 unorm2;
typedef unorm_3 unorm3;
typedef unorm_4 unorm4;
}  // namespace direct3d

}  // namespace graphics
}  // namespace Concurrency

#define UNORM_MIN ((Concurrency::graphics::unorm)0.0f)
#define UNORM_MAX ((Concurrency::graphics::unorm)1.0f)
#define UNORM_ZERO ((Concurrency::graphics::unorm)0.0f)
#define NORM_ZERO ((Concurrency::graphics::norm)0.0f)
#define NORM_MIN ((Concurrency::graphics::norm) - 1.0f)
#define NORM_MAX ((Concurrency::graphics::norm)1.0f)
