#ifndef _NANOHA_AMP_H
#define _NANOHA_AMP_H

#if ! defined(__NANOHA_CXX_AMP__) || ! defined(_MSC_VER)
#error "<amp.h> requires nanoha with C++ AMP enabled (without -fno-cxx-amp)"
#elif __NANOHA_CXX_AMP__ != 1
#error "<amp.h> does not match this nanoha: use the headers that come with it"
#endif
#if __cplusplus < 202002L
#error "<amp.h> requires C++20 or later (/std:c++20)"
#endif

#include <otoha.hpp>

#include <ppltasks.h>

// What the interface needs of <unknwn.h>, declared here so that <amp.h> does not bring in
// <windows.h> and its macros. The declarations agree with the SDK's (HRESULT is a long, IUnknown
// a struct), so code that includes both still compiles.
struct IUnknown;
using HRESULT = long;  // NOLINT(google-runtime-int)

#include <algorithm>
#include <array>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <exception>
#include <future>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
// Not used here: code written for MSVC's <amp.h> has these from it (its <amprt.h> includes them).
#include <concrt.h>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

#pragma comment(lib, "otoha.lib")
// Imports OTOHA_INTERFACE: with an otoha DLL of another interface the program does not start.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define _NANOHA_STRING(x) #x
#define _NANOHA_EXPANDED_STRING(x) _NANOHA_STRING(x)
#pragma comment(linker, "/include:__imp_" _NANOHA_EXPANDED_STRING(OTOHA_INTERFACE))
#undef _NANOHA_EXPANDED_STRING
#undef _NANOHA_STRING
// NOLINTEND(cppcoreguidelines-macro-usage)

extern "C" {
__attribute__((const)) void* __cdecl __nanoha_dxbc_buffer_ptr(unsigned slot) restrict(amp);
__attribute__((const)) void* __cdecl __nanoha_dxbc_cbuffer_ptr(unsigned index) restrict(amp);
__attribute__((const)) unsigned __cdecl __nanoha_dxbc_thread_id(unsigned dim) restrict(amp);
__attribute__((const)) unsigned __cdecl __nanoha_dxbc_group_id(unsigned dim) restrict(amp);
__attribute__((const)) unsigned __cdecl __nanoha_dxbc_local_id(unsigned dim) restrict(amp);
__attribute__((const)) unsigned __cdecl __nanoha_dxbc_local_index() restrict(amp);
// flags: 1 = wait for the threads of the tile, 2 = tile_static fence,
// 4 = global memory fence within the tile, 8 = global memory fence
__attribute__((convergent)) void __cdecl __nanoha_dxbc_barrier(unsigned flags) restrict(amp);
__attribute__((const)) float __cdecl __nanoha_dxbc_rcp(float x) restrict(amp);
}

// NOLINTNEXTLINE(readability-identifier-naming)
#define tile_static __attribute__((amp_tile_static))

namespace Concurrency {

namespace details {
constexpr HRESULT __e_accessdenied = static_cast<HRESULT>(0x80070005u);
constexpr HRESULT __e_fail = static_cast<HRESULT>(0x80004005u);
constexpr HRESULT __e_invalidarg = static_cast<HRESULT>(0x80070057u);
constexpr HRESULT __e_notimpl = static_cast<HRESULT>(0x80004001u);
constexpr HRESULT __e_outofmemory = static_cast<HRESULT>(0x8007000Eu);
constexpr HRESULT __e_device_removed = static_cast<HRESULT>(0x887A0005u);
} // namespace details

class runtime_exception : public std::exception {
 public:
  // Without memory for the message, what() is empty.
  runtime_exception(const char* message, HRESULT hresult) noexcept : __m_hr(hresult) {
    try {
      __m_message = std::make_shared<const std::string>((message != nullptr) ? message : "");
    }
    catch(...) {  // NOLINT(bugprone-empty-catch)
    }
  }
  explicit runtime_exception(HRESULT hresult) noexcept : __m_hr(hresult) {}
  runtime_exception(const runtime_exception&) noexcept = default;
  runtime_exception& operator=(const runtime_exception&) noexcept = default;
  ~runtime_exception() noexcept override = default;
  [[nodiscard]] const char* what() const noexcept override { return __m_message ? __m_message->c_str() : ""; }
  [[nodiscard]] HRESULT get_error_code() const noexcept { return __m_hr; }

 private:
  std::shared_ptr<const std::string> __m_message; // shared, so that copies cannot throw
  HRESULT __m_hr;
};

class out_of_memory : public runtime_exception {
 public:
  explicit out_of_memory(const char* message) noexcept : runtime_exception(message, ::Concurrency::details::__e_outofmemory) {}
  out_of_memory() noexcept : runtime_exception(::Concurrency::details::__e_outofmemory) {}
};

// invalid_compute_domain and unsupported_feature carry the HRESULTs that say what failed, not
// the E_FAIL they carry in MSVC's C++ AMP (the specification names none).
class invalid_compute_domain : public runtime_exception {
 public:
  explicit invalid_compute_domain(const char* message) noexcept : runtime_exception(message, ::Concurrency::details::__e_invalidarg) {}
  invalid_compute_domain() noexcept : runtime_exception(::Concurrency::details::__e_invalidarg) {}
};

class unsupported_feature : public runtime_exception {
 public:
  explicit unsupported_feature(const char* message) noexcept : runtime_exception(message, ::Concurrency::details::__e_notimpl) {}
  unsupported_feature() noexcept : runtime_exception(::Concurrency::details::__e_notimpl) {}
};

class accelerator_view_removed : public runtime_exception {
 public:
  explicit accelerator_view_removed(const char* message, HRESULT view_removed_reason) noexcept :
      runtime_exception(message, ::Concurrency::details::__e_device_removed), __m_reason(view_removed_reason) {}
  explicit accelerator_view_removed(HRESULT view_removed_reason) noexcept :
      runtime_exception(::Concurrency::details::__e_device_removed), __m_reason(view_removed_reason) {}
  [[nodiscard]] HRESULT get_view_removed_reason() const noexcept { return __m_reason; }

 private:
  HRESULT __m_reason;
};

namespace details {
[[noreturn]] inline void __throw(const otoha_error& e) {
  const char* const text = otoha_error_text(&e);
  if(e.removed_reason != 0)
    throw accelerator_view_removed(text, e.removed_reason);
  if(e.host_heap != 0)
    throw std::bad_alloc();
  switch(e.hresult) {
  case ::Concurrency::details::__e_outofmemory: throw out_of_memory(text);
  case ::Concurrency::details::__e_notimpl: throw unsupported_feature(text);
  default: throw runtime_exception(text, e.hresult);
  }
}
} // namespace details

template<int _D0p, int _D1p = 0, int _D2p = 0>
class tiled_extent;

template<int _Np>
class index {
  static_assert(_Np > 0, "rank must be positive");

 public:
  static const int rank = _Np;
  using value_type = int;

  // NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
  index() restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] = 0;
  }
  explicit index(int i0) restrict(amp, cpu) {
    static_assert(_Np == 1, "index(int) requires rank 1");
    __m_base[0] = i0;
  }
  index(int i0, int i1) restrict(amp, cpu) {
    static_assert(_Np == 2, "index(int, int) requires rank 2");
    __m_base[0] = i0;
    __m_base[1] = i1;
  }
  index(int i0, int i1, int i2) restrict(amp, cpu) {
    static_assert(_Np == 3, "index(int, int, int) requires rank 3");
    __m_base[0] = i0;
    __m_base[1] = i1;
    __m_base[2] = i2;
  }
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  explicit index(const int components[]) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] = components[i];
  }
  // NOLINTEND(cppcoreguidelines-pro-type-member-init)

  int operator[](unsigned c) const restrict(amp, cpu) { return __m_base[c]; }
  int& operator[](unsigned c) restrict(amp, cpu) { return __m_base[c]; }

  index& operator+=(const index& o) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] += o.__m_base[i];
    return *this;
  }
  index& operator-=(const index& o) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] -= o.__m_base[i];
    return *this;
  }
  index& operator+=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x += v; });
  }
  index& operator-=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x -= v; });
  }
  index& operator*=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x *= v; });
  }
  index& operator/=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x /= v; });
  }
  index& operator%=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x %= v; });
  }
  index& operator++() restrict(amp, cpu) { return *this += 1; }
  index operator++(int) restrict(amp, cpu) {
    index r = *this;
    *this += 1;
    return r;
  }
  index& operator--() restrict(amp, cpu) { return *this -= 1; }
  index operator--(int) restrict(amp, cpu) {
    index r = *this;
    *this -= 1;
    return r;
  }

  friend bool operator==(const index& a, const index& b) restrict(amp, cpu) {
    bool eq = true;
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      eq = eq && a.__m_base[i] == b.__m_base[i];
    return eq;
  }
  friend bool operator!=(const index& a, const index& b) restrict(amp, cpu) { return ! (a == b); }
  friend index operator+(index a, const index& b) restrict(amp, cpu) { return a += b; }
  friend index operator-(index a, const index& b) restrict(amp, cpu) { return a -= b; }
  friend index operator+(index a, int v) restrict(amp, cpu) { return a += v; }
  friend index operator+(int v, index a) restrict(amp, cpu) { return a += v; }
  friend index operator-(index a, int v) restrict(amp, cpu) { return a -= v; }
  friend index operator*(index a, int v) restrict(amp, cpu) { return a *= v; }
  friend index operator*(int v, index a) restrict(amp, cpu) { return a *= v; }
  friend index operator/(index a, int v) restrict(amp, cpu) { return a /= v; }
  friend index operator%(index a, int v) restrict(amp, cpu) { return a %= v; }
  friend index operator-(int v, const index& a) restrict(amp, cpu) {
    return __map(a, [v](int x) restrict(amp, cpu) { return v - x; });
  }
  friend index operator/(int v, const index& a) restrict(amp, cpu) {
    return __map(a, [v](int x) restrict(amp, cpu) { return v / x; });
  }
  friend index operator%(int v, const index& a) restrict(amp, cpu) {
    return __map(a, [v](int x) restrict(amp, cpu) { return v % x; });
  }

 private:
  template<typename _Fp>
  index& __apply(_Fp f) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      f(__m_base[i]);
    return *this;
  }
  template<typename _Fp>
  static index __map(const index& a, _Fp f) restrict(amp, cpu) {
    index r;
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      r.__m_base[i] = f(a.__m_base[i]);
    return r;
  }

  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_base[_Np];
};

template<int _Np>
class extent {
  static_assert(_Np > 0, "rank must be positive");

 public:
  static const int rank = _Np;
  using value_type = int;

  // NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
  extent() restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] = 0;
  }
  explicit extent(int e0) restrict(amp, cpu) {
    static_assert(_Np == 1, "extent(int) requires rank 1");
    __m_base[0] = e0;
  }
  extent(int e0, int e1) restrict(amp, cpu) {
    static_assert(_Np == 2, "extent(int, int) requires rank 2");
    __m_base[0] = e0;
    __m_base[1] = e1;
  }
  extent(int e0, int e1, int e2) restrict(amp, cpu) {
    static_assert(_Np == 3, "extent(int, int, int) requires rank 3");
    __m_base[0] = e0;
    __m_base[1] = e1;
    __m_base[2] = e2;
  }
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  explicit extent(const int components[]) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] = components[i];
  }
  // NOLINTEND(cppcoreguidelines-pro-type-member-init)

  int operator[](unsigned c) const restrict(amp, cpu) { return __m_base[c]; }
  int& operator[](unsigned c) restrict(amp, cpu) { return __m_base[c]; }

  [[nodiscard]] unsigned int size() const restrict(amp, cpu) {
    unsigned int s = 1;
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      s *= static_cast<unsigned int>(__m_base[i]);
    return s;
  }
  bool contains(const index<_Np>& idx) const restrict(amp, cpu) {
    bool in = true;
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      in = in && idx[i] >= 0 && idx[i] < __m_base[i];
    return in;
  }

  template<int _T0p>
  tiled_extent<_T0p> tile() const restrict(amp, cpu) {
    static_assert(_Np == 1, "tile<D0>() requires rank 1");
    return tiled_extent<_T0p>(*this);
  }
  template<int _T0p, int _T1p>
  tiled_extent<_T0p, _T1p> tile() const restrict(amp, cpu) {
    static_assert(_Np == 2, "tile<D0, D1>() requires rank 2");
    return tiled_extent<_T0p, _T1p>(*this);
  }
  template<int _T0p, int _T1p, int _T2p>
  tiled_extent<_T0p, _T1p, _T2p> tile() const restrict(amp, cpu) {
    static_assert(_Np == 3, "tile<D0, D1, D2>() requires rank 3");
    return tiled_extent<_T0p, _T1p, _T2p>(*this);
  }

  extent& operator+=(const index<_Np>& o) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] += o[i];
    return *this;
  }
  extent& operator-=(const index<_Np>& o) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] -= o[i];
    return *this;
  }
  extent& operator+=(const extent& o) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] += o.__m_base[i];
    return *this;
  }
  extent& operator-=(const extent& o) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      __m_base[i] -= o.__m_base[i];
    return *this;
  }
  extent& operator+=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x += v; });
  }
  extent& operator-=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x -= v; });
  }
  extent& operator*=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x *= v; });
  }
  extent& operator/=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x /= v; });
  }
  extent& operator%=(int v) restrict(amp, cpu) {
    return __apply([v](int& x) restrict(amp, cpu) { x %= v; });
  }
  extent& operator++() restrict(amp, cpu) { return *this += 1; }
  extent operator++(int) restrict(amp, cpu) {
    extent r = *this;
    *this += 1;
    return r;
  }
  extent& operator--() restrict(amp, cpu) { return *this -= 1; }
  extent operator--(int) restrict(amp, cpu) {
    extent r = *this;
    *this -= 1;
    return r;
  }

  friend bool operator==(const extent& a, const extent& b) restrict(amp, cpu) {
    bool eq = true;
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      eq = eq && a.__m_base[i] == b.__m_base[i];
    return eq;
  }
  friend bool operator!=(const extent& a, const extent& b) restrict(amp, cpu) { return ! (a == b); }
  friend extent operator+(extent a, const index<_Np>& b) restrict(amp, cpu) { return a += b; }
  friend extent operator-(extent a, const index<_Np>& b) restrict(amp, cpu) { return a -= b; }
  friend extent operator+(extent a, const extent& b) restrict(amp, cpu) { return a += b; }
  friend extent operator-(extent a, const extent& b) restrict(amp, cpu) { return a -= b; }
  friend extent operator+(extent a, int v) restrict(amp, cpu) { return a += v; }
  friend extent operator+(int v, extent a) restrict(amp, cpu) { return a += v; }
  friend extent operator-(extent a, int v) restrict(amp, cpu) { return a -= v; }
  friend extent operator*(extent a, int v) restrict(amp, cpu) { return a *= v; }
  friend extent operator*(int v, extent a) restrict(amp, cpu) { return a *= v; }
  friend extent operator/(extent a, int v) restrict(amp, cpu) { return a /= v; }
  friend extent operator%(extent a, int v) restrict(amp, cpu) { return a %= v; }
  friend extent operator-(int v, const extent& a) restrict(amp, cpu) {
    return __map(a, [v](int x) restrict(amp, cpu) { return v - x; });
  }
  friend extent operator/(int v, const extent& a) restrict(amp, cpu) {
    return __map(a, [v](int x) restrict(amp, cpu) { return v / x; });
  }
  friend extent operator%(int v, const extent& a) restrict(amp, cpu) {
    return __map(a, [v](int x) restrict(amp, cpu) { return v % x; });
  }

 private:
  template<typename _Fp>
  extent& __apply(_Fp f) restrict(amp, cpu) {
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      f(__m_base[i]);
    return *this;
  }
  template<typename _Fp>
  static extent __map(const extent& a, _Fp f) restrict(amp, cpu) {
    extent r;
#pragma unroll
    for(int i = 0; i < _Np; ++i)
      r.__m_base[i] = f(a.__m_base[i]);
    return r;
  }

  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_base[_Np];
};

namespace details {
template<int _D0p, int _D1p, int _D2p>
struct __tile_shape {
  static_assert(_D0p > 0, "tile dimension D0 must be positive");
  static_assert(_D1p > 0 || (_D1p == 0 && _D2p == 0), "tile dimension D1 must be positive (or D1 and D2 both 0)");
  static_assert(_D2p >= 0, "tile dimension D2 must be positive (or 0)");
  // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
  static constexpr int rank = _D1p == 0 ? 1 : (_D2p == 0 ? 2 : 3);
};
template<int _D0p, int _D1p, int _D2p>
constexpr int __tile_rank = __tile_shape<_D0p, _D1p, _D2p>::rank;
} // namespace details

template<int _D0p, int _D1p, int _D2p>
class tiled_extent : public extent<details::__tile_rank<_D0p, _D1p, _D2p>> {
  using __base = extent<details::__tile_rank<_D0p, _D1p, _D2p>>;

 public:
  static const int rank = __base::rank;
  static const int tile_dim0 = _D0p;
  static const int tile_dim1 = _D1p;
  static const int tile_dim2 = _D2p;

  tiled_extent() restrict(amp, cpu) = default;
  // NOLINTNEXTLINE(*-explicit-constructor)
  tiled_extent(const __base& e) restrict(amp, cpu) : __base(e) {}

  __base get_tile_extent() const restrict(amp, cpu) {
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    const int dims[3] = {_D0p, _D1p, _D2p};
    return __base(dims);
  }
  __declspec(property(get = get_tile_extent)) __base tile_extent;
  tiled_extent pad() const restrict(amp, cpu) {
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    const int dims[3] = {_D0p, _D1p, _D2p};
    tiled_extent r(*this);
    for(int d = 0; d < rank; ++d)
      r[d] = (r[d] + dims[d] - 1) / dims[d] * dims[d];
    return r;
  }
  tiled_extent truncate() const restrict(amp, cpu) {
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    const int dims[3] = {_D0p, _D1p, _D2p};
    tiled_extent r(*this);
    for(int d = 0; d < rank; ++d)
      r[d] = r[d] / dims[d] * dims[d];
    return r;
  }
  // Against another tiling, or an extent, these and those of extent are ambiguous.
  friend bool operator==(const tiled_extent& a, const tiled_extent& b) restrict(amp, cpu) { return static_cast<const __base&>(a) == static_cast<const __base&>(b); }
  friend bool operator!=(const tiled_extent& a, const tiled_extent& b) restrict(amp, cpu) { return ! (a == b); }
};

template<int _D0p, int _D1p = 0, int _D2p = 0>
class tiled_index;

namespace details {
struct __tiled_index_access;
} // namespace details

// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class tile_barrier {
 public:
  tile_barrier(const tile_barrier&) restrict(amp, cpu) = default;
  tile_barrier& operator=(const tile_barrier&) restrict(amp, cpu) = delete;
  // NOLINTBEGIN(readability-convert-member-functions-to-static)
  void wait() const restrict(amp) { __nanoha_dxbc_barrier(1u | 2u | 8u); }
  void wait_with_all_memory_fence() const restrict(amp) { __nanoha_dxbc_barrier(1u | 2u | 8u); }
  void wait_with_global_memory_fence() const restrict(amp) { __nanoha_dxbc_barrier(1u | 8u); }
  void wait_with_tile_static_memory_fence() const restrict(amp) { __nanoha_dxbc_barrier(1u | 2u); }
  // NOLINTEND(readability-convert-member-functions-to-static)

 private:
  template<int, int, int>
  friend class tiled_index;
  tile_barrier() restrict(amp, cpu) = default;
  int __m_unused = 0;
};

inline void all_memory_fence(const tile_barrier&) restrict(amp) {
  __nanoha_dxbc_barrier(2u | 8u);
}
inline void global_memory_fence(const tile_barrier&) restrict(amp) {
  __nanoha_dxbc_barrier(8);
}
inline void tile_static_memory_fence(const tile_barrier&) restrict(amp) {
  __nanoha_dxbc_barrier(2);
}

template<int _D0p, int _D1p, int _D2p>
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class tiled_index {
 public:
  static const int rank = details::__tile_rank<_D0p, _D1p, _D2p>;
  static const int tile_dim0 = _D0p;
  static const int tile_dim1 = _D1p;
  static const int tile_dim2 = _D2p;

  // NOLINTBEGIN(cppcoreguidelines-avoid-const-or-ref-data-members)
  const index<rank> global;
  const index<rank> local;
  const index<rank> tile;
  const index<rank> tile_origin;
  const tile_barrier barrier;
  // NOLINTEND(cppcoreguidelines-avoid-const-or-ref-data-members)

  tiled_index(const index<rank>& g, const index<rank>& l, const index<rank>& t, const index<rank>& o, const tile_barrier& b) restrict(amp, cpu) :
      global(g), local(l), tile(t), tile_origin(o), barrier(b) {}
  tiled_index(const tiled_index&) restrict(amp, cpu) = default;

  // NOLINTNEXTLINE(*-explicit-constructor,readability-const-return-type)
  operator const index<rank>() const restrict(amp, cpu) { return global; }
  Concurrency::extent<rank> get_tile_extent() const restrict(amp, cpu) {
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    const int dims[3] = {_D0p, _D1p, _D2p};
    return Concurrency::extent<rank>(dims);
  }
  __declspec(property(get = get_tile_extent)) Concurrency::extent<rank> tile_extent;

 private:
  friend struct details::__tiled_index_access;
  tiled_index(const index<rank>& g, const index<rank>& l, const index<rank>& t, const index<rank>& o) restrict(amp, cpu) :
      global(g), local(l), tile(t), tile_origin(o), barrier() {}
};

namespace details {
struct __tiled_index_access {
  template<int _D0p, int _D1p, int _D2p, int _Rp>
  static tiled_index<_D0p, _D1p, _D2p> __make(const index<_Rp>& g, const index<_Rp>& l, const index<_Rp>& t, const index<_Rp>& o) restrict(amp) {
    return tiled_index<_D0p, _D1p, _D2p>(g, l, t, o);
  }
};
} // namespace details

// NOLINTBEGIN(cppcoreguidelines-use-enum-class,performance-enum-size,bugprone-signed-bitwise): as specified.
enum queuing_mode {
  queuing_mode_immediate,
  queuing_mode_automatic,
};

enum access_type {
  access_type_none = 0,
  access_type_read = 1 << 0,
  access_type_write = 1 << 1,
  access_type_read_write = access_type_read | access_type_write,
  access_type_auto = 1 << 2,
};
// NOLINTEND(cppcoreguidelines-use-enum-class,performance-enum-size,bugprone-signed-bitwise)

class accelerator;
class completion_future;

class accelerator_view {
 public:
  static accelerator_view __adopt(otoha_av impl, bool autosel = false) {
    accelerator_view v;
    v.__m_impl = impl;
    v.__m_auto = autosel;
    return v;
  }
  accelerator_view(const accelerator_view& o) : __m_impl(o.__m_impl), __m_auto(o.__m_auto) { otoha_av_retain(__m_impl); }
  // NOLINTNEXTLINE(cert-oop54-cpp)
  accelerator_view& operator=(const accelerator_view& o) {
    if(__m_impl != o.__m_impl) {
      otoha_av_release(__m_impl);
      __m_impl = o.__m_impl;
      otoha_av_retain(__m_impl);
    }
    __m_auto = o.__m_auto;
    return *this;
  }
  ~accelerator_view() { otoha_av_release(__m_impl); }

  otoha_av __m_impl = nullptr;
  bool __m_auto = false;

  [[nodiscard]] Concurrency::accelerator get_accelerator() const;
  __declspec(property(get = get_accelerator)) Concurrency::accelerator accelerator;
  [[nodiscard]] bool get_is_debug() const { return (otoha_av_flags(__m_impl) & otoha_av_flag::debug) != otoha_av_flag::none; }
  __declspec(property(get = get_is_debug)) bool is_debug;
  [[nodiscard]] unsigned int get_version() const;
  __declspec(property(get = get_version)) unsigned int version;
  [[nodiscard]] Concurrency::queuing_mode get_queuing_mode() const {
    return (otoha_av_flags(__m_impl) & otoha_av_flag::immediate) != otoha_av_flag::none ? queuing_mode_immediate : queuing_mode_automatic;
  }
  __declspec(property(get = get_queuing_mode)) Concurrency::queuing_mode queuing_mode;
  [[nodiscard]] bool get_is_auto_selection() const { return __m_auto; }
  __declspec(property(get = get_is_auto_selection)) bool is_auto_selection;

  // NOLINTNEXTLINE(readability-make-member-function-const)
  void flush() { otoha_av_flush(__m_impl); }
  // NOLINTNEXTLINE(readability-make-member-function-const)
  void wait() { otoha_av_wait(__m_impl); }
  completion_future create_marker();

  friend bool operator==(const accelerator_view& a, const accelerator_view& b) { return a.__m_impl == b.__m_impl; }
  friend bool operator!=(const accelerator_view& a, const accelerator_view& b) { return a.__m_impl != b.__m_impl; }

 private:
  accelerator_view() = default;
};

class accelerator {
 public:
  // NOLINTBEGIN(*-avoid-c-arrays)
  static constexpr wchar_t default_accelerator[] = L"default";
  static constexpr wchar_t direct3d_warp[] = L"direct3d\\warp";
  static constexpr wchar_t direct3d_ref[] = L"direct3d\\ref";
  static constexpr wchar_t cpu_accelerator[] = L"cpu";
  // NOLINTEND(*-avoid-c-arrays)

  // set_default() may still change the default after this.
  accelerator() : __m_acc(otoha_accel_find(default_accelerator)) {
    if(__m_acc == nullptr)
      throw runtime_exception("no Direct3D 11 accelerator is available", ::Concurrency::details::__e_fail);
  }
  explicit accelerator(const std::wstring& path) {
    if(path == default_accelerator) {
      *this = accelerator();
      return;
    }
    __m_acc = otoha_accel_find(path.c_str());
    if(__m_acc == nullptr)
      throw runtime_exception("accelerator: no accelerator has this device path", ::Concurrency::details::__e_invalidarg);
  }

  static std::vector<accelerator> get_all() {
    std::vector<otoha_accel> all(otoha_accel_list(nullptr, 0));
    // Another thread may add one meanwhile (create_accelerator_view of a device on another adapter).
    for(unsigned n = 0; (n = otoha_accel_list(all.data(), static_cast<unsigned>(all.size()))) != all.size();)
      all.resize(n);
    return {all.begin(), all.end()};
  }
  static bool set_default(const std::wstring& path) {
    if(otoha_accel_find(path.c_str()) == nullptr)
      throw runtime_exception("accelerator::set_default: no accelerator has this path", ::Concurrency::details::__e_invalidarg);
    return otoha_accel_set_default(path.c_str()) != 0;
  }
  static accelerator_view get_auto_selection_view() {
    accelerator_view v = accelerator().default_view;
    v.__m_auto = true;
    return v;
  }

  [[nodiscard]] std::wstring get_device_path() const { return __info().path; }
  __declspec(property(get = get_device_path)) std::wstring device_path;
  [[nodiscard]] std::wstring get_description() const { return __info().description; }
  __declspec(property(get = get_description)) std::wstring description;
  // D3D_FEATURE_LEVEL as major << 16 | minor.
  [[nodiscard]] unsigned int get_version() const {
    const unsigned fl = __info().version;
    return (fl >> 12u) << 16u | ((fl >> 8u) & 0xfu);
  }
  __declspec(property(get = get_version)) unsigned int version;
  [[nodiscard]] size_t get_dedicated_memory() const { return __info().dedicated_memory_kb; }
  __declspec(property(get = get_dedicated_memory)) size_t dedicated_memory;
  [[nodiscard]] bool get_is_debug() const { return __info().is_debug != 0; }
  __declspec(property(get = get_is_debug)) bool is_debug;
  [[nodiscard]] bool get_is_emulated() const { return __info().is_emulated != 0; }
  __declspec(property(get = get_is_emulated)) bool is_emulated;
  [[nodiscard]] bool get_has_display() const { return __info().has_display != 0; }
  __declspec(property(get = get_has_display)) bool has_display;
  [[nodiscard]] bool get_supports_double_precision() const { return (__caps() & otoha_cap::full_double) != otoha_cap::none; }
  __declspec(property(get = get_supports_double_precision)) bool supports_double_precision;
  [[nodiscard]] bool get_supports_limited_double_precision() const { return (__caps() & otoha_cap::limited_double) != otoha_cap::none; }
  __declspec(property(get = get_supports_limited_double_precision)) bool supports_limited_double_precision;
  [[nodiscard]] bool get_supports_cpu_shared_memory() const { return (__caps() & otoha_cap::shared_memory) != otoha_cap::none; }
  __declspec(property(get = get_supports_cpu_shared_memory)) bool supports_cpu_shared_memory;
  [[nodiscard]] access_type get_default_cpu_access_type() const { return static_cast<access_type>(otoha_accel_default_cpu_access(__m_acc, 0)); }
  __declspec(property(get = get_default_cpu_access_type)) access_type default_cpu_access_type;
  // NOLINTNEXTLINE(readability-make-member-function-const)
  bool set_default_cpu_access_type(access_type type) { return otoha_accel_set_default_cpu_access(__m_acc, static_cast<int>(type)) != 0; }

  [[nodiscard]] accelerator_view get_default_view() const {
    otoha_av v = nullptr;
    otoha_error err{};
    if(otoha_accel_default_view(__m_acc, &v, &err) != 0)
      details::__throw(err);
    return accelerator_view::__adopt(v);
  }
  __declspec(property(get = get_default_view)) accelerator_view default_view;
  [[nodiscard]] accelerator_view create_view(Concurrency::queuing_mode qmode = queuing_mode_automatic) const {
    otoha_av v = nullptr;
    otoha_error err{};
    if(otoha_accel_create_view(__m_acc, static_cast<int>(qmode == queuing_mode_immediate), 0, &v, &err) != 0)
      details::__throw(err);
    return accelerator_view::__adopt(v);
  }

  friend bool operator==(const accelerator& a, const accelerator& b) { return a.__m_acc == b.__m_acc; }
  friend bool operator!=(const accelerator& a, const accelerator& b) { return a.__m_acc != b.__m_acc; }

  explicit accelerator(otoha_accel a) : __m_acc(a) {}
  otoha_accel __m_acc = nullptr;

 private:
  [[nodiscard]] otoha_accel_info __info() const {
    otoha_accel_info i{};
    otoha_accel_get_info(__m_acc, &i);
    return i;
  }
  [[nodiscard]] otoha_cap __caps() const { return otoha_av_caps(get_default_view().__m_impl); }
};

inline accelerator accelerator_view::get_accelerator() const {
  return Concurrency::accelerator(otoha_av_accelerator(__m_impl));
}
// The feature level of its own device: that of a view over an application's device may be
// lower than the accelerator's.
inline unsigned int accelerator_view::get_version() const {
  const unsigned fl = otoha_av_version(__m_impl);
  return (fl >> 12u) << 16u | ((fl >> 8u) & 0xfu);
}

namespace details {
// From here on set_default() fails.
inline accelerator_view __default_view() {
  otoha_av v = nullptr;
  otoha_error err{};
  if(otoha_default_view(&v, &err) != 0)
    __throw(err);
  return accelerator_view::__adopt(v);
}
} // namespace details

// Microsoft-specific: releases what MSVC's runtime holds, which a later use makes again. otoha keeps its
// state until the process ends.
inline void amp_uninitialize() {}

// The specification takes accelerator_view& and accelerator& in the functions below; with const&
// they also take what the properties return (array::accelerator_view), as MSVC does.
namespace direct3d {

inline accelerator_view create_accelerator_view(IUnknown* d3d_device, queuing_mode qmode = queuing_mode_automatic) {
  otoha_av av = nullptr;
  otoha_error err{};
  if(otoha_av_from_device(d3d_device, static_cast<int>(qmode == queuing_mode_immediate), &av, &err) != 0)
    ::Concurrency::details::__throw(err);
  return accelerator_view::__adopt(av);
}

inline accelerator_view create_accelerator_view(const accelerator& acc, bool disable_timeout, queuing_mode qmode = queuing_mode_automatic) {
  otoha_accel_info info{};
  otoha_accel_get_info(acc.__m_acc, &info);
  if(info.is_cpu != 0) // as MSVC
    throw runtime_exception("create_accelerator_view: timeout disablement is only applicable to Direct3D accelerators", ::Concurrency::details::__e_invalidarg);
  otoha_av av = nullptr;
  otoha_error err{};
  if(otoha_accel_create_view(acc.__m_acc, static_cast<int>(qmode == queuing_mode_immediate), static_cast<int>(disable_timeout), &av, &err) != 0)
    ::Concurrency::details::__throw(err);
  return accelerator_view::__adopt(av);
}

inline bool is_timeout_disabled(const accelerator_view& av) {
  otoha_accel_info info{};
  otoha_accel_get_info(otoha_av_accelerator(av.__m_impl), &info);
  if(info.is_cpu != 0) // as MSVC
    throw runtime_exception("is_timeout_disabled: not a Direct3D accelerator_view", ::Concurrency::details::__e_invalidarg);
  return (otoha_av_flags(av.__m_impl) & otoha_av_flag::timeout_disabled) != otoha_av_flag::none;
}

inline IUnknown* get_device(const accelerator_view& av) {
  void* dev = otoha_av_get_device(av.__m_impl);
  if(dev == nullptr)
    throw runtime_exception("get_device: not a Direct3D accelerator_view", ::Concurrency::details::__e_invalidarg);
  return static_cast<IUnknown*>(dev);
}

inline void d3d_access_lock(const accelerator_view& av) {
  otoha_av_lock(av.__m_impl);
}
inline bool d3d_access_try_lock(const accelerator_view& av) {
  return otoha_av_try_lock(av.__m_impl) != 0;
}
inline void d3d_access_unlock(const accelerator_view& av) {
  otoha_av_unlock(av.__m_impl);
}

struct adopt_d3d_access_lock_t {};

class scoped_d3d_access_lock {
 public:
  explicit scoped_d3d_access_lock(const accelerator_view& av) : __m_av(av) { otoha_av_lock(__m_av.__m_impl); }
  explicit scoped_d3d_access_lock(const accelerator_view& av, adopt_d3d_access_lock_t) : __m_av(av) {}
  scoped_d3d_access_lock(scoped_d3d_access_lock&& o) noexcept : __m_av(o.__m_av) { o.__m_av = accelerator_view::__adopt(nullptr); }
  scoped_d3d_access_lock& operator=(scoped_d3d_access_lock&& o) noexcept {
    if(this != &o) {
      __unlock();
      __m_av = o.__m_av;
      o.__m_av = accelerator_view::__adopt(nullptr);
    }
    return *this;
  }
  scoped_d3d_access_lock(const scoped_d3d_access_lock&) = delete;
  scoped_d3d_access_lock& operator=(const scoped_d3d_access_lock&) = delete;
  ~scoped_d3d_access_lock() { __unlock(); }

 private:
  // NOLINTNEXTLINE(readability-make-member-function-const)
  void __unlock() {
    if(__m_av.__m_impl != nullptr)
      otoha_av_unlock(__m_av.__m_impl);
  }
  accelerator_view __m_av = accelerator_view::__adopt(nullptr);
};

} // namespace direct3d

// In concurrency, like MSVC's. direct3d_printf and direct3d_errorf write to the debug output after
// the kernel. parallel_for_each throws runtime_exception with the first message of direct3d_errorf
// or direct3d_abort; direct3d_abort also ends the calling thread.
extern "C" {
__attribute__((format(printf, 1, 2))) void direct3d_printf(const char* format_string, ...) restrict(amp);
__attribute__((format(printf, 1, 2))) void direct3d_errorf(const char* format_string, ...) restrict(amp);
[[noreturn]] void __cdecl direct3d_abort() restrict(amp);
}

// __m_offset is the offset of the view's origin from the start of the data source, in 4-byte words.

template<typename _Tp, int _Np = 1>
class array_view;
template<typename _Tp, int _Np = 1>
class array;

namespace direct3d {
template<typename _Tp, int _Np>
array<_Tp, _Np> make_array(const Concurrency::extent<_Np>& ext, const accelerator_view& av, IUnknown* d3d_buffer);
} // namespace direct3d

namespace details {

template<typename _Xp>
struct __is_amp_container : std::false_type {};
template<typename _Tp, int _Np>
struct __is_amp_container<array<_Tp, _Np>> : std::true_type {};
template<typename _Tp, int _Np>
struct __is_amp_container<array_view<_Tp, _Np>> : std::true_type {};

// The element types are compared too: a pointer to a derived class, whose elements have another
// size, converts.
template<typename _Cp, typename _Tp>
concept __container_of = (std::is_lvalue_reference_v<_Cp> || std::is_const_v<_Tp>) && requires(std::remove_reference_t<_Cp>& c) {
  c.size();
  { c.data() } -> std::convertible_to<_Tp*>;
  requires std::same_as<std::remove_cv_t<std::remove_pointer_t<decltype(c.data())>>, std::remove_cv_t<_Tp>>;
};

template<typename It>
concept __iterator = ! __is_amp_container<std::remove_cv_t<It>>::value && requires { typename std::iterator_traits<It>::iterator_category; };

inline void __require(bool ok, const char* message) restrict(cpu) {
  if(! ok)
    throw runtime_exception(message, ::Concurrency::details::__e_invalidarg);
}
inline void __require_reinterpret(bool ok) restrict(cpu) {
  __require(ok, "reinterpret_as: the view is not a whole number of elements of the new type, or of too many");
}
constexpr int __gcd(int a, int b) restrict(cpu, amp) {
  while(b != 0) {
    const int r = a % b;
    a = b;
    b = r;
  }
  return a;
}
inline void __require_reinterpret(bool) restrict(amp) {}
inline void __require_view_as(bool ok) restrict(cpu) {
  __require(ok, "view_as: the extent is larger than the view");
}
inline void __require_view_as(bool) restrict(amp) {}
// No more 4-byte words than an int counts: the linear indices and the view offsets (in words) are
// ints.
template<int _Np>
void __require_extent(const extent<_Np>& e, int element_words) restrict(cpu) {
  auto words = static_cast<std::uint64_t>(element_words);
  for(int d = 0; d < _Np; ++d) {
    __require(e[d] > 0, "the extent of an array or array_view must be positive in every dimension");
    words *= static_cast<std::uint64_t>(e[d]);
    __require(words <= 0x7FFFFFFFull, "an array or array_view holds at most 2^31 - 1 4-byte words (8 GiB)");
  }
}
template<int _Np>
void __require_extent(const extent<_Np>&, int) restrict(amp) {}
template<int _Np>
void __require_section(const extent<_Np>& base, const index<_Np>& origin, const extent<_Np>& ext) restrict(cpu) {
  for(int d = 0; d < _Np; ++d)
    __require(origin[d] >= 0 && ext[d] > 0 && ext[d] <= base[d] - origin[d], "section: the section lies outside the view");
}
template<int _Np>
void __require_section(const extent<_Np>&, const index<_Np>&, const extent<_Np>&) restrict(amp) {}
template<int _Np>
void __require_origin(const extent<_Np>& base, const index<_Np>& origin) restrict(cpu) {
  for(int d = 0; d < _Np; ++d)
    __require(origin[d] >= 0 && origin[d] < base[d], "section: the section lies outside the view");
}
template<int _Np>
void __require_origin(const extent<_Np>&, const index<_Np>&) restrict(amp) {}
inline int __container_extent(size_t n) restrict(cpu) {
  __require(n <= 0x7FFFFFFFu, "array_view: the container has more than 2^31 - 1 elements");
  return static_cast<int>(n);
}
inline void __require_projection(bool ok) restrict(cpu) {
  __require(ok, "the projection index lies outside the view");
}
inline void __require_projection(bool) restrict(amp) {}

inline bool __writes(access_type type) restrict(cpu) {
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  return (type & access_type_write) != 0 || type == access_type_auto;
}

// NOLINTNEXTLINE(misc-const-correctness): written through __atomic_store.
__declspec(noinline) inline void __host_access_call(otoha_view v, const otoha_copy_run* runs, size_t count, otoha_host_flag flags, otoha_view_state* state)
    restrict(cpu) {
  otoha_error err{};
  otoha_view_state got = otoha_view_state::none;
  if(otoha_view_host_access(v, runs, count, flags, (state != nullptr) ? &got : nullptr, &err) != 0)
    __throw(err);
  if(state != nullptr)
    __atomic_store(state, &got, __ATOMIC_RELAXED);
}
__forceinline void __host_access(otoha_view v, bool write, otoha_host_flag flags) restrict(cpu) {
  const otoha_ready need = (write ? otoha_ready::read | otoha_ready::write : otoha_ready::read) |
                           ((flags & otoha_host_flag::array) != otoha_host_flag::none ? otoha_ready::array : otoha_ready::none);
  if((flags & ~otoha_host_flag::array) == otoha_host_flag::none) {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    const auto* const head = reinterpret_cast<const otoha_view_head*>(v);
    if((static_cast<otoha_ready>(__atomic_load_n(&head->ready, __ATOMIC_ACQUIRE)) & need) == need)
      return;
  }
  __host_access_call(v, nullptr, 0, flags | (write ? otoha_host_flag::write : otoha_host_flag::none), nullptr);
}

inline void __require_source(bool ok) restrict(cpu) {
  __require(ok, "array: the array was moved from");
}
inline void __require_source(bool) restrict(amp) {}

template<typename It, typename _Tp>
concept __contiguous_of = std::contiguous_iterator<It> && std::same_as<std::iter_value_t<It>, _Tp> && std::is_trivially_copyable_v<_Tp>;

// T need not have a default constructor: __push makes the elements, or the runtime writes them.
template<typename _Tp>
class __elements {
 public:
  explicit __elements(size_t n) restrict(cpu) : __m_p(static_cast<_Tp*>(::operator new(n * sizeof(_Tp), std::align_val_t(alignof(_Tp))))) {}
  __elements(const __elements&) = delete;
  __elements& operator=(const __elements&) = delete;
  ~__elements() {
    for(size_t i = 0; i < __m_pushed; ++i)
      __m_p[i].~_Tp();
    ::operator delete(__m_p, std::align_val_t(alignof(_Tp)));
  }
  template<typename _Up>
  void __push(_Up&& x) restrict(cpu) {
    ::new(static_cast<void*>(__m_p + __m_pushed)) _Tp(std::forward<_Up>(x));
    ++__m_pushed;
  }
  _Tp* __data() const restrict(cpu) { return __m_p; }

 private:
  _Tp* __m_p;
  size_t __m_pushed = 0;
};
inline bool __host_home(otoha_view v) restrict(cpu) {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return reinterpret_cast<const otoha_view_head*>(v)->host_home != 0;
}

template<int _Np, typename _Fp>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
void __for_each_index(const extent<_Np>& e, _Fp&& f) restrict(cpu) {
  if(e.size() == 0)
    return;
  index<_Np> i;
  for(;;) {
    f(i);
    int d = _Np - 1;
    while(d >= 0 && ++i[d] == e[d])
      i[d--] = 0;
    if(d < 0)
      return;
  }
}

} // namespace details

template<typename _Tp, int _Np>
class [[clang::amp_resource]] array_view {
  static_assert(sizeof(_Tp) % 4 == 0, "array_view element size must be a multiple of 4 bytes");
  using __elem = std::remove_const_t<_Tp>;
  template<typename, int>
  friend class array_view;
  template<typename, int>
  friend class array;

 public:
  static const int rank = _Np;
  using value_type = _Tp;

  // NOLINTNEXTLINE(*-explicit-constructor)
  array_view(array<__elem, _Np>& a) restrict(amp, cpu) { a.__to_view(*this); }
  // NOLINTNEXTLINE(*-explicit-constructor)
  array_view(const array<__elem, _Np>& a) restrict(amp, cpu)
  requires std::is_const_v<_Tp>
  {
    a.__to_view(*this);
  }
  array_view(const Concurrency::extent<_Np>& e, value_type* src) restrict(cpu) { __init(e, src); }
  array_view(const Concurrency::extent<_Np>& e, value_type* src) restrict(amp) : __m_data(src) { __set_shape(e); }
  template<details::__container_of<_Tp> Container>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  array_view(const Concurrency::extent<_Np>& e, Container&& src) restrict(cpu) {
    details::__require_extent(e, static_cast<int>(sizeof(_Tp) / 4));
    details::__require(static_cast<size_t>(src.size()) >= static_cast<size_t>(e.size()), "array_view: the container has fewer elements than the extent");
    __init(e, src.data());
  }
  explicit array_view(const Concurrency::extent<_Np>& e) restrict(cpu) {
    static_assert(! std::is_const_v<_Tp>, "an array_view without a data source must be writable");
    details::__require_extent(e, static_cast<int>(sizeof(_Tp) / 4));
    void* host = nullptr;
    __set_shape(e);
    otoha_error err{};
    __m_view = otoha_view_create_owned(sizeof(_Tp) * static_cast<size_t>(e.size()), &host, &err);
    if(__m_view == nullptr)
      details::__throw(err);
    __m_data = static_cast<_Tp*>(host);
    otoha_view_discard(__m_view, nullptr, 0);
  }
  array_view(int e0, value_type* src) restrict(amp, cpu) : array_view(Concurrency::extent<_Np>(e0), src) {}
  array_view(int e0, int e1, value_type* src) restrict(amp, cpu) : array_view(Concurrency::extent<_Np>(e0, e1), src) {}
  array_view(int e0, int e1, int e2, value_type* src) restrict(amp, cpu) : array_view(Concurrency::extent<_Np>(e0, e1, e2), src) {}
  template<details::__container_of<_Tp> Container>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  array_view(int e0, Container&& src) restrict(cpu) : array_view(Concurrency::extent<_Np>(e0), src) {}
  template<details::__container_of<_Tp> Container>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  array_view(int e0, int e1, Container&& src) restrict(cpu) : array_view(Concurrency::extent<_Np>(e0, e1), src) {}
  template<details::__container_of<_Tp> Container>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  array_view(int e0, int e1, int e2, Container&& src) restrict(cpu) : array_view(Concurrency::extent<_Np>(e0, e1, e2), src) {}
  explicit array_view(int e0) restrict(cpu) : array_view(Concurrency::extent<_Np>(e0)) {}
  explicit array_view(int e0, int e1) restrict(cpu) : array_view(Concurrency::extent<_Np>(e0, e1)) {}
  explicit array_view(int e0, int e1, int e2) restrict(cpu) : array_view(Concurrency::extent<_Np>(e0, e1, e2)) {}
  template<details::__container_of<_Tp> Container>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  explicit array_view(Container&& src) restrict(cpu) : array_view(Concurrency::extent<_Np>(details::__container_extent(src.size())), src.data()) {}
  template<int Size>
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  explicit array_view(value_type (&src)[Size]) restrict(amp, cpu) : array_view(Concurrency::extent<_Np>(Size), src) {}

  array_view(const array_view& o) restrict(amp, cpu) { __copy(o); }
  template<typename _Up>
  requires (std::same_as<const _Up, _Tp> && ! std::same_as<_Up, _Tp>)
  // NOLINTNEXTLINE(*-explicit-constructor)
  array_view(const array_view<_Up, _Np>& o) restrict(amp, cpu) {
    __copy(o);
  }
  array_view& operator=(const array_view& o) restrict(amp, cpu) {
    if(this != &o) {
      __release();
      __copy(o);
    }
    return *this;
  }
  ~array_view() restrict(amp, cpu) { __release(); }

  void copy_to(array<__elem, _Np>& dest) const restrict(cpu);
  void copy_to(const array_view<__elem, _Np>& dest) const restrict(cpu);

  Concurrency::extent<_Np> get_extent() const restrict(amp, cpu) { return Concurrency::extent<_Np>(__m_extent); }
  __declspec(property(get = get_extent)) Concurrency::extent<_Np> extent;
  accelerator_view get_source_accelerator_view() const restrict(cpu) {
    accelerator_view av = accelerator_view::__adopt(otoha_view_get_av(__m_view));
    if(av.__m_impl != nullptr)
      return av;
    if(otoha_view_owned(__m_view) != 0)
      throw runtime_exception("array_view: no data source", ::Concurrency::details::__e_invalidarg);
    return accelerator(accelerator::cpu_accelerator).default_view;
  }
  __declspec(property(get = get_source_accelerator_view)) accelerator_view source_accelerator_view;

  _Tp& operator[](const index<_Np>& i) const restrict(amp) { return __m_data[__linear(i)]; }
  __forceinline _Tp& operator[](const index<_Np>& i) const restrict(cpu) {
    __host_access(! std::is_const_v<_Tp>);
    return __m_data[__linear(i)];
  }
  // No implicit synchronization to the host.
  _Tp& get_ref(const index<_Np>& i) const restrict(amp, cpu) { return __m_data[__linear(i)]; }
  __forceinline _Tp& operator()(const index<_Np>& i) const restrict(amp, cpu) { return (*this)[i]; }
  __forceinline _Tp& operator()(int i0, int i1) const restrict(amp, cpu) { return (*this)[index<_Np>(i0, i1)]; }
  __forceinline _Tp& operator()(int i0, int i1, int i2) const restrict(amp, cpu) { return (*this)[index<_Np>(i0, i1, i2)]; }

  decltype(auto) operator[](int i) const restrict(amp) {
    if constexpr(_Np == 1)
      return __m_data[i];
    else
      return __project(i);
  }
  __forceinline decltype(auto) operator[](int i) const restrict(cpu) {
    if constexpr(_Np == 1) {
      __host_access(! std::is_const_v<_Tp>);
      return __m_data[i];
    }
    else {
      return __project(i);
    }
  }
  __forceinline decltype(auto) operator()(int i) const restrict(amp, cpu) { return (*this)[i]; }

  array_view section(const index<_Np>& origin, const Concurrency::extent<_Np>& ext) const restrict(amp, cpu) {
    details::__require_section(get_extent(), origin, ext);
    array_view r(*this);
    const int off = __linear(origin);
#pragma unroll
    for(int d = 0; d < _Np; ++d)
      r.__m_extent[d] = ext[d];
    r.__m_data += off;
    r.__m_offset += off * __words;
    return r;
  }
  array_view section(const index<_Np>& origin) const restrict(amp, cpu) {
    details::__require_origin(get_extent(), origin);
    Concurrency::extent<_Np> ext;
#pragma unroll
    for(int d = 0; d < _Np; ++d)
      ext[d] = __m_extent[d] - origin[d];
    return section(origin, ext);
  }
  array_view section(const Concurrency::extent<_Np>& ext) const restrict(amp, cpu) { return section(index<_Np>(), ext); }
  array_view section(int i0, int e0) const restrict(amp, cpu) { return section(index<_Np>(i0), Concurrency::extent<_Np>(e0)); }
  array_view section(int i0, int i1, int e0, int e1) const restrict(amp, cpu) { return section(index<_Np>(i0, i1), Concurrency::extent<_Np>(e0, e1)); }
  array_view section(int i0, int i1, int i2, int e0, int e1, int e2) const restrict(amp, cpu) {
    return section(index<_Np>(i0, i1, i2), Concurrency::extent<_Np>(e0, e1, e2));
  }

  template<typename _Up>
  array_view<std::conditional_t<std::is_const_v<_Tp>, const _Up, _Up>, 1> reinterpret_as() const restrict(amp, cpu) {
    static_assert(_Np == 1, "reinterpret_as requires an array_view of rank 1");
    using __r = std::conditional_t<std::is_const_v<_Tp>, const _Up, _Up>;
    // extent * sizeof(T) / sizeof(U) in lowest terms: the byte count of a view from 2 GiB on is
    // no int.
    constexpr int common = details::__gcd(static_cast<int>(sizeof(_Tp)), static_cast<int>(sizeof(_Up)));
    constexpr int mul = static_cast<int>(sizeof(_Tp)) / common;
    constexpr int div = static_cast<int>(sizeof(_Up)) / common;
    details::__require_reinterpret(__m_extent[0] % div == 0 && __m_extent[0] / div <= 0x7fffffff / mul);
    array_view<__r, 1> r;
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    r.__m_data = reinterpret_cast<__r*>(__m_data);
    r.__m_offset = __m_offset;
    r.__m_extent[0] = __m_extent[0] / div * mul;
    r.__m_stride[0] = 1;
    r.__m_view = __m_view;
    r.__retain();
    r.__copy_state(*this);
    return r;
  }
  template<int _Kp>
  array_view<_Tp, _Kp> view_as(const Concurrency::extent<_Kp>& ext) const restrict(amp, cpu) {
    static_assert(_Np == 1, "view_as requires an array_view of rank 1");
    details::__require_extent(ext, static_cast<int>(sizeof(_Tp) / 4));
    details::__require_view_as(ext.size() <= get_extent().size());
    array_view<_Tp, _Kp> r;
    r.__m_data = __m_data;
    r.__m_offset = __m_offset;
    r.__set_shape(ext);
    r.__m_view = __m_view;
    r.__retain();
    r.__copy_state(*this);
    return r;
  }

  _Tp* data() const restrict(amp) {
    static_assert(_Np == 1, "data() requires an array_view of rank 1");
    return __m_data;
  }
  __forceinline _Tp* data() const restrict(cpu) {
    static_assert(_Np == 1, "data() requires an array_view of rank 1");
    __host_access(! std::is_const_v<_Tp>);
    return __m_data;
  }

  void synchronize(access_type type = access_type_read) const restrict(cpu) {
    const std::vector<otoha_copy_run> part = __part();
    otoha_error err{};
    if(otoha_view_synchronize(__m_view, part.empty() ? nullptr : part.data(), part.size(), ! std::is_const_v<_Tp> && details::__writes(type), &err))
      details::__throw(err);
  }
  completion_future synchronize_async(access_type type = access_type_read) const restrict(cpu);
  void synchronize_to(const accelerator_view& av, access_type type = access_type_read) const restrict(cpu) {
    const std::vector<otoha_copy_run> part = __part();
    otoha_error err{};
    if(otoha_view_sync_to(__m_view, av.__m_impl, part.empty() ? nullptr : part.data(), part.size(), ! std::is_const_v<_Tp> && details::__writes(type), &err))
      details::__throw(err);
  }
  completion_future synchronize_to_async(const accelerator_view& av, access_type type = access_type_read) const restrict(cpu);
  void refresh() const restrict(cpu) {
    std::vector<otoha_copy_run> runs;
    if(! __is_whole())
      runs = __runs_to(*this);
    otoha_error err{};
    if(otoha_view_refresh(__m_view, __is_whole() ? nullptr : runs.data(), runs.size(), &err))
      details::__throw(err);
  }
  void __commit() const restrict(cpu) {
    otoha_error err{};
    if(otoha_view_commit(__m_view, &err) != 0)
      details::__throw(err);
  }
  void discard_data() const restrict(cpu) {
    static_assert(! std::is_const_v<_Tp>, "an array_view<const T> has no discard_data");
    const std::vector<otoha_copy_run> part = __part();
    otoha_view_discard(__m_view, part.empty() ? nullptr : part.data(), part.size());
  }

  std::vector<otoha_copy_run> __runs_to(const int* strides, size_t first) const restrict(cpu) {
    std::vector<otoha_copy_run> runs;
    const size_t row = static_cast<size_t>(__m_extent[_Np - 1]) * sizeof(_Tp);
    const unsigned rows = (row != 0u) ? get_extent().size() / static_cast<unsigned>(__m_extent[_Np - 1]) : 0;
    std::array<int, _Np> i{};
    for(unsigned r = 0; r < rows; ++r) {
      size_t s = 0;
      size_t d = 0;
      for(int k = 0; k < _Np - 1; ++k) {
        s += static_cast<size_t>(i[k]) * __m_stride[k];
        d += static_cast<size_t>(i[k]) * strides[k];
      }
      s = (s * sizeof(_Tp)) + (static_cast<size_t>(__m_offset) * 4);
      d = (d * sizeof(_Tp)) + first;
      if(! runs.empty() && runs.back().src + runs.back().bytes == s && runs.back().dst + runs.back().bytes == d)
        runs.back().bytes += row;
      else
        runs.push_back({.src = s, .dst = d, .bytes = row});
      for(int k = _Np - 2; k >= 0 && ++i[k] == __m_extent[k]; --k)
        i[k] = 0;
    }
    return runs;
  }
  template<typename _Up>
  std::vector<otoha_copy_run> __runs_to(const array_view<_Up, _Np>& dest) const restrict(cpu) {
    return __runs_to(dest.__m_stride, static_cast<size_t>(dest.__m_offset) * 4);
  }
  std::vector<otoha_copy_run> __part() const restrict(cpu) {
    std::vector<otoha_copy_run> runs;
    if(! __is_whole()) {
      runs = __runs_to_packed();
      for(otoha_copy_run& r : runs)
        std::swap(r.src, r.dst);
    }
    return runs;
  }
  std::vector<otoha_copy_run> __runs_to_packed() const restrict(cpu) {
    std::array<int, _Np> strides{};
    int stride = 1;
    for(int d = _Np - 1; d >= 0; --d) {
      strides[d] = stride;
      stride *= __m_extent[d];
    }
    return __runs_to(strides.data(), 0);
  }
  template<typename _Up>
  void __copy_to(const array_view<_Up, _Np>& dest) const restrict(cpu) {
    const std::vector<otoha_copy_run> runs = __runs_to(dest);
    otoha_error err{};
    if(otoha_view_copy(__m_view, dest.__m_view, runs.data(), runs.size(), &err))
      details::__throw(err);
  }
  void __write(const __elem* from) const restrict(cpu) {
    std::vector<otoha_copy_run> runs = __runs_to_packed();
    for(otoha_copy_run& r : runs)
      std::swap(r.src, r.dst);
    otoha_error err{};
    if(otoha_view_write(__m_view, from, runs.data(), runs.size(), &err))
      details::__throw(err);
  }
  void __read(__elem* to) const restrict(cpu) {
    const std::vector<otoha_copy_run> runs = __runs_to_packed();
    otoha_error err{};
    if(otoha_view_read(__m_view, to, runs.data(), runs.size(), &err))
      details::__throw(err);
  }
  // Copies by element access (get_ref) begin with __host_read or __host_write and end with
  // __commit.
  bool __is_host_home() const restrict(cpu) { return details::__host_home(__m_view); }
  void __host_read() const restrict(cpu) { __host_access(false); }
  void __host_write() const restrict(cpu) { __host_access(true); }

  // Kernel binding hooks (see nanoha's clang/lib/CodeGen/CGAMP.cpp).
  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) {
    auto* av = static_cast<array_view*>(self);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    av->__m_data = reinterpret_cast<_Tp*>(static_cast<int*>(__nanoha_dxbc_buffer_ptr(slot)) + av->__m_offset);
  }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) {
    const auto* const v = static_cast<const array_view*>(self);
    const std::vector<otoha_copy_run> part = v->__m_view ? v->__part() : std::vector<otoha_copy_run>();
    otoha_bind_buffer(ctx, v->__m_view, part.empty() ? nullptr : part.data(), part.size(), otoha_bind_kind::array_view);
  }

 private:
  array_view() restrict(amp, cpu) = default;

  void __set_shape(const Concurrency::extent<_Np>& e) restrict(amp, cpu) {
    int stride = 1;
#pragma unroll
    for(int d = _Np - 1; d >= 0; --d) {
      __m_extent[d] = e[d];
      __m_stride[d] = stride;
      stride *= e[d];
    }
  }
  void __init(const Concurrency::extent<_Np>& e, value_type* src) restrict(cpu) {
    details::__require_extent(e, static_cast<int>(sizeof(_Tp) / 4));
    __m_data = src;
    __m_offset = 0;
    __set_shape(e);
    otoha_error err{};
    __m_view = otoha_view_create(const_cast<__elem*>(src), sizeof(_Tp) * static_cast<size_t>(e.size()), &err);
    if(__m_view == nullptr)
      details::__throw(err);
  }

  template<typename _Up>
  void __copy(const array_view<_Up, _Np>& o) restrict(amp, cpu) {
    __m_data = o.__m_data;
    __m_offset = o.__m_offset;
#pragma unroll
    for(int d = 0; d < _Np; ++d) {
      __m_extent[d] = o.__m_extent[d];
      __m_stride[d] = o.__m_stride[d];
    }
    __m_view = o.__m_view;
    __retain();
    __copy_state(o);
  }
  // What is ready for the part of o is for a part of it.
  template<typename _Up, int _Kp>
  void __copy_state(const array_view<_Up, _Kp>& o) restrict(cpu) {
    __atomic_load(&o.__m_state, &__m_state, __ATOMIC_RELAXED);
  }
  template<typename _Up, int _Kp>
  void __copy_state(const array_view<_Up, _Kp>&) restrict(amp) {}

  int __linear(const index<_Np>& i) const restrict(amp, cpu) {
    int lin = i[_Np - 1];
#pragma unroll
    for(int d = 0; d < _Np - 1; ++d)
      lin += i[d] * __m_stride[d];
    return lin;
  }

  array_view<_Tp, (_Np > 1 ? _Np - 1 : 1)> __project(int i) const restrict(amp, cpu) {
    details::__require_projection(i >= 0 && i < __m_extent[0]);
    array_view<_Tp, (_Np > 1 ? _Np - 1 : 1)> r;
    r.__m_data = __m_data + (i * __m_stride[0]);
    r.__m_offset = __m_offset + (i * __m_stride[0] * __words);
#pragma unroll
    for(int d = 1; d < _Np; ++d) {
      r.__m_extent[d - 1] = __m_extent[d];
      r.__m_stride[d - 1] = __m_stride[d];
    }
    r.__m_view = __m_view;
    r.__retain();
    r.__copy_state(*this);
    return r;
  }

  bool __is_whole() const restrict(cpu) {
    if(__m_offset != 0)
      return false;
    int stride = 1;
    for(int d = _Np - 1; d >= 0; --d) {
      if(__m_stride[d] != stride)
        return false;
      stride *= __m_extent[d];
    }
    return static_cast<size_t>(stride) * sizeof(_Tp) == otoha_view_bytes(__m_view);
  }

  void __retain() restrict(cpu) { otoha_view_retain(__m_view); }
  void __retain() restrict(amp) {}
  void __release() restrict(cpu) { otoha_view_release(__m_view); }
  void __release() restrict(amp) {}
  __forceinline void __host_access(bool write) const restrict(cpu) {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    const auto ready = static_cast<otoha_view_state>(__atomic_load_n(&reinterpret_cast<const otoha_view_head*>(__m_view)->ready, __ATOMIC_ACQUIRE));
    otoha_view_state state = otoha_view_state::none;
    __atomic_load(&__m_state, &state, __ATOMIC_RELAXED);
    if((write ? state : state & ~otoha_view_state::read_only) == ready)
      return;
    __host_access_part(write);
  }
  // ready is loaded before ready_span: what lies in the span is ready as of that load.
  __declspec(noinline) void __host_access_part(bool write) const restrict(cpu) {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    const auto* const head = reinterpret_cast<const otoha_view_head*>(__m_view);
    const auto ready = static_cast<otoha_view_state>(__atomic_load_n(&head->ready, __ATOMIC_ACQUIRE));
    const std::uint64_t span = __atomic_load_n(&head->ready_span[write], __ATOMIC_ACQUIRE);
    std::int64_t last = __m_extent[_Np - 1] - 1;
    for(int d = 0; d < _Np - 1; ++d)
      last += static_cast<std::int64_t>(__m_extent[d] - 1) * __m_stride[d];
    const std::int64_t first = __m_offset;
    if(last >= 0 && std::cmp_less_equal(span >> 32u, first) && std::cmp_less_equal(first + ((last + 1) * __words), span & 0xffffffffu)) {
      otoha_view_state state = write ? ready : ready | otoha_view_state::read_only;
      __atomic_store(&__m_state, &state, __ATOMIC_RELAXED);
      return;
    }
    const std::vector<otoha_copy_run> part = __part();
    details::__host_access_call(__m_view, part.empty() ? nullptr : part.data(), part.size(), write ? otoha_host_flag::write : otoha_host_flag::none, &__m_state);
  }

  static constexpr int __words = static_cast<int>(sizeof(_Tp) / 4);

  _Tp* __m_data = nullptr;
  int __m_offset = 0;
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_extent[_Np] = {};
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_stride[_Np] = {}; // __m_stride[N - 1] is always 1
  otoha_view __m_view = nullptr;
  mutable otoha_view_state __m_state = otoha_view_state::none;
};

namespace details {
template<typename It, typename _Tp, int _Np>
void __copy_in(It first, const array_view<_Tp, _Np>& dest);
template<typename It, typename _Tp>
void __fill_front(It first, It last, const array_view<_Tp, 1>& dest);
} // namespace details

template<typename _Tp, int _Np>
class [[clang::amp_resource]] array {
  static_assert(sizeof(_Tp) % 4 == 0, "array element size must be a multiple of 4 bytes");
  static_assert(! std::is_const_v<_Tp>, "array element type must not be const");
  template<typename, int>
  friend class array_view;
  using __av = Concurrency::accelerator_view;
  using __ext = Concurrency::extent<_Np>;

 public:
  static const int rank = _Np;
  using value_type = _Tp;

  explicit array(const __ext& e) restrict(cpu) : array(e, details::__default_view()) {}
  explicit array(int e0) restrict(cpu) : array(__ext(e0)) {}
  array(int e0, int e1) restrict(cpu) : array(__ext(e0, e1)) {}
  array(int e0, int e1, int e2) restrict(cpu) : array(__ext(e0, e1, e2)) {}
  array(const __ext& e, __av av, access_type cpu_access_type = access_type_auto) restrict(cpu) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    if(cpu_access_type != access_type_auto && ((cpu_access_type & access_type_read_write) != 0) &&
       (otoha_av_caps(av.__m_impl) & otoha_cap::shared_memory) == otoha_cap::none)
      throw unsupported_feature("array: CPU access needs an accelerator that supports cpu_shared_memory");
    auto* const acc = otoha_av_accelerator(av.__m_impl);
    __m_cpu_access = cpu_access_type != access_type_auto ? cpu_access_type : static_cast<access_type>(otoha_accel_default_cpu_access(acc, 0));
    otoha_accel_info info{};
    otoha_accel_get_info(acc, &info);
    if(info.is_cpu != 0) // its memory is the host's, whatever the array asks for
      __m_cpu_access = access_type_read_write;
    __init(e, av);
    if(cpu_access_type == access_type_auto) // the default is used by an array that exists
      otoha_accel_default_cpu_access(acc, 1);
  }
  array(int e0, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0), av, t) {}
  array(int e0, int e1, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0, e1), av, t) {}
  array(int e0, int e1, int e2, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0, e1, e2), av, t) {}
  // NOLINTNEXTLINE(performance-unnecessary-value-param,cppcoreguidelines-prefer-member-initializer)
  array(const __ext& e, __av av, __av associated_av) restrict(cpu) : array(e, av) { __m_associated = associated_av; }
  array(int e0, __av av, __av associated_av) restrict(cpu) : array(__ext(e0), av, associated_av) {}
  array(int e0, int e1, __av av, __av associated_av) restrict(cpu) : array(__ext(e0, e1), av, associated_av) {}
  array(int e0, int e1, int e2, __av av, __av associated_av) restrict(cpu) : array(__ext(e0, e1, e2), av, associated_av) {}

  template<details::__iterator It>
  array(const __ext& e, It first) restrict(cpu) : array(e) {
    __fill(first);
  }
  template<details::__iterator It>
  array(const __ext& e, It first, It last) restrict(cpu) : array(e) {
    __fill(first, last);
  }
  template<details::__iterator It>
  array(const __ext& e, It first, __av av, access_type t = access_type_auto) restrict(cpu) : array(e, av, t) {
    __fill(first);
  }
  template<details::__iterator It>
  array(const __ext& e, It first, It last, __av av, access_type t = access_type_auto) restrict(cpu) : array(e, av, t) {
    __fill(first, last);
  }
  template<details::__iterator It>
  array(const __ext& e, It first, __av av, __av associated_av) restrict(cpu) : array(e, av, associated_av) {
    __fill(first);
  }
  template<details::__iterator It>
  array(const __ext& e, It first, It last, __av av, __av associated_av) restrict(cpu) : array(e, av, associated_av) {
    __fill(first, last);
  }
  template<details::__iterator It>
  array(int e0, It first) restrict(cpu) : array(__ext(e0), first) {}
  template<details::__iterator It>
  array(int e0, It first, It last) restrict(cpu) : array(__ext(e0), first, last) {}
  template<details::__iterator It>
  array(int e0, It first, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0), first, av, t) {}
  template<details::__iterator It>
  array(int e0, It first, It last, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0), first, last, av, t) {}
  template<details::__iterator It>
  array(int e0, It first, __av av, __av associated_av) restrict(cpu) : array(__ext(e0), first, av, associated_av) {}
  template<details::__iterator It>
  array(int e0, It first, It last, __av av, __av associated_av) restrict(cpu) : array(__ext(e0), first, last, av, associated_av) {}
  template<details::__iterator It>
  array(int e0, int e1, It first) restrict(cpu) : array(__ext(e0, e1), first) {}
  template<details::__iterator It>
  array(int e0, int e1, It first, It last) restrict(cpu) : array(__ext(e0, e1), first, last) {}
  template<details::__iterator It>
  array(int e0, int e1, It first, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0, e1), first, av, t) {}
  template<details::__iterator It>
  array(int e0, int e1, It first, It last, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0, e1), first, last, av, t) {}
  template<details::__iterator It>
  array(int e0, int e1, It first, __av av, __av associated_av) restrict(cpu) : array(__ext(e0, e1), first, av, associated_av) {}
  template<details::__iterator It>
  array(int e0, int e1, It first, It last, __av av, __av associated_av) restrict(cpu) : array(__ext(e0, e1), first, last, av, associated_av) {}
  template<details::__iterator It>
  array(int e0, int e1, int e2, It first) restrict(cpu) : array(__ext(e0, e1, e2), first) {}
  template<details::__iterator It>
  array(int e0, int e1, int e2, It first, It last) restrict(cpu) : array(__ext(e0, e1, e2), first, last) {}
  template<details::__iterator It>
  array(int e0, int e1, int e2, It first, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0, e1, e2), first, av, t) {}
  template<details::__iterator It>
  array(int e0, int e1, int e2, It first, It last, __av av, access_type t = access_type_auto) restrict(cpu) : array(__ext(e0, e1, e2), first, last, av, t) {}
  template<details::__iterator It>
  array(int e0, int e1, int e2, It first, __av av, __av associated_av) restrict(cpu) : array(__ext(e0, e1, e2), first, av, associated_av) {}
  template<details::__iterator It>
  array(int e0, int e1, int e2, It first, It last, __av av, __av associated_av) restrict(cpu) : array(__ext(e0, e1, e2), first, last, av, associated_av) {}

  explicit array(const array_view<const _Tp, _Np>& src) restrict(cpu) : array(src.get_extent()) { __assign(src); }
  array(const array_view<const _Tp, _Np>& src, __av av, access_type t = access_type_auto) restrict(cpu) : array(src.get_extent(), av, t) { __assign(src); }
  array(const array_view<const _Tp, _Np>& src, __av av, __av associated_av) restrict(cpu) : array(src.get_extent(), av, associated_av) { __assign(src); }

  array(const array& o) restrict(cpu) : array(o.get_extent(), o.get_accelerator_view(), o.__m_cpu_access) {
    // NOLINTNEXTLINE(cppcoreguidelines-prefer-member-initializer)
    __m_associated = o.__m_associated;
    __assign(array_view<const _Tp, _Np>(o));
  }
  array(array&& o) restrict(cpu) noexcept { __steal(o); }
  array& operator=(const array& o) restrict(cpu) {
    if(this != &o) {
      array tmp(o);
      __release_view();
      __steal(tmp);
    }
    return *this;
  }
  array& operator=(array&& o) restrict(cpu) noexcept {
    if(this != &o) {
      __release_view();
      __steal(o);
    }
    return *this;
  }
  array& operator=(const array_view<const _Tp, _Np>& src) restrict(cpu) {
    __assign(src);
    return *this;
  }
  ~array() restrict(amp, cpu) { __release(); }

  _Tp& operator[](const index<_Np>& i) restrict(amp) { return __m_data[__linear(i)]; }
  const _Tp& operator[](const index<_Np>& i) const restrict(amp) { return __m_data[__linear(i)]; }
  __forceinline _Tp& operator[](const index<_Np>& i) restrict(cpu) {
    __cpu_element_access();
    __host_access(true, otoha_host_flag::array);
    return __m_data[__linear(i)];
  }
  __forceinline const _Tp& operator[](const index<_Np>& i) const restrict(cpu) {
    __cpu_element_access();
    __host_access(false, otoha_host_flag::array);
    return __m_data[__linear(i)];
  }
  __forceinline _Tp& operator()(const index<_Np>& i) restrict(amp, cpu) { return (*this)[i]; }
  __forceinline const _Tp& operator()(const index<_Np>& i) const restrict(amp, cpu) { return (*this)[i]; }
  __forceinline _Tp& operator()(int i0, int i1) restrict(amp, cpu) { return (*this)[index<_Np>(i0, i1)]; }
  __forceinline const _Tp& operator()(int i0, int i1) const restrict(amp, cpu) { return (*this)[index<_Np>(i0, i1)]; }
  __forceinline _Tp& operator()(int i0, int i1, int i2) restrict(amp, cpu) { return (*this)[index<_Np>(i0, i1, i2)]; }
  __forceinline const _Tp& operator()(int i0, int i1, int i2) const restrict(amp, cpu) { return (*this)[index<_Np>(i0, i1, i2)]; }
  __forceinline decltype(auto) operator[](int i) restrict(amp, cpu) {
    if constexpr(_Np == 1)
      return (*this)[index<1>(i)];
    else
      return array_view<_Tp, _Np>(*this)[i];
  }
  __forceinline decltype(auto) operator[](int i) const restrict(amp, cpu) {
    if constexpr(_Np == 1)
      return (*this)[index<1>(i)];
    else
      return array_view<const _Tp, _Np>(*this)[i];
  }
  __forceinline decltype(auto) operator()(int i) restrict(amp, cpu) { return (*this)[i]; }
  __forceinline decltype(auto) operator()(int i) const restrict(amp, cpu) { return (*this)[i]; }

  array_view<_Tp, _Np> section(const index<_Np>& origin, const __ext& ext) restrict(amp, cpu) { return array_view<_Tp, _Np>(*this).section(origin, ext); }
  array_view<const _Tp, _Np> section(const index<_Np>& origin, const __ext& ext) const restrict(amp, cpu) {
    return array_view<const _Tp, _Np>(*this).section(origin, ext);
  }
  array_view<_Tp, _Np> section(const index<_Np>& origin) restrict(amp, cpu) { return array_view<_Tp, _Np>(*this).section(origin); }
  array_view<const _Tp, _Np> section(const index<_Np>& origin) const restrict(amp, cpu) { return array_view<const _Tp, _Np>(*this).section(origin); }
  array_view<_Tp, _Np> section(const __ext& ext) restrict(amp, cpu) { return array_view<_Tp, _Np>(*this).section(ext); }
  array_view<const _Tp, _Np> section(const __ext& ext) const restrict(amp, cpu) { return array_view<const _Tp, _Np>(*this).section(ext); }
  array_view<_Tp, _Np> section(int i0, int e0) restrict(amp, cpu) { return section(index<_Np>(i0), __ext(e0)); }
  array_view<const _Tp, _Np> section(int i0, int e0) const restrict(amp, cpu) { return section(index<_Np>(i0), __ext(e0)); }
  array_view<_Tp, _Np> section(int i0, int i1, int e0, int e1) restrict(amp, cpu) { return section(index<_Np>(i0, i1), __ext(e0, e1)); }
  array_view<const _Tp, _Np> section(int i0, int i1, int e0, int e1) const restrict(amp, cpu) { return section(index<_Np>(i0, i1), __ext(e0, e1)); }
  array_view<_Tp, _Np> section(int i0, int i1, int i2, int e0, int e1, int e2) restrict(amp, cpu) { return section(index<_Np>(i0, i1, i2), __ext(e0, e1, e2)); }
  array_view<const _Tp, _Np> section(int i0, int i1, int i2, int e0, int e1, int e2) const restrict(amp, cpu) {
    return section(index<_Np>(i0, i1, i2), __ext(e0, e1, e2));
  }

  template<typename _Up>
  array_view<_Up, 1> reinterpret_as() restrict(amp, cpu) {
    return __linear_view<_Tp>().template reinterpret_as<_Up>();
  }
  template<typename _Up>
  array_view<const _Up, 1> reinterpret_as() const restrict(amp, cpu) {
    return __linear_view<const _Tp>().template reinterpret_as<_Up>();
  }
  template<int _Kp>
  array_view<_Tp, _Kp> view_as(const Concurrency::extent<_Kp>& ext) restrict(amp, cpu) {
    return __linear_view<_Tp>().view_as(ext);
  }
  template<int _Kp>
  array_view<const _Tp, _Kp> view_as(const Concurrency::extent<_Kp>& ext) const restrict(amp, cpu) {
    return __linear_view<const _Tp>().view_as(ext);
  }

  __ext get_extent() const restrict(amp, cpu) { return __ext(__m_extent); }
  __declspec(property(get = get_extent)) __ext extent;
  [[nodiscard]] __av get_accelerator_view() const restrict(cpu) { return __av::__adopt(otoha_view_get_av(__handle())); }
  __declspec(property(get = get_accelerator_view)) __av accelerator_view;
  [[nodiscard]] __av get_associated_accelerator_view() const restrict(cpu) { return (__m_associated.__m_impl != nullptr) ? __m_associated : get_accelerator_view(); }
  __declspec(property(get = get_associated_accelerator_view)) __av associated_accelerator_view;
  [[nodiscard]] access_type get_cpu_access_type() const restrict(cpu) { return __m_cpu_access; }
  __declspec(property(get = get_cpu_access_type)) access_type cpu_access_type;

  // Null where the CPU cannot access the array, as in MSVC's C++ AMP (the specification names no
  // error for data()).
  __forceinline _Tp* data() restrict(cpu) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    if((__m_cpu_access & access_type_read_write) == 0)
      return nullptr;
    __host_access(true, otoha_host_flag::array);
    return __m_data;
  }
  __forceinline const _Tp* data() const restrict(cpu) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    if((__m_cpu_access & access_type_read_write) == 0)
      return nullptr;
    __host_access(false, otoha_host_flag::array);
    return __m_data;
  }
  _Tp* data() restrict(amp) { return __m_data; }
  const _Tp* data() const restrict(amp) { return __m_data; }

  // NOLINTNEXTLINE(*-explicit-constructor)
  operator std::vector<_Tp>() const restrict(cpu);

  void copy_to(array& dest) const restrict(cpu);
  void copy_to(const array_view<_Tp, _Np>& dest) const restrict(cpu);

  // Kernel binding hooks (see nanoha's clang/lib/CodeGen/CGAMP.cpp).
  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) { static_cast<array*>(self)->__m_data = static_cast<_Tp*>(__nanoha_dxbc_buffer_ptr(slot)); }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) {
    otoha_bind_buffer(ctx, static_cast<const array*>(self)->__m_view, nullptr, 0, otoha_bind_kind::array);
  }

  [[nodiscard]] otoha_view __handle() const restrict(cpu) {
    details::__require_source(__m_view != nullptr);
    return __m_view;
  }

 private:
  template<typename _Up, int _Mp>
  friend array<_Up, _Mp> direct3d::make_array(const Concurrency::extent<_Mp>&, const Concurrency::accelerator_view&, IUnknown*);
  array() restrict(cpu) = default;
  void __set_extent(const __ext& e) restrict(cpu) {
    int stride = 1;
    for(int d = _Np - 1; d >= 0; --d) {
      __m_extent[d] = e[d];
      __m_stride[d] = stride;
      stride *= e[d];
    }
  }
  void __init(const __ext& e, const __av& av) restrict(cpu) {
    details::__require_extent(e, static_cast<int>(sizeof(_Tp) / 4));
    __set_extent(e);
    void* host = nullptr;
    otoha_error err{};
    __m_view = otoha_view_create_array(av.__m_impl, sizeof(_Tp) * static_cast<size_t>(e.size()), static_cast<int>(__m_cpu_access), &host, &err);
    if(__m_view == nullptr)
      details::__throw(err);
    __m_data = static_cast<_Tp*>(host);
  }
  template<typename It>
  void __fill(It first) restrict(cpu) {
    details::__copy_in(first, array_view<_Tp, _Np>(*this));
  }
  // A range shorter than the array leaves the rest of it as it was made.
  template<typename It>
  void __fill(It first, It last) restrict(cpu) {
    details::__fill_front(first, last, __linear_view<_Tp>());
  }
  void __assign(const array_view<const _Tp, _Np>& src) restrict(cpu);
  void __steal(array& o) restrict(cpu) {
    __m_data = o.__m_data;
    for(int d = 0; d < _Np; ++d) {
      __m_extent[d] = o.__m_extent[d];
      __m_stride[d] = o.__m_stride[d];
    }
    __m_view = o.__m_view;
    // NOLINTNEXTLINE(cppcoreguidelines-prefer-member-initializer)
    __m_associated = o.__m_associated;
    __m_cpu_access = o.__m_cpu_access;
    o.__m_view = nullptr;
  }
  template<typename _Vp>
  void __to_view(_Vp& v) const restrict(amp, cpu) {
    details::__require_source(__m_view != nullptr);
    v.__m_data = __m_data;
    v.__m_offset = 0;
#pragma unroll
    for(int d = 0; d < _Np; ++d) {
      v.__m_extent[d] = __m_extent[d];
      v.__m_stride[d] = __m_stride[d];
    }
    v.__m_view = __m_view;
    v.__retain();
  }
  template<typename _Up>
  array_view<_Up, 1> __linear_view() const restrict(amp, cpu) {
    details::__require_source(__m_view != nullptr);
    array_view<_Up, 1> v;
    v.__m_data = __m_data;
    v.__m_offset = 0;
    v.__m_extent[0] = static_cast<int>(get_extent().size());
    v.__m_stride[0] = 1;
    v.__m_view = __m_view;
    v.__retain();
    return v;
  }
  int __linear(const index<_Np>& i) const restrict(amp, cpu) {
    int lin = i[_Np - 1];
#pragma unroll
    for(int d = 0; d < _Np - 1; ++d)
      lin += i[d] * __m_stride[d];
    return lin;
  }
  __forceinline void __host_access(bool write, otoha_host_flag flags = otoha_host_flag::none) const restrict(cpu) {
    details::__host_access(__handle(), write, flags);
  }
  __forceinline void __cpu_element_access() const restrict(cpu) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    if((__m_cpu_access & access_type_read_write) == 0)
      __no_cpu_access();
  }
  __declspec(noinline) static void __no_cpu_access() restrict(cpu) {
    throw runtime_exception("array: the array is not accessible on the CPU", ::Concurrency::details::__e_accessdenied);
  }
  void __release_view() restrict(cpu) {
    if(__m_view != nullptr)
      otoha_view_release_array(__m_view);
    __m_view = nullptr;
  }
  void __release() restrict(cpu) { __release_view(); }
  void __release() restrict(amp) {}

  _Tp* __m_data = nullptr;
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_extent[_Np] = {};
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_stride[_Np] = {};
  otoha_view __m_view = nullptr;
  __av __m_associated = __av::__adopt(nullptr);
  access_type __m_cpu_access = access_type_read_write;
};

template<typename _Tp, int _Np>
void copy(const array_view<const _Tp, _Np>& src, const array_view<_Tp, _Np>& dest) {
  details::__require(src.get_extent() == dest.get_extent(), "copy: the extents differ");
  src.__copy_to(dest);
}
template<typename _Tp, int _Np>
requires (! std::is_const_v<_Tp>)
void copy(const array_view<_Tp, _Np>& src, const array_view<_Tp, _Np>& dest) {
  copy(array_view<const _Tp, _Np>(src), dest);
}
template<typename _Tp, int _Np>
void copy(const array<_Tp, _Np>& src, array<_Tp, _Np>& dest) {
  copy(array_view<const _Tp, _Np>(src), array_view<_Tp, _Np>(dest));
}
template<typename _Tp, int _Np>
void copy(const array<_Tp, _Np>& src, const array_view<_Tp, _Np>& dest) {
  copy(array_view<const _Tp, _Np>(src), dest);
}
template<typename _Tp, int _Np>
void copy(const array_view<const _Tp, _Np>& src, array<_Tp, _Np>& dest) {
  copy(src, array_view<_Tp, _Np>(dest));
}
template<typename _Tp, int _Np>
void copy(const array_view<_Tp, _Np>& src, array<_Tp, _Np>& dest) {
  copy(array_view<const _Tp, _Np>(src), array_view<_Tp, _Np>(dest));
}

namespace details {
// first is not incremented past the last of the elements (an input iterator would read on).
template<typename It, typename _Tp, int _Np>
void __copy_in(It first, const array_view<_Tp, _Np>& dest) {
  const size_t n = dest.get_extent().size();
  if constexpr(__contiguous_of<It, _Tp>) {
    dest.__write(std::to_address(first));
  }
  else if(dest.__is_host_home()) {
    dest.discard_data();
    dest.__host_write();
    size_t i = 0;
    __for_each_index(dest.get_extent(), [&](const index<_Np>& at) {
      if(i++)
        ++first;
      dest.get_ref(at) = *first;
    });
    dest.__commit();
  }
  else {
    __elements<_Tp> elements(n);
    for(size_t i = 0; i < n; ++i) {
      if(i)
        ++first;
      elements.__push(*first);
    }
    dest.__write(elements.__data());
  }
}
} // namespace details

namespace details {
template<typename It, typename _Tp>
void __fill_front(It first, It last, const array_view<_Tp, 1>& dest) {
  const char* const longer = "array: the iterator range is longer than the array";
  const size_t n = dest.get_extent().size();
  if constexpr(std::is_base_of_v<std::forward_iterator_tag, typename std::iterator_traits<It>::iterator_category>) {
    const auto size = static_cast<size_t>(std::distance(first, last));
    __require(size <= n, longer);
    if(size)
      __copy_in(first, dest.section(0, static_cast<int>(size)));
  }
  else {
    __elements<_Tp> elements(n);
    size_t size = 0;
    for(; first != last; ++first, ++size) {
      __require(size < n, longer);
      elements.__push(*first);
    }
    if(size)
      dest.section(0, static_cast<int>(size)).__write(elements.__data());
  }
}
} // namespace details

template<details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, InputIt last, const array_view<_Tp, _Np>& dest) {
  const char* const mismatch = "copy: the iterator range and the destination differ in size";
  if constexpr(std::is_base_of_v<std::forward_iterator_tag, typename std::iterator_traits<InputIt>::iterator_category>) {
    details::__require(static_cast<size_t>(std::distance(first, last)) == dest.get_extent().size(), mismatch);
    details::__copy_in(first, dest);
  }
  else {
    // Nothing is written from a range of another size, which shows only as it is read.
    const size_t n = dest.get_extent().size();
    details::__elements<_Tp> elements(n);
    for(size_t i = 0; i < n; ++i, ++first) {
      details::__require(first != last, mismatch);
      elements.__push(*first);
    }
    details::__require(first == last, mismatch);
    dest.__write(elements.__data());
  }
}
template<details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, InputIt last, array<_Tp, _Np>& dest) {
  copy(first, last, array_view<_Tp, _Np>(dest));
}
template<details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, const array_view<_Tp, _Np>& dest) {
  details::__copy_in(first, dest);
}
template<details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, array<_Tp, _Np>& dest) {
  copy(first, array_view<_Tp, _Np>(dest));
}

template<typename _Tp, int _Np, details::__iterator OutputIt>
void copy(const array_view<_Tp, _Np>& src, OutputIt dest) {
  using __e = std::remove_const_t<_Tp>;
  if constexpr(details::__contiguous_of<OutputIt, __e>) {
    src.__read(std::to_address(dest));
  }
  else if(src.__is_host_home()) {
    src.__host_read();
    details::__for_each_index(src.get_extent(), [&](const index<_Np>& i) { *dest++ = static_cast<const __e&>(src.get_ref(i)); });
    src.__commit();
  }
  else {
    const size_t n = src.get_extent().size();
    const details::__elements<__e> elements(n);
    src.__read(elements.__data());
    for(size_t i = 0; i < n; ++i)
      *dest++ = static_cast<const __e&>(elements.__data()[i]);
  }
}
template<typename _Tp, int _Np, details::__iterator OutputIt>
void copy(const array<_Tp, _Np>& src, OutputIt dest) {
  copy(array_view<const _Tp, _Np>(src), dest);
}

template<typename _Tp, int _Np>
void array_view<_Tp, _Np>::copy_to(array<__elem, _Np>& dest) const restrict(cpu) {
  copy(*this, dest);
}
template<typename _Tp, int _Np>
void array_view<_Tp, _Np>::copy_to(const array_view<__elem, _Np>& dest) const restrict(cpu) {
  copy(*this, dest);
}
template<typename _Tp, int _Np>
void array<_Tp, _Np>::copy_to(array& dest) const restrict(cpu) {
  copy(*this, dest);
}
template<typename _Tp, int _Np>
void array<_Tp, _Np>::copy_to(const array_view<_Tp, _Np>& dest) const restrict(cpu) {
  copy(*this, dest);
}
template<typename _Tp, int _Np>
array<_Tp, _Np>::operator std::vector<_Tp>() const restrict(cpu) {
  std::vector<_Tp> r(get_extent().size());
  copy(*this, r.begin());
  return r;
}
template<typename _Tp, int _Np>
void array<_Tp, _Np>::__assign(const array_view<const _Tp, _Np>& src) restrict(cpu) {
  copy(src, array_view<_Tp, _Np>(*this));
}

namespace direct3d {

template<typename _Tp, int _Np>
array<_Tp, _Np> make_array(const Concurrency::extent<_Np>& ext, const accelerator_view& av, IUnknown* d3d_buffer) {
  ::Concurrency::details::__require_extent(ext, static_cast<int>(sizeof(_Tp) / 4));
  array<_Tp, _Np> a;
  a.__m_cpu_access = access_type_none; // the buffer is the application's (otoha_view_host_access)
  a.__set_extent(ext);
  void* host = nullptr;
  otoha_error err{};
  if(otoha_view_from_buffer(av.__m_impl, d3d_buffer, sizeof(_Tp) * static_cast<size_t>(ext.size()), &host, &a.__m_view, &err))
    ::Concurrency::details::__throw(err);
  a.__m_data = static_cast<_Tp*>(host);
  return a;
}

template<typename _Tp, int _Np>
IUnknown* get_buffer(const array<_Tp, _Np>& a) {
  otoha_error err{};
  void* p = otoha_view_get_buffer(a.__handle(), &err);
  if(! p)
    ::Concurrency::details::__throw(err);
  return static_cast<IUnknown*>(p);
}

} // namespace direct3d

namespace details {
template<typename _Fp>
completion_future __async(_Fp&& f);
} // namespace details

class completion_future {
 public:
  completion_future() = default;

  void get() const { __m_f.get(); }
  [[nodiscard]] bool valid() const { return __m_f.valid(); }
  void wait() const { __m_f.wait(); }
  template<class Rep, class Period>
  std::future_status wait_for(const std::chrono::duration<Rep, Period>& d) const {
    return __m_f.wait_for(d);
  }
  template<class Clock, class Duration>
  std::future_status wait_until(const std::chrono::time_point<Clock, Duration>& t) const {
    return __m_f.wait_until(t);
  }
  // NOLINTNEXTLINE(*-explicit-constructor)
  operator std::shared_future<void>() const { return __m_f; }
  [[nodiscard]] Concurrency::task<void> to_task() const { return __m_task; }
  // f runs on the PPL scheduler, as with MSVC: once the operation has completed, and not where it
  // failed.
  template<typename _Fp>
  void then(const _Fp& f) const {
    __m_task.then(f);
  }

 private:
  template<typename _Fp>
  friend completion_future details::__async(_Fp&& f);
  completion_future(std::shared_future<void> f, Concurrency::task<void> t) : __m_f(std::move(f)), __m_task(std::move(t)) {}

  std::shared_future<void> __m_f;
  Concurrency::task<void> __m_task;
};

namespace details {
// Not std::async, whose future waits for f when its last copy goes: an operation whose
// completion_future is dropped goes on by itself.
// create_task is the last step that can throw: if __async throws, f has not run.
template<typename _Fp>
completion_future __async(_Fp&& f) {
  const auto done = std::make_shared<std::promise<void>>();
  std::shared_future<void> future = done->get_future().share();
  // PPL keeps copies of what it runs after the run: f is in one place, which every copy shares and
  // which is emptied before the operation is complete, so that what f holds (array_views, whose last
  // one puts the data back where it lives) goes first.
  const auto work = std::make_shared<std::optional<std::decay_t<_Fp>>>(std::in_place, std::forward<_Fp>(f));
  const Concurrency::task_completion_event<void> event;
  Concurrency::task<void> task(event);
  // A failure nobody asks to_task() for does not fail the process (PPL fails fast on an
  // exception it holds unobserved).
  task.then([](const Concurrency::task<void>& x) {
    try {
      x.get();
    }
    catch(...) {  // NOLINT(bugprone-empty-catch)
    }
  });
  // The run holds no exception: nothing observes it.
  Concurrency::create_task([work, done, event]() noexcept {
    std::exception_ptr failed;
    try {
      (**work)();
    }
    catch(...) {
      failed = std::current_exception();
    }
    (*work).reset();
    try {
      if(failed) {
        done->set_exception(failed);
        event.set_exception(failed);
      }
      else {
        done->set_value();
        event.set();
      }
    }
    // NOLINTNEXTLINE(bugprone-empty-catch): to_task() does not complete where PPL cannot allocate to complete it
    catch(...) {
    }
  });
  return {std::move(future), std::move(task)};
}
template<typename _Xp>
std::decay_t<_Xp> __async_arg(_Xp&& x) {
  return std::forward<_Xp>(x);
}
template<typename _Tp, int _Np>
array_view<_Tp, _Np> __async_arg(array<_Tp, _Np>& a) {
  return array_view<_Tp, _Np>(a);
}
template<typename _Tp, int _Np>
array_view<const _Tp, _Np> __async_arg(const array<_Tp, _Np>& a) {
  return array_view<const _Tp, _Np>(a);
}
} // namespace details

inline completion_future accelerator_view::create_marker() {
  void* marker = otoha_av_marker(__m_impl);
  try {
    return details::__async([av = *this, marker] { otoha_marker_wait(av.__m_impl, marker); });
  }
  catch(...) {
    otoha_marker_wait(__m_impl, marker); // releases it
    throw;
  }
}

template<typename _Tp, int _Np>
completion_future array_view<_Tp, _Np>::synchronize_async(access_type type) const restrict(cpu) {
  return details::__async([v = *this, type] { v.synchronize(type); });
}
template<typename _Tp, int _Np>
completion_future array_view<_Tp, _Np>::synchronize_to_async(const accelerator_view& av, access_type type) const restrict(cpu) {
  return details::__async([v = *this, av, type] { v.synchronize_to(av, type); });
}

namespace details {
template<typename _Xp>
concept __has_extent = requires(const _Xp& x) { x.get_extent(); };
// The checks of copy(args...) that read and write no data: copy_async makes them at its call (as
// MSVC does), so that a wrong copy throws there. The length of a range of input iterators is known
// only as it is read (by the operation).
template<typename _Sp, typename _Dp>
void __check_copy(const _Sp& src, const _Dp& dest) {
  if constexpr(__has_extent<_Sp> && __has_extent<_Dp>)
    __require(src.get_extent() == dest.get_extent(), "copy: the extents differ");
}
template<typename It, typename _Dp>
void __check_copy(const It& first, const It& last, const _Dp& dest) {
  if constexpr(std::is_base_of_v<std::forward_iterator_tag, typename std::iterator_traits<It>::iterator_category>)
    __require(static_cast<size_t>(std::distance(first, last)) == dest.get_extent().size(), "copy: the iterator range and the destination differ in size");
}
} // namespace details

template<typename... Args>
requires requires(Args&&... args) { Concurrency::copy(std::forward<Args>(args)...); }
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
completion_future copy_async(Args&&... args) {
  details::__check_copy(args...);
  return details::__async(
      [t = std::make_tuple(details::__async_arg(std::forward<Args>(args))...)]() mutable { std::apply([](auto&... a) { Concurrency::copy(a...); }, t); });
}

// cb1 of a non-tiled kernel holds { total threads, threads in x, extent[0..N-1] }.

namespace details {

template<int _Np, typename _Kp>
__attribute__((amp_kernel_entry)) void __entry(const _Kp& k) restrict(amp) {
  const auto* p = static_cast<const unsigned*>(__nanoha_dxbc_cbuffer_ptr(1));
  unsigned lin = (__nanoha_dxbc_group_id(1) * p[1]) + __nanoha_dxbc_thread_id(0);
  if(lin >= p[0])
    return;
  index<_Np> idx;
#pragma unroll
  for(int d = _Np - 1; d > 0; --d) {
    const unsigned e = p[2 + d];
    idx[d] = static_cast<int>(lin % e);
    lin /= e;
  }
  idx[0] = static_cast<int>(lin);
  k(idx);
}

} // namespace details

template<int _Np, typename _Kp>
void parallel_for_each(const accelerator_view& av, const extent<_Np>& e, const _Kp& k) {
  const void* record = __builtin_amp_kernel(details::__entry<_Np, _Kp>, 256, 1, 1);
  std::uint64_t total = 1;
  for(int d = 0; d < _Np; ++d) {
    if(e[d] <= 0)
      throw invalid_compute_domain("parallel_for_each: an extent of the compute domain is zero or negative");
    total *= static_cast<std::uint64_t>(e[d]);
    if(total > 0xFFFFFFFFull)
      total = 1ull << 32u;
  }
  const std::uint64_t groups = (total + 255) / 256;
  std::uint64_t gy = (groups + 65534) / 65535;
  auto gx = static_cast<unsigned>((groups + gy - 1) / gy);
  if(total > 0xFFFFFFFFull || gy > 65535)
    throw invalid_compute_domain("parallel_for_each: extent too large");
  // The linear index of a thread is computed in 32 bits: the grid has at most 2^32 threads.
  if(gx * gy * 256 > 0x100000000ull) {
    gx = 32768;
    gy = (groups + 32767) / 32768;
  }
  std::array<unsigned, 2 + _Np> params{};
  params[0] = static_cast<unsigned>(total);
  params[1] = gx * 256;
  for(int d = 0; d < _Np; ++d)
    params[2 + d] = static_cast<unsigned>(e[d]);
  const std::array<unsigned, 3> grid = {gx, static_cast<unsigned>(gy), 1};
  otoha_error err{};
  if(otoha_launch(av.__m_auto ? nullptr : av.__m_impl, static_cast<const otoha_kernel_record*>(record), &k, grid.data(), params.data(), sizeof(params), &err))
    details::__throw(err);
}

template<int _Np, typename _Kp>
void parallel_for_each(const extent<_Np>& e, const _Kp& k) {
  parallel_for_each(accelerator_view::__adopt(nullptr), e, k);
}

namespace details {

template<typename _Kp, int _D0p, int _D1p, int _D2p>
__attribute__((amp_kernel_entry)) void __entry_tiled(const _Kp& k) restrict(amp) {
  constexpr int __r = __tile_rank<_D0p, _D1p, _D2p>;
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  const int dims[3] = {_D0p, _D1p, _D2p};
  index<__r> local;
  index<__r> tile;
  index<__r> origin;
  if constexpr(__r == 1) {
    local[0] = static_cast<int>(__nanoha_dxbc_local_id(0));
    tile[0] = static_cast<int>(__nanoha_dxbc_group_id(0));
  }
  else if constexpr(__r == 2) {
    local[0] = static_cast<int>(__nanoha_dxbc_local_id(1));
    local[1] = static_cast<int>(__nanoha_dxbc_local_id(0));
    tile[0] = static_cast<int>(__nanoha_dxbc_group_id(1));
    tile[1] = static_cast<int>(__nanoha_dxbc_group_id(0));
  }
  else {
    local[0] = static_cast<int>(__nanoha_dxbc_local_id(2));
    local[1] = static_cast<int>(__nanoha_dxbc_local_id(1));
    local[2] = static_cast<int>(__nanoha_dxbc_local_id(0));
    tile[0] = static_cast<int>(__nanoha_dxbc_group_id(2));
    tile[1] = static_cast<int>(__nanoha_dxbc_group_id(1));
    tile[2] = static_cast<int>(__nanoha_dxbc_group_id(0));
  }
#pragma unroll
  for(int d = 0; d < __r; ++d)
    origin[d] = tile[d] * dims[d];
  // An lvalue: the kernel may take tiled_index&.
  tiled_index<_D0p, _D1p, _D2p> ti = __tiled_index_access::__make<_D0p, _D1p, _D2p>(origin + local, local, tile, origin);
  k(ti);
}

} // namespace details

template<int _D0p, int _D1p, int _D2p, typename _Kp>
void parallel_for_each(const accelerator_view& av, const tiled_extent<_D0p, _D1p, _D2p>& te, const _Kp& k) {
  constexpr int __r = tiled_extent<_D0p, _D1p, _D2p>::rank;
  // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
  constexpr int __tx = __r == 1 ? _D0p : (__r == 2 ? _D1p : _D2p);
  // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
  constexpr int __ty = __r == 1 ? 1 : (__r == 2 ? _D0p : _D1p);
  constexpr int __tz = __r == 3 ? _D0p : 1;
  static_assert(__tx > 0 && __ty > 0 && __tz > 0, "tile extents must be positive");
  static_assert(__tx * __ty * __tz <= 1024, "a tile has at most 1024 threads");
  static_assert(__tz <= 64, "the first tile extent of a rank-3 tile is at most 64");
  const void* record = __builtin_amp_kernel(details::__entry_tiled<_Kp, _D0p, _D1p, _D2p>, __tx, __ty, __tz);
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  const int dims[3] = {_D0p, _D1p, _D2p};
  std::array<unsigned, 3> grid = {1, 1, 1};
  for(int d = 0; d < __r; ++d) {
    if(te[d] <= 0)
      throw invalid_compute_domain("parallel_for_each: an extent of the compute domain is zero or negative");
    if(te[d] % dims[d] != 0)
      throw invalid_compute_domain("parallel_for_each: extent is not divisible by the tile extent");
    const int tiles = te[d] / dims[d];
    if(tiles > 65535)
      throw invalid_compute_domain("parallel_for_each: more than 65535 tiles in a dimension");
    grid[__r - 1 - d] = static_cast<unsigned>(tiles);
  }
  const std::array<unsigned, 4> params{};
  otoha_error err{};
  if(otoha_launch(av.__m_auto ? nullptr : av.__m_impl, static_cast<const otoha_kernel_record*>(record), &k, grid.data(), params.data(), sizeof(params), &err))
    details::__throw(err);
}

template<int _D0p, int _D1p, int _D2p, typename _Kp>
void parallel_for_each(const tiled_extent<_D0p, _D1p, _D2p>& te, const _Kp& k) {
  parallel_for_each(accelerator_view::__adopt(nullptr), te, k);
}

// NOLINTBEGIN(readability-non-const-parameter,misc-const-correctness): the builtins write through the pointers.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define NANOHA_ATOMIC_RMW(NAME, BUILTIN) \
  inline int NAME(int* dest, int val) restrict(amp) { \
    return BUILTIN(dest, val, __ATOMIC_RELAXED); \
  } \
  inline unsigned int NAME(unsigned int* dest, unsigned int val) restrict(amp) { \
    return BUILTIN(dest, val, __ATOMIC_RELAXED); \
  }
NANOHA_ATOMIC_RMW(atomic_fetch_add, __atomic_fetch_add)
NANOHA_ATOMIC_RMW(atomic_fetch_sub, __atomic_fetch_sub)
NANOHA_ATOMIC_RMW(atomic_fetch_and, __atomic_fetch_and)
NANOHA_ATOMIC_RMW(atomic_fetch_or, __atomic_fetch_or)
NANOHA_ATOMIC_RMW(atomic_fetch_xor, __atomic_fetch_xor)
NANOHA_ATOMIC_RMW(atomic_fetch_max, __atomic_fetch_max)
NANOHA_ATOMIC_RMW(atomic_fetch_min, __atomic_fetch_min)
#undef NANOHA_ATOMIC_RMW
// NOLINTEND(cppcoreguidelines-macro-usage)

inline int atomic_fetch_inc(int* dest) restrict(amp) {
  return __atomic_fetch_add(dest, 1, __ATOMIC_RELAXED);
}
inline unsigned int atomic_fetch_inc(unsigned int* dest) restrict(amp) {
  return __atomic_fetch_add(dest, 1u, __ATOMIC_RELAXED);
}
inline int atomic_fetch_dec(int* dest) restrict(amp) {
  return __atomic_fetch_sub(dest, 1, __ATOMIC_RELAXED);
}
inline unsigned int atomic_fetch_dec(unsigned int* dest) restrict(amp) {
  return __atomic_fetch_sub(dest, 1u, __ATOMIC_RELAXED);
}
inline int atomic_exchange(int* dest, int val) restrict(amp) {
  return __atomic_exchange_n(dest, val, __ATOMIC_RELAXED);
}
inline unsigned int atomic_exchange(unsigned int* dest, unsigned int val) restrict(amp) {
  return __atomic_exchange_n(dest, val, __ATOMIC_RELAXED);
}
inline float atomic_exchange(float* dest, float val) restrict(amp) {
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return __builtin_bit_cast(float, __atomic_exchange_n(reinterpret_cast<unsigned int*>(dest), __builtin_bit_cast(unsigned int, val), __ATOMIC_RELAXED));
}
inline bool atomic_compare_exchange(int* dest, int* expected_val, int val) restrict(amp) {
  return __atomic_compare_exchange_n(dest, expected_val, val, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED);
}
inline bool atomic_compare_exchange(unsigned int* dest, unsigned int* expected_val, unsigned int val) restrict(amp) {
  return __atomic_compare_exchange_n(dest, expected_val, val, false, __ATOMIC_RELAXED, __ATOMIC_RELAXED);
}
// NOLINTEND(readability-non-const-parameter,misc-const-correctness)

namespace direct3d {

inline int abs(int x) restrict(amp) {
  return __builtin_elementwise_abs(x);
}
inline int imax(int x, int y) restrict(amp) {
  return __builtin_elementwise_max(x, y);
}
inline int imin(int x, int y) restrict(amp) {
  return __builtin_elementwise_min(x, y);
}
inline unsigned int umax(unsigned int x, unsigned int y) restrict(amp) {
  return __builtin_elementwise_max(x, y);
}
inline unsigned int umin(unsigned int x, unsigned int y) restrict(amp) {
  return __builtin_elementwise_min(x, y);
}
inline float clamp(float x, float lo, float hi) restrict(amp) {
  return __builtin_fminf(__builtin_fmaxf(x, lo), hi);
}
inline int clamp(int x, int lo, int hi) restrict(amp) {
  return imin(imax(x, lo), hi);
}
inline unsigned int countbits(unsigned int x) restrict(amp) {
  return __builtin_popcount(x);
}
inline int firstbithigh(int x) restrict(amp) {
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  const auto u = static_cast<unsigned int>(x < 0 ? ~x : x);
  return u == 0u ? -1 : 31 - __builtin_clz(u);
}
inline int firstbitlow(int x) restrict(amp) {
  return x == 0 ? -1 : __builtin_ctz(static_cast<unsigned int>(x));
}
inline float mad(float x, float y, float z) restrict(amp) {
  return (x * y) + z;
}
inline double mad(double x, double y, double z) restrict(amp) {
  return (x * y) + z;
}
inline int mad(int x, int y, int z) restrict(amp) {
  return (x * y) + z;
}
inline unsigned int mad(unsigned int x, unsigned int y, unsigned int z) restrict(amp) {
  return (x * y) + z;
}
namespace details {
// A de Bruijn sequence, that of the LFSR of x^8 + x^4 + x^3 + x^2 + 1 with a 0 added.
// NOLINTNEXTLINE(*-avoid-c-arrays)
inline constexpr unsigned __noise_signs[8] = {
    0x9303a471u,
    0x35b504ecu,
    0x175edf0du,
    0xa339e361u,
    0x6ee54a25u,
    0x62b32fdeu,
    0x90a7d570u,
    0x00b1e87fu,
};
inline float __noise_slope(unsigned i, float x) restrict(amp) {
  return (((__noise_signs[i >> 5u] >> (i & 31u)) & 1u) != 0u) ? -x : x;
}
} // namespace details
// Scaled to [-1, +1].
inline float noise(float x) restrict(amp) {
  const float cell = __builtin_floorf(x);
  const unsigned i = static_cast<unsigned>(static_cast<int>(cell)) & 255u;
  const float f = x - cell;
  const float u = f * f * f * ((f * ((f * 6.0f) - 15.0f)) + 10.0f);
  const float g0 = details::__noise_slope(i, f);
  const float g1 = details::__noise_slope((i + 1) & 255u, f - 1.0f);
  return 2.0f * (g0 + (u * (g1 - g0)));
}
inline float radians(float x) restrict(amp) {
  return x * 0.0174532925f;
}
inline float rcp(float x) restrict(amp) {
  return __nanoha_dxbc_rcp(x);
}
inline unsigned int reversebits(unsigned int x) restrict(amp) {
  return __builtin_bitreverse32(x);
}
inline float saturate(float x) restrict(amp) {
  return clamp(x, 0.0f, 1.0f);
}
inline int sign(int x) restrict(amp) {
  return static_cast<int>(x > 0) - static_cast<int>(x < 0);
}
inline float smoothstep(float lo, float hi, float x) restrict(amp) {
  const float t = saturate((x - lo) / (hi - lo));
  return t * t * (3.0f - (2.0f * t));
}
inline float step(float y, float x) restrict(amp) {
  return x >= y ? 1.0f : 0.0f;
}

} // namespace direct3d

} // namespace Concurrency

namespace concurrency = Concurrency;

#endif  // _NANOHA_AMP_H
