#ifndef _NANOHA_AMP_GRAPHICS_H
#define _NANOHA_AMP_GRAPHICS_H

#include <amp.h>
#include <amp_short_vectors.h>

#include <dxgiformat.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <vector>

using __amp_float4 = float __attribute__((ext_vector_type(4)));
using __amp_int4 = int __attribute__((ext_vector_type(4)));
using __amp_uint4 = unsigned int __attribute__((ext_vector_type(4)));
extern "C" {
__attribute__((pure)) __amp_float4 __cdecl __nanoha_dxbc_tex_load_f(unsigned slot, unsigned dim, unsigned type, int x, int y, int z, int mip) restrict(amp);
__attribute__((pure)) __amp_int4 __cdecl __nanoha_dxbc_tex_load_i(unsigned slot, unsigned dim, unsigned type, int x, int y, int z, int mip) restrict(amp);
__attribute__((pure)) __amp_uint4 __cdecl __nanoha_dxbc_tex_load_u(unsigned slot, unsigned dim, unsigned type, int x, int y, int z, int mip) restrict(amp);
void __cdecl __nanoha_dxbc_tex_store_f(unsigned slot, unsigned dim, unsigned type, int x, int y, int z, float v0, float v1, float v2, float v3) restrict(amp);
void __cdecl __nanoha_dxbc_tex_store_i(unsigned slot, unsigned dim, unsigned type, int x, int y, int z, int v0, int v1, int v2, int v3) restrict(amp);
void __cdecl __nanoha_dxbc_tex_store_u(unsigned slot, unsigned dim, unsigned type, int x, int y, int z, unsigned v0, unsigned v1, unsigned v2, unsigned v3)
    restrict(amp);
unsigned __cdecl __nanoha_dxbc_double_lo(double x) restrict(amp) __attribute__((const));
unsigned __cdecl __nanoha_dxbc_double_hi(double x) restrict(amp) __attribute__((const));
double __cdecl __nanoha_dxbc_make_double(unsigned lo, unsigned hi) restrict(amp) __attribute__((const));
// sampler: the slot of a captured sampler, or 0x80000000 | filter | address << 16 for a
// sampler fixed at compile time. gather returns the raw bits of the four texels' component.
__attribute__((pure)) __amp_float4 __cdecl __nanoha_dxbc_tex_sample(unsigned slot, unsigned dim, unsigned type, unsigned sampler, float x, float y, float z, float lod)
    restrict(amp);
__attribute__((pure)) __amp_uint4 __cdecl __nanoha_dxbc_tex_gather(unsigned slot, unsigned dim, unsigned type, unsigned sampler, unsigned component, float x, float y)
    restrict(amp);
}

namespace Concurrency::graphics {

namespace details {

using Concurrency::details::__throw;

// Element kinds. The numeric values are the D3D10_SB_RESOURCE_RETURN_TYPE of a view, except
// for double, whose texels are two uint dwords (R32G32_UINT, or R32G32B32A32_UINT for double_2).
// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class,performance-enum-size)
enum __kind : unsigned {
  __element_unorm = static_cast<unsigned>(otoha_element::unorm),
  __element_norm = static_cast<unsigned>(otoha_element::norm),
  __element_int = static_cast<unsigned>(otoha_element::int_),
  __element_uint = static_cast<unsigned>(otoha_element::uint),
  __element_float = static_cast<unsigned>(otoha_element::float_),
  __element_double = static_cast<unsigned>(otoha_element::double_),
};

template<typename _Sp>
struct __scalar;
template<>
struct __scalar<int> {
  static const unsigned kind = __element_int;
};
template<>
struct __scalar<unsigned int> {
  static const unsigned kind = __element_uint;
};
template<>
struct __scalar<float> {
  static const unsigned kind = __element_float;
};
template<>
struct __scalar<norm> {
  static const unsigned kind = __element_norm;
};
template<>
struct __scalar<double> {
  static const unsigned kind = __element_double;
};
template<>
struct __scalar<unorm> {
  static const unsigned kind = __element_unorm;
};

template<typename _Tp>
struct __texel {
  using scalar_type = short_vector_traits<_Tp>::value_type;
  static const int size = short_vector_traits<_Tp>::size;
  static const unsigned kind = __scalar<scalar_type>::kind;
  static const bool single_32bit_rw = size == 1 && (kind == __element_int || kind == __element_uint || kind == __element_float);
  // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
  static const unsigned default_bits = (kind == __element_norm || kind == __element_unorm) ? 0 : kind == __element_double ? 64 : 32;
  static const bool filterable = kind == __element_float || kind == __element_norm || kind == __element_unorm;
  static_assert(! (size == 3 && (kind == __element_norm || kind == __element_unorm)), "norm_3 and unorm_3 textures are not supported");
  static_assert(! (size > 2 && kind == __element_double), "double_3 and double_4 textures are not supported");
};

// NOLINTBEGIN(readability-avoid-nested-conditional-operator): a table.
constexpr unsigned __format(unsigned kind, int size, unsigned bits) {
  if(kind == __element_double)
    return bits != 64 ? DXGI_FORMAT_UNKNOWN : size == 1 ? DXGI_FORMAT_R32G32_UINT : size == 2 ? DXGI_FORMAT_R32G32B32A32_UINT : DXGI_FORMAT_UNKNOWN;
  if(kind == __element_float) {
    if(bits == 16)
      return size == 1 ? DXGI_FORMAT_R16_FLOAT : size == 2 ? DXGI_FORMAT_R16G16_FLOAT : size == 4 ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_UNKNOWN;
    if(bits == 32)
      return size == 1 ? DXGI_FORMAT_R32_FLOAT : size == 2 ? DXGI_FORMAT_R32G32_FLOAT : size == 3 ? DXGI_FORMAT_R32G32B32_FLOAT : DXGI_FORMAT_R32G32B32A32_FLOAT;
    return DXGI_FORMAT_UNKNOWN;
  }
  if(kind == __element_unorm) {
    if(bits == 8)
      return size == 1 ? DXGI_FORMAT_R8_UNORM : size == 2 ? DXGI_FORMAT_R8G8_UNORM : size == 4 ? DXGI_FORMAT_R8G8B8A8_UNORM : DXGI_FORMAT_UNKNOWN;
    if(bits == 16)
      return size == 1 ? DXGI_FORMAT_R16_UNORM : size == 2 ? DXGI_FORMAT_R16G16_UNORM : size == 4 ? DXGI_FORMAT_R16G16B16A16_UNORM : DXGI_FORMAT_UNKNOWN;
    return DXGI_FORMAT_UNKNOWN;
  }
  if(kind == __element_norm) {
    if(bits == 8)
      return size == 1 ? DXGI_FORMAT_R8_SNORM : size == 2 ? DXGI_FORMAT_R8G8_SNORM : size == 4 ? DXGI_FORMAT_R8G8B8A8_SNORM : DXGI_FORMAT_UNKNOWN;
    if(bits == 16)
      return size == 1 ? DXGI_FORMAT_R16_SNORM : size == 2 ? DXGI_FORMAT_R16G16_SNORM : size == 4 ? DXGI_FORMAT_R16G16B16A16_SNORM : DXGI_FORMAT_UNKNOWN;
    return DXGI_FORMAT_UNKNOWN;
  }
  const bool sint = kind == __element_int;
  if(bits == 8)
    return size == 1 ? (sint ? DXGI_FORMAT_R8_SINT : DXGI_FORMAT_R8_UINT) :
           size == 2 ? (sint ? DXGI_FORMAT_R8G8_SINT : DXGI_FORMAT_R8G8_UINT) :
           size == 4 ? (sint ? DXGI_FORMAT_R8G8B8A8_SINT : DXGI_FORMAT_R8G8B8A8_UINT) :
                       DXGI_FORMAT_UNKNOWN;
  if(bits == 16)
    return size == 1 ? (sint ? DXGI_FORMAT_R16_SINT : DXGI_FORMAT_R16_UINT) :
           size == 2 ? (sint ? DXGI_FORMAT_R16G16_SINT : DXGI_FORMAT_R16G16_UINT) :
           size == 4 ? (sint ? DXGI_FORMAT_R16G16B16A16_SINT : DXGI_FORMAT_R16G16B16A16_UINT) :
                       DXGI_FORMAT_UNKNOWN;
  if(bits == 32)
    return size == 1 ? (sint ? DXGI_FORMAT_R32_SINT : DXGI_FORMAT_R32_UINT) :
           size == 2 ? (sint ? DXGI_FORMAT_R32G32_SINT : DXGI_FORMAT_R32G32_UINT) :
           size == 3 ? (sint ? DXGI_FORMAT_R32G32B32_SINT : DXGI_FORMAT_R32G32B32_UINT) :
                       (sint ? DXGI_FORMAT_R32G32B32A32_SINT : DXGI_FORMAT_R32G32B32A32_UINT);
  return DXGI_FORMAT_UNKNOWN;
}
// NOLINTEND(readability-avoid-nested-conditional-operator)

// The scalar s of a texel. A norm or unorm one that ld read is in its range already: _InRange
// takes it as it is, without the clamp of its constructor.
template<typename _Sp, bool _InRange, typename _Xp>
_Sp __scalar_of(_Xp s) restrict(amp) {
  if constexpr(_InRange && (__scalar<_Sp>::kind == __element_norm || __scalar<_Sp>::kind == __element_unorm))
    return __builtin_bit_cast(_Sp, static_cast<float>(s));
  else
    return _Sp(s);
}

template<typename _Tp, bool _InRange = false, typename _Vp>
_Tp __from_vec(_Vp v) restrict(amp) {
  using __s = __texel<_Tp>::scalar_type;
  if constexpr(__texel<_Tp>::size == 1)
    return __scalar_of<__s, _InRange>(v.x);
  else if constexpr(__texel<_Tp>::size == 2)
    return _Tp(__scalar_of<__s, _InRange>(v.x), __scalar_of<__s, _InRange>(v.y));
  else if constexpr(__texel<_Tp>::size == 3)
    return _Tp(__scalar_of<__s, _InRange>(v.x), __scalar_of<__s, _InRange>(v.y), __scalar_of<__s, _InRange>(v.z));
  else
    return _Tp(__scalar_of<__s, _InRange>(v.x), __scalar_of<__s, _InRange>(v.y), __scalar_of<__s, _InRange>(v.z), __scalar_of<__s, _InRange>(v.w));
}

template<typename _Tp, typename _Sp>
_Sp __component(const _Tp& v, int c) restrict(amp) {
  if constexpr(__texel<_Tp>::size == 1) {
    return c == 0 ? _Sp(v) : _Sp(0);
  }
  else {
    if(c == 0)
      return _Sp(v.get_x());
    if(c == 1)
      return _Sp(v.get_y());
    if constexpr(__texel<_Tp>::size >= 3)
      if(c == 2)
        return _Sp(v.get_z());
    if constexpr(__texel<_Tp>::size == 4)
      if(c == 3)
        return _Sp(v.get_w());
    return _Sp(0);
  }
}

template<typename _Tp, int _Np>
_Tp __load(unsigned slot, const index<_Np>& i, int mip) restrict(amp) {
  const int x = i[_Np - 1];
  const int y = _Np >= 2 ? i[_Np >= 2 ? _Np - 2 : 0] : 0;
  const int z = _Np == 3 ? i[0] : 0;
  const unsigned kind = __texel<_Tp>::kind;
  if constexpr(__texel<_Tp>::kind == __element_double) {
    const __amp_uint4 v = __nanoha_dxbc_tex_load_u(slot, _Np, __element_uint, x, y, z, mip);
    const unsigned a = v.x;
    const unsigned b = v.y;
    const unsigned c = v.z;
    const unsigned d = v.w;
    if constexpr(__texel<_Tp>::size == 1)
      return __nanoha_dxbc_make_double(a, b);
    else
      return _Tp(__nanoha_dxbc_make_double(a, b), __nanoha_dxbc_make_double(c, d));
  }
  else if constexpr(__texel<_Tp>::kind == __element_int) {
    return __from_vec<_Tp>(__nanoha_dxbc_tex_load_i(slot, _Np, kind, x, y, z, mip));
  }
  else if constexpr(__texel<_Tp>::kind == __element_uint) {
    return __from_vec<_Tp>(__nanoha_dxbc_tex_load_u(slot, _Np, kind, x, y, z, mip));
  }
  else { // ld returns unorm and norm components in [0, 1] and [-1, 1]
    return __from_vec<_Tp, true>(__nanoha_dxbc_tex_load_f(slot, _Np, kind, x, y, z, mip));
  }
}

template<typename _Tp, int _Np>
void __store(unsigned slot, const index<_Np>& i, const _Tp& v) restrict(amp) {
  const int x = i[_Np - 1];
  const int y = _Np >= 2 ? i[_Np >= 2 ? _Np - 2 : 0] : 0;
  const int z = _Np == 3 ? i[0] : 0;
  const unsigned kind = __texel<_Tp>::kind;
  if constexpr(__texel<_Tp>::kind == __element_double) {
    const double a = __component<_Tp, double>(v, 0);
    const double b = __component<_Tp, double>(v, 1);
    __nanoha_dxbc_tex_store_u(
        slot, _Np, __element_uint, x, y, z, __nanoha_dxbc_double_lo(a), __nanoha_dxbc_double_hi(a), __nanoha_dxbc_double_lo(b), __nanoha_dxbc_double_hi(b));
  }
  else if constexpr(__texel<_Tp>::kind == __element_int) {
    __nanoha_dxbc_tex_store_i(
        slot, _Np, kind, x, y, z, __component<_Tp, int>(v, 0), __component<_Tp, int>(v, 1), __component<_Tp, int>(v, 2), __component<_Tp, int>(v, 3));
  }
  else if constexpr(__texel<_Tp>::kind == __element_uint) {
    __nanoha_dxbc_tex_store_u(
        slot, _Np, kind, x, y, z, __component<_Tp, unsigned>(v, 0), __component<_Tp, unsigned>(v, 1), __component<_Tp, unsigned>(v, 2), __component<_Tp, unsigned>(v, 3));
  }
  else {
    __nanoha_dxbc_tex_store_f(
        slot, _Np, kind, x, y, z, __component<_Tp, float>(v, 0), __component<_Tp, float>(v, 1), __component<_Tp, float>(v, 2), __component<_Tp, float>(v, 3));
  }
}

template<int _Np>
std::array<unsigned, 3> __extent3(const Concurrency::extent<_Np>& e) {
  return {static_cast<unsigned>(e[_Np - 1]), _Np >= 2 ? static_cast<unsigned>(e[_Np >= 2 ? _Np - 2 : 0]) : 1, _Np == 3 ? static_cast<unsigned>(e[0]) : 1};
}

template<typename _Cp>
void __coord3(const _Cp& c, float& x, float& y, float& z) restrict(amp) {
  if constexpr(std::is_same_v<_Cp, float>) {
    x = c;
  }
  else {
    x = c.x;
    y = c.y;
    if constexpr(short_vector_traits<_Cp>::size == 3)
      z = c.z;
  }
}
template<typename _Tp, int _Np, typename _Cp>
_Tp __sample(unsigned slot, unsigned sampler, const _Cp& coord, float lod) restrict(amp) {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  __coord3(coord, x, y, z);
  return __from_vec<_Tp>(__nanoha_dxbc_tex_sample(slot, _Np, __texel<_Tp>::kind, sampler, x, y, z, lod));
}
template<typename _Tp, int _Np, typename _Cp>
short_vector<typename __texel<_Tp>::scalar_type, 4>::type __gather(unsigned slot, unsigned sampler, unsigned component, const _Cp& coord) restrict(amp) {
  using __r = short_vector<typename __texel<_Tp>::scalar_type, 4>::type;
  constexpr bool ok = _Np == 2 && __texel<_Tp>::filterable;
  static_assert(ok, "gathering needs a 2-D texture of float, norm or unorm elements (spec 10.5.8)");
  if constexpr(ok) {
    const __amp_uint4 v = __nanoha_dxbc_tex_gather(slot, 2, __texel<_Tp>::kind, sampler, component, coord.x, coord.y);
    // __builtin_bit_cast of a vector element (v.y) reads element 0, so take the elements first.
    const unsigned x = v.x;
    const unsigned y = v.y;
    const unsigned z = v.z;
    const unsigned w = v.w;
    using __s = __texel<_Tp>::scalar_type;
    return __r(__s(__builtin_bit_cast(float, x)), __s(__builtin_bit_cast(float, y)), __s(__builtin_bit_cast(float, z)), __s(__builtin_bit_cast(float, w)));
  }
  else {
    return __r();
  }
}

template<int _Np>
Concurrency::extent<_Np> __extent_n(const std::array<unsigned, 3>& e) {
  Concurrency::extent<_Np> r;
  r[_Np - 1] = static_cast<int>(e[0]);
  if constexpr(_Np >= 2)
    r[_Np - 2] = static_cast<int>(e[1]);
  if constexpr(_Np == 3)
    r[0] = static_cast<int>(e[2]);
  return r;
}

} // namespace details

// NOLINTBEGIN(cppcoreguidelines-use-enum-class,performance-enum-size,*-narrowing-conversions): as specified.
enum filter_mode {
  filter_point = 0,
  filter_linear = 0x15,
  filter_unknown = 0xFFFFFFFF,
};
enum address_mode {
  address_wrap = 1,
  address_mirror = 2,
  address_clamp = 3,
  address_border = 4,
  address_unknown = 0xFFFFFFFF,
};
// NOLINTEND(cppcoreguidelines-use-enum-class,performance-enum-size,*-narrowing-conversions)

// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class [[clang::amp_resource]] sampler {
 public:
  sampler() restrict(cpu) : sampler(filter_linear, address_clamp) {}
  // NOLINTNEXTLINE(*-explicit-constructor)
  sampler(graphics::filter_mode f) restrict(cpu) : sampler(f, address_clamp) {}
  // NOLINTNEXTLINE(*-explicit-constructor)
  sampler(graphics::address_mode a, float_4 border = float_4(0.0f)) restrict(cpu) : sampler(filter_linear, a, border) {}
  sampler(graphics::filter_mode f, graphics::address_mode a, float_4 border = float_4(0.0f)) restrict(cpu) {
    if((f != filter_point && f != filter_linear) || (a != address_wrap && a != address_mirror && a != address_clamp && a != address_border))
      throw runtime_exception("sampler: unknown filter or address mode", ::Concurrency::details::__e_invalidarg);
    __m_desc.filter = static_cast<unsigned>(f);
    for(unsigned& x : __m_desc.address)
      x = static_cast<unsigned>(a);
    __m_desc.max_anisotropy = 1;
    __m_desc.comparison = 1; // D3D11_COMPARISON_NEVER
    __m_desc.border[0] = border.x;
    __m_desc.border[1] = border.y;
    __m_desc.border[2] = border.z;
    __m_desc.border[3] = border.w;
    __m_desc.max_lod = 3.402823466e+38f; // D3D11_FLOAT32_MAX
  }
  sampler(const sampler&) restrict(cpu, amp) = default;
  sampler(sampler&&) restrict(cpu, amp) = default;
  sampler& operator=(const sampler&) restrict(cpu, amp) = default;
  sampler& operator=(sampler&&) restrict(cpu, amp) = default;

  [[nodiscard]] graphics::filter_mode get_filter_mode() const restrict(cpu, amp) {
    const unsigned f = __m_desc.filter;
    return f == filter_point || f == filter_linear ? static_cast<graphics::filter_mode>(f) : filter_unknown;
  }
  [[nodiscard]] graphics::address_mode get_address_mode() const restrict(cpu, amp) {
    const unsigned a = __m_desc.address[0];
    return a == __m_desc.address[1] && a == __m_desc.address[2] && a >= address_wrap && a <= address_border ? static_cast<graphics::address_mode>(a) : address_unknown;
  }
  [[nodiscard]] float_4 get_border_color() const restrict(cpu, amp) { return {__m_desc.border[0], __m_desc.border[1], __m_desc.border[2], __m_desc.border[3]}; }
  __declspec(property(get = get_filter_mode)) graphics::filter_mode filter_mode;
  __declspec(property(get = get_address_mode)) graphics::address_mode address_mode;
  __declspec(property(get = get_border_color)) float_4 border_color;

  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) { static_cast<sampler*>(self)->__m_slot = slot; }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) { otoha_bind_sampler(ctx, &static_cast<const sampler*>(self)->__m_desc); }
  [[nodiscard]] unsigned __slot() const restrict(amp) { return __m_slot; }
  [[nodiscard]] const otoha_sampler_desc& __desc() const restrict(cpu) { return __m_desc; }
  static sampler __from_desc(const otoha_sampler_desc& d) restrict(cpu) {
    sampler s;
    s.__m_desc = d;
    return s;
  }

 private:
  unsigned __m_slot = 0;
  otoha_sampler_desc __m_desc = {};
};

template<typename _Tp, int _Np>
class texture;
template<typename _Tp, int _Np>
class texture_view;
template<typename _Tp, int _Np>
class writeonly_texture_view;

namespace direct3d {
template<typename _Tp, int _Np>
texture<_Tp, _Np> make_texture(const Concurrency::accelerator_view& av, const IUnknown* d3d_texture, DXGI_FORMAT view_format = DXGI_FORMAT_UNKNOWN);
} // namespace direct3d

namespace details {
inline void __require_mip(bool ok) restrict(cpu) {
  if(! ok)
    throw runtime_exception("get_mipmap_extent: mipmap level out of range", ::Concurrency::details::__e_invalidarg);
}
inline void __require_mip(bool) restrict(amp) {}

inline unsigned int __data_length(otoha_texture t, unsigned mip, unsigned levels) restrict(cpu) {
  const std::uint64_t bytes = (t != nullptr) ? otoha_texture_bytes(t, mip, levels) : 0;
  if(bytes > 0xFFFFFFFFu)
    throw runtime_exception("data_length: the texture has more than UINT_MAX bytes", ::Concurrency::details::__e_invalidarg);
  return static_cast<unsigned int>(bytes);
}

template<int _Np>
Concurrency::extent<_Np> __mip_extent(const int* e, unsigned level) restrict(cpu, amp) {
  Concurrency::extent<_Np> r;
  for(int d = 0; d < _Np; ++d) {
    // NOLINTNEXTLINE(bugprone-signed-bitwise)
    const int x = e[d] >> level;
    r[d] = x > 0 ? x : 1;
  }
  return r;
}

inline Concurrency::accelerator_view __texture_av(otoha_texture t) restrict(cpu) {
  return Concurrency::accelerator_view::__adopt(otoha_texture_get_av(t));
}

inline bool __is_cpu(const Concurrency::accelerator_view& av) restrict(cpu) {
  otoha_accel_info i{};
  if(otoha_accel a = otoha_av_accelerator(av.__m_impl))
    otoha_accel_get_info(a, &i);
  return i.is_cpu != 0;
}

inline void __require_not_staging(bool staging) restrict(cpu) {
  if(staging)
    throw runtime_exception("a view cannot be made of a staging texture", ::Concurrency::details::__e_invalidarg);
}
} // namespace details

template<typename _Tp, int _Np>
class [[clang::amp_resource]] texture {
  static_assert(_Np >= 1 && _Np <= 3, "texture rank must be 1, 2 or 3");
  using __traits = details::__texel<_Tp>;
  using __av = Concurrency::accelerator_view;
  using __ext = Concurrency::extent<_Np>;
  template<typename, int>
  friend class texture_view;
  template<typename, int>
  friend class writeonly_texture_view;
  template<typename _Up, int _Mp>
  friend texture<_Up, _Mp> direct3d::make_texture(const Concurrency::accelerator_view&, const IUnknown*, DXGI_FORMAT);

 public:
  static const int rank = _Np;
  using value_type = _Tp;
  using scalar_type = __traits::scalar_type;

  // NOLINTNEXTLINE(*-explicit-constructor)
  texture(const __ext& ext) restrict(cpu) : texture(ext, __traits::default_bits) { __has_default_bits(); }
  texture(const __ext& ext, const __av& av) restrict(cpu) : texture(ext, __traits::default_bits, av) { __has_default_bits(); }
  texture(const __ext& ext, const __av& av, const __av& associated_av) restrict(cpu) : texture(ext, __traits::default_bits, av, associated_av) {
    __has_default_bits();
  }
  texture(const __ext& ext, unsigned int bits_per_scalar_element) restrict(cpu) : texture(ext, bits_per_scalar_element, 1u) {}
  texture(const __ext& ext, unsigned int bits_per_scalar_element, unsigned int mip_levels) restrict(cpu) :
      texture(ext, bits_per_scalar_element, mip_levels, Concurrency::details::__default_view()) {}
  texture(const __ext& ext, unsigned int bits_per_scalar_element, const __av& av) restrict(cpu) : texture(ext, bits_per_scalar_element, 1u, av) {}
  texture(const __ext& ext, unsigned int bits_per_scalar_element, unsigned int mip_levels, const __av& av) restrict(cpu) {
    __create(ext, bits_per_scalar_element, mip_levels, nullptr, av);
  }
  texture(const __ext& ext, unsigned int bits_per_scalar_element, const __av& av, const __av& associated_av) restrict(cpu) {
    __create_staging(ext, bits_per_scalar_element, nullptr, av, associated_av);
  }
  // NOLINTNEXTLINE(*-explicit-constructor)
  texture(int e0) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0)) {}
  texture(int e0, int e1) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1)) {}
  texture(int e0, int e1, int e2) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2)) {}
  texture(int e0, const __av& av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), av) {}
  texture(int e0, int e1, const __av& av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), av) {}
  texture(int e0, int e1, int e2, const __av& av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), av) {}
  texture(int e0, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), av, associated_av) {}
  texture(int e0, int e1, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), av, associated_av) {}
  texture(int e0, int e1, int e2, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), av, associated_av) {}
  texture(int e0, unsigned int bits) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), bits) {}
  texture(int e0, int e1, unsigned int bits) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), bits) {}
  texture(int e0, int e1, int e2, unsigned int bits) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), bits) {}
  texture(int e0, unsigned int bits, const __av& av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), bits, av) {}
  texture(int e0, int e1, unsigned int bits, const __av& av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), bits, av) {}
  texture(int e0, int e1, int e2, unsigned int bits, const __av& av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), bits, av) {}
  texture(int e0, unsigned int bits, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), bits, av, associated_av) {}
  texture(int e0, int e1, unsigned int bits, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), bits, av, associated_av) {}
  texture(int e0, int e1, int e2, unsigned int bits, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), bits, av, associated_av) {}

  template<Concurrency::details::__iterator It>
  texture(const __ext& ext, It first, It last) restrict(cpu) : texture(ext, first, last, Concurrency::details::__default_view()) {}
  template<Concurrency::details::__iterator It>
  texture(const __ext& ext, It first, It last, const __av& av) restrict(cpu) {
    std::vector<_Tp> data = __elements(ext, first, last);
    __create(ext, __traits::default_bits, 1, data.data(), av);
  }
  template<Concurrency::details::__iterator It>
  texture(const __ext& ext, It first, It last, const __av& av, const __av& associated_av) restrict(cpu) {
    std::vector<_Tp> data = __elements(ext, first, last);
    __create_staging(ext, __traits::default_bits, data.data(), av, associated_av);
  }
  template<Concurrency::details::__iterator It>
  texture(int e0, It first, It last) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), first, last) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, int e1, It first, It last) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), first, last) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, int e1, int e2, It first, It last) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), first, last) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, It first, It last, const __av& av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), first, last, av) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, int e1, It first, It last, const __av& av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), first, last, av) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, int e1, int e2, It first, It last, const __av& av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), first, last, av) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, It first, It last, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), first, last, av, associated_av) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, int e1, It first, It last, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), first, last, av, associated_av) {}
  template<Concurrency::details::__iterator It>
  texture(int e0, int e1, int e2, It first, It last, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), first, last, av, associated_av) {}

  texture(const __ext& ext, const void* source, unsigned int src_byte_size, unsigned int bits_per_scalar_element) restrict(cpu) :
      texture(ext, source, src_byte_size, bits_per_scalar_element, Concurrency::details::__default_view()) {}
  texture(const __ext& ext, const void* source, unsigned int src_byte_size, unsigned int bits_per_scalar_element, const __av& av) restrict(cpu) {
    __create(ext, bits_per_scalar_element, 1, nullptr, av);
    __write(source, src_byte_size);
  }
  texture(const __ext& ext, const void* source, unsigned int src_byte_size, unsigned int bits_per_scalar_element, const __av& av, const __av& associated_av)
      restrict(cpu) {
    __create_staging(ext, bits_per_scalar_element, nullptr, av, associated_av);
    __write(source, src_byte_size);
  }
  texture(int e0, const void* source, unsigned int size, unsigned int bits) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), source, size, bits) {}
  texture(int e0, int e1, const void* source, unsigned int size, unsigned int bits) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), source, size, bits) {}
  texture(int e0, int e1, int e2, const void* source, unsigned int size, unsigned int bits) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), source, size, bits) {}
  texture(int e0, const void* source, unsigned int size, unsigned int bits, const __av& av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), source, size, bits, av) {}
  texture(int e0, int e1, const void* source, unsigned int size, unsigned int bits, const __av& av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), source, size, bits, av) {}
  texture(int e0, int e1, int e2, const void* source, unsigned int size, unsigned int bits, const __av& av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), source, size, bits, av) {}
  texture(int e0, const void* source, unsigned int size, unsigned int bits, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 1)
      : texture(__ext(e0), source, size, bits, av, associated_av) {}
  texture(int e0, int e1, const void* source, unsigned int size, unsigned int bits, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 2)
      : texture(__ext(e0, e1), source, size, bits, av, associated_av) {}
  texture(int e0, int e1, int e2, const void* source, unsigned int size, unsigned int bits, const __av& av, const __av& associated_av) restrict(cpu)
  requires (_Np == 3)
      : texture(__ext(e0, e1, e2), source, size, bits, av, associated_av) {}

  // A staging copy of more than one mip level throws, as a staging texture has one (as in MSVC's
  // C++ AMP).
  texture(const texture& src) restrict(cpu);
  texture(const texture& src, const __av& av) restrict(cpu);
  texture(const texture& src, const __av& av, const __av& associated_av) restrict(cpu);
  // NOLINTNEXTLINE(*-explicit-constructor)
  texture(const texture_view<_Tp, _Np>& src) restrict(cpu);
  texture(const texture_view<_Tp, _Np>& src, const __av& av) restrict(cpu);
  texture(const texture_view<_Tp, _Np>& src, const __av& av, const __av& associated_av) restrict(cpu);
  // NOLINTNEXTLINE(*-explicit-constructor)
  texture(const texture_view<const _Tp, _Np>& src) restrict(cpu);
  texture(const texture_view<const _Tp, _Np>& src, const __av& av) restrict(cpu);
  texture(const texture_view<const _Tp, _Np>& src, const __av& av, const __av& associated_av) restrict(cpu);
  texture(texture&& o) restrict(cpu) noexcept { __steal(o); }
  texture& operator=(const texture& o) restrict(cpu) {
    if(this != &o) {
      texture tmp(o);
      __release_tex();
      __steal(tmp);
    }
    return *this;
  }
  texture& operator=(texture&& o) restrict(cpu) noexcept {
    if(this != &o) {
      __release_tex();
      __steal(o);
    }
    return *this;
  }
  ~texture() restrict(cpu, amp) { __release(); }

  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator[](const index<_Np>& i) const restrict(amp) { return get(i); }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator[](int i0) const restrict(amp)
  requires (_Np == 1)
  {
    return get(index<1>(i0));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(const index<_Np>& i) const restrict(amp) { return get(i); }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(int i0) const restrict(amp)
  requires (_Np == 1)
  {
    return get(index<1>(i0));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(int i0, int i1) const restrict(amp)
  requires (_Np == 2)
  {
    return get(index<2>(i0, i1));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(int i0, int i1, int i2) const restrict(amp)
  requires (_Np == 3)
  {
    return get(index<3>(i0, i1, i2));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type get(const index<_Np>& i) const restrict(amp) { return details::__load<_Tp, _Np>(__m_slot, i, 0); }
  void set(const index<_Np>& i, const value_type& v) const restrict(amp) {
    static_assert(__traits::single_32bit_rw, "texture::set requires int, unsigned int or float elements; use texture_view");
    details::__store<_Tp, _Np>(__m_slot, i, v);
  }

  void* data() restrict(cpu) { return otoha_texture_data(__m_tex); }
  [[nodiscard]] const void* data() const restrict(cpu) { return otoha_texture_data(__m_tex); }

  __ext get_extent() const restrict(cpu, amp) { return __ext(__m_extent); }
  __declspec(property(get = get_extent)) __ext extent;
  __ext get_mipmap_extent(unsigned int mipmap_level) const restrict(cpu, amp) {
    details::__require_mip(mipmap_level < __m_mips);
    return details::__mip_extent<_Np>(__m_extent, mipmap_level);
  }
  // 0 for a texture made by direct3d::make_texture.
  [[nodiscard]] unsigned int get_bits_per_scalar_element() const restrict(cpu) { return __m_bits; }
  __declspec(property(get = get_bits_per_scalar_element)) unsigned int bits_per_scalar_element;
  [[nodiscard]] unsigned int get_mipmap_levels() const restrict(cpu, amp) { return __m_mips; }
  __declspec(property(get = get_mipmap_levels)) unsigned int mipmap_levels;
  [[nodiscard]] unsigned int get_data_length() const restrict(cpu) { return details::__data_length(__m_tex, 0, __m_mips); }
  __declspec(property(get = get_data_length)) unsigned int data_length;
  [[nodiscard]] unsigned int get_row_pitch() const restrict(cpu) {
    static_assert(_Np >= 2, "row_pitch requires a texture of rank 2 or 3");
    unsigned row = 0;
    unsigned depth = 0;
    otoha_texture_pitch(__m_tex, &row, &depth);
    return row;
  }
  __declspec(property(get = get_row_pitch)) unsigned int row_pitch;
  [[nodiscard]] unsigned int get_depth_pitch() const restrict(cpu) {
    static_assert(_Np == 3, "depth_pitch requires a texture of rank 3");
    unsigned row = 0;
    unsigned depth = 0;
    otoha_texture_pitch(__m_tex, &row, &depth);
    return depth;
  }
  __declspec(property(get = get_depth_pitch)) unsigned int depth_pitch;
  [[nodiscard]] __av get_accelerator_view() const restrict(cpu) { return __m_av; }
  __declspec(property(get = get_accelerator_view)) __av accelerator_view;
  [[nodiscard]] __av get_associated_accelerator_view() const restrict(cpu) { return (__m_associated.__m_impl != nullptr) ? __m_associated : __m_av; }
  __declspec(property(get = get_associated_accelerator_view)) __av associated_accelerator_view;

  void copy_to(texture& dest) const restrict(cpu);
  void copy_to(const writeonly_texture_view<_Tp, _Np>& dest) const restrict(cpu);

  // Kernel binding hooks (see nanoha's clang/lib/CodeGen/CGAMP.cpp).
  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) { static_cast<texture*>(self)->__m_slot = slot; }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) { otoha_bind_texture(ctx, static_cast<const texture*>(self)->__m_tex, 0, 0); }

  void __write(const void* src, size_t size) restrict(cpu);
  [[nodiscard]] otoha_texture __handle() const restrict(cpu) { return __m_tex; }
  [[nodiscard]] bool __is_staging() const restrict(cpu) { return __m_associated.__m_impl != nullptr; }
  // Another texture object for the same texels (the copy constructor makes new ones).
  texture __share() const restrict(cpu) {
    texture t;
    for(int d = 0; d < _Np; ++d)
      t.__m_extent[d] = __m_extent[d];
    t.__m_bits = __m_bits;
    t.__m_mips = __m_mips;
    t.__m_texel_size = __m_texel_size;
    t.__m_av = __m_av;
    t.__m_associated = __m_associated;
    t.__m_tex = __m_tex;
    otoha_texture_retain(t.__m_tex);
    return t;
  }

 private:
  texture() restrict(cpu) = default;

  static void __has_default_bits() restrict(cpu) {
    static_assert(__traits::default_bits != 0, "a texture of norm or unorm elements needs a bits_per_scalar_element argument");
  }
  template<typename It>
  static std::vector<_Tp> __elements(const __ext& ext, It first, It last) restrict(cpu) {
    static_assert(__traits::default_bits != 0, "a texture of norm or unorm elements cannot be made from iterators");
    std::vector<_Tp> data(first, last);
    if(data.size() < ext.size())
      throw runtime_exception("texture: the iterators supply fewer elements than the texture has", ::Concurrency::details::__e_invalidarg);
    data.resize(ext.size());
    return data;
  }
  unsigned __format_of(unsigned bits) restrict(cpu) {
    if(bits != 8 && bits != 16 && bits != 32 && bits != 64)
      throw runtime_exception("texture: bits_per_scalar_element must be 8, 16, 32 or 64", ::Concurrency::details::__e_invalidarg);
    const unsigned format = details::__format(__traits::kind, __traits::size, bits);
    if(format == 0u)
      throw unsupported_feature("invalid combination of texture value type and bits per scalar element");
    return format;
  }
  void __create(const __ext& ext, unsigned bits, unsigned mips, const void* init, const __av& av) restrict(cpu) {
    __make(ext, bits, __format_of(bits), 0, mips, init, av, nullptr);
  }
  void __create_staging(const __ext& ext, unsigned bits, const void* init, const __av& av, const __av& associated_av) restrict(cpu) {
    __make(ext, bits, __format_of(bits), 0, 1, init, av, &associated_av);
  }
  // A staging texture only where av is the cpu accelerator's and associated_av is not, as MSVC's
  // C++ AMP.
  void __make(const __ext& ext, unsigned bits, unsigned format, unsigned resource_format, unsigned mips, const void* init, const __av& av, const __av* associated_av)
      restrict(cpu) {
    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = ext[d];
    __m_bits = bits;
    __m_av = av;
    const std::array<unsigned, 3> e3 = details::__extent3<_Np>(ext);
    otoha_error err{};
    if((associated_av != nullptr) && details::__is_cpu(av) && ! details::__is_cpu(*associated_av)) {
      if(mips != 1) // as MSVC's C++ AMP
        throw runtime_exception("a staging texture has one mipmap level", ::Concurrency::details::__e_invalidarg);
      if(otoha_texture_create_staging(associated_av->__m_impl, _Np, e3.data(), format, init, &__m_tex, &err) != 0)
        details::__throw(err);
      __m_mips = 1;
      __m_associated = *associated_av;
    }
    else {
      if(otoha_texture_create(av.__m_impl, _Np, e3.data(), format, resource_format, mips, init, &__m_tex, &err) != 0)
        details::__throw(err);
      __m_mips = otoha_texture_mip_levels(__m_tex);
    }
    __m_texel_size = otoha_texture_texel_size(__m_tex);
  }
  void __make_copy(otoha_texture src, unsigned bits, unsigned src_mip, const __ext& ext, unsigned mips, const __av& av, const __av* associated_av) restrict(cpu);
  void __steal(texture& o) restrict(cpu) {
    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = o.__m_extent[d];
    __m_bits = o.__m_bits;
    __m_mips = o.__m_mips;
    __m_texel_size = o.__m_texel_size;
    __m_av = o.__m_av;
    __m_associated = o.__m_associated;
    __m_tex = o.__m_tex;
    o.__m_tex = nullptr;
  }
  void __release_tex() restrict(cpu) {
    if(__m_tex != nullptr)
      otoha_texture_release(__m_tex);
    __m_tex = nullptr;
  }
  void __release() restrict(cpu) { __release_tex(); }
  void __release() restrict(amp) {}

  unsigned __m_slot = 0;
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_extent[_Np] = {};
  unsigned __m_bits = 0;
  unsigned __m_mips = 1;
  unsigned __m_texel_size = 0;
  __av __m_av = __av::__adopt(nullptr);
  __av __m_associated = __av::__adopt(nullptr);
  otoha_texture __m_tex = nullptr;
};

template<typename _Tp, int _Np>
class [[clang::amp_resource]] texture_view {
  using __traits = details::__texel<_Tp>;
  template<typename, int>
  friend class texture_view;
  template<typename, int>
  friend class texture;

 public:
  static const int rank = _Np;
  using value_type = _Tp;
  using scalar_type = __traits::scalar_type;

  // NOLINTNEXTLINE(*-explicit-constructor)
  texture_view(texture<_Tp, _Np>& t, unsigned int mipmap_level = 0) restrict(cpu) { __from(t, mipmap_level); }
  // NOLINTNEXTLINE(*-explicit-constructor)
  texture_view(texture<_Tp, _Np>& t) restrict(amp) : __m_slot(t.__m_slot) {
    static_assert(__traits::size == 1, "a texture_view of elements with more than one scalar cannot be made in a restrict(amp) function");

    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = t.__m_extent[d];
  }
  texture_view(const texture_view& o) restrict(cpu, amp) { __copy(o); }
  texture_view& operator=(const texture_view& o) restrict(cpu, amp) {
    if(this != &o) {
      __release();
      __copy(o);
    }
    return *this;
  }
  ~texture_view() restrict(cpu, amp) { __release(); }

  void set(const index<_Np>& i, const value_type& v) const restrict(amp) { details::__store<_Tp, _Np>(__m_slot, i, v); }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type get(const index<_Np>& i) const restrict(amp) {
    static_assert(__traits::single_32bit_rw, "reading a texture_view<T, N> requires int, unsigned int or float elements");
    return details::__load<_Tp, _Np>(__m_slot, i, 0);
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator[](const index<_Np>& i) const restrict(amp) { return get(i); }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator[](int i0) const restrict(amp)
  requires (_Np == 1)
  {
    return get(index<1>(i0));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(const index<_Np>& i) const restrict(amp) { return get(i); }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(int i0) const restrict(amp)
  requires (_Np == 1)
  {
    return get(index<1>(i0));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(int i0, int i1) const restrict(amp)
  requires (_Np == 2)
  {
    return get(index<2>(i0, i1));
  }
  // NOLINTNEXTLINE(readability-const-return-type)
  const value_type operator()(int i0, int i1, int i2) const restrict(amp)
  requires (_Np == 3)
  {
    return get(index<3>(i0, i1, i2));
  }

  Concurrency::extent<_Np> get_extent() const restrict(cpu, amp) { return Concurrency::extent<_Np>(__m_extent); }
  __declspec(property(get = get_extent)) Concurrency::extent<_Np> extent;
  Concurrency::extent<_Np> get_mipmap_extent(unsigned int mipmap_level) const restrict(cpu, amp) {
    details::__require_mip(mipmap_level == 0);
    return get_extent();
  }
  [[nodiscard]] unsigned int get_mipmap_levels() const restrict(cpu, amp) { return 1; }
  __declspec(property(get = get_mipmap_levels)) unsigned int mipmap_levels;
  [[nodiscard]] unsigned int __get_mip_level() const restrict(cpu, amp) { return __m_mip; }
  [[nodiscard]] unsigned int get_bits_per_scalar_element() const restrict(cpu) { return __m_bits; }
  __declspec(property(get = get_bits_per_scalar_element)) unsigned int bits_per_scalar_element;
  [[nodiscard]] unsigned int get_data_length() const restrict(cpu) { return details::__data_length(__m_tex, __m_mip, 1); }
  __declspec(property(get = get_data_length)) unsigned int data_length;
  [[nodiscard]] Concurrency::accelerator_view get_accelerator_view() const restrict(cpu) { return details::__texture_av(__m_tex); }
  __declspec(property(get = get_accelerator_view)) Concurrency::accelerator_view accelerator_view;

  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) { static_cast<texture_view*>(self)->__m_slot = slot; }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) {
    const auto* v = static_cast<const texture_view*>(self);
    otoha_bind_texture(ctx, v->__m_tex, v->__m_mip, 1);
  }
  [[nodiscard]] otoha_texture __handle() const restrict(cpu) { return __m_tex; }

 private:
  void __from(texture<_Tp, _Np>& t, unsigned mip) restrict(cpu) {
    details::__require_not_staging(t.__is_staging());
    if(mip >= t.__m_mips)
      throw runtime_exception("texture_view: mipmap level out of range", ::Concurrency::details::__e_invalidarg);
    __m_tex = t.__m_tex;
    __m_mip = mip;
    __m_bits = t.__m_bits;
    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = (std::max)(1, t.__m_extent[d] >> mip);
    otoha_texture_retain(__m_tex);
  }
  void __copy(const texture_view& o) restrict(cpu, amp) {
    __m_slot = o.__m_slot;
    __m_mip = o.__m_mip;
    __m_bits = o.__m_bits;
    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = o.__m_extent[d];
    __m_tex = o.__m_tex;
    __retain();
  }
  void __retain() restrict(cpu) {
    if(__m_tex != nullptr)
      otoha_texture_retain(__m_tex);
  }
  void __retain() restrict(amp) {}
  void __release() restrict(cpu) {
    if(__m_tex != nullptr)
      otoha_texture_release(__m_tex);
    __m_tex = nullptr;
  }
  void __release() restrict(amp) {}

  unsigned __m_slot = 0;
  unsigned __m_mip = 0;
  unsigned __m_bits = 0;
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_extent[_Np] = {};
  otoha_texture __m_tex = nullptr;
};

template<typename _Tp, int _Np>
class [[clang::amp_resource]] texture_view<const _Tp, _Np> {
  using __traits = details::__texel<_Tp>;
  template<typename, int>
  friend class texture;

 public:
  static const int rank = _Np;
  using value_type = const _Tp;
  using scalar_type = __traits::scalar_type;
  using coordinates_type = short_vector<float, _Np>::type;
  using gather_return_type = short_vector<scalar_type, 4>::type;

  // NOLINTNEXTLINE(*-explicit-constructor)
  texture_view(const texture<_Tp, _Np>& t) restrict(cpu) { __from(t, 0, t.__m_mips); }
  // NOLINTNEXTLINE(*-explicit-constructor)
  texture_view(const texture<_Tp, _Np>& t) restrict(amp) : __m_slot(t.__m_slot), __m_levels(t.__m_mips) {
    static_assert(
        __traits::size > 1,
        "a texture_view<const T, N> of single-scalar elements cannot be made in a "
        "restrict(amp) function; use texture_view<T, N>");

    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = t.__m_extent[d];
  }
  texture_view(const texture<_Tp, _Np>& t, unsigned int most_detailed_mip, unsigned int mip_levels) restrict(cpu) { __from(t, most_detailed_mip, mip_levels); }
  // NOLINTNEXTLINE(*-explicit-constructor)
  texture_view(const texture_view<_Tp, _Np>& o) restrict(cpu) { __set(o.__m_tex, o.__m_bits, o.__m_extent, o.__m_mip, 1); }
  texture_view(const texture_view& o) restrict(cpu, amp) { __copy(o); }
  texture_view(const texture_view& o, unsigned int most_detailed_mip, unsigned int mip_levels) restrict(cpu) {
    if(most_detailed_mip >= o.__m_levels || mip_levels == 0 || mip_levels > o.__m_levels - most_detailed_mip)
      throw runtime_exception("texture_view: mipmap levels out of range", ::Concurrency::details::__e_invalidarg);
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    int e[_Np];
    for(int d = 0; d < _Np; ++d)
      e[d] = (std::max)(1, o.__m_extent[d] >> most_detailed_mip);
    __set(o.__m_tex, o.__m_bits, e, o.__m_mip + most_detailed_mip, mip_levels);
  }
  texture_view& operator=(const texture_view& o) restrict(cpu, amp) {
    if(this != &o) {
      __release();
      __copy(o);
    }
    return *this;
  }
  texture_view& operator=(const texture_view<_Tp, _Np>& o) restrict(cpu) { return *this = texture_view(o); }
  ~texture_view() restrict(cpu, amp) { __release(); }

  value_type operator[](const index<_Np>& i) const restrict(amp) { return get(i); }
  value_type operator[](int i0) const restrict(amp)
  requires (_Np == 1)
  {
    return get(index<1>(i0));
  }
  value_type operator()(const index<_Np>& i) const restrict(amp) { return get(i); }
  value_type operator()(int i0) const restrict(amp)
  requires (_Np == 1)
  {
    return get(index<1>(i0));
  }
  value_type operator()(int i0, int i1) const restrict(amp)
  requires (_Np == 2)
  {
    return get(index<2>(i0, i1));
  }
  value_type operator()(int i0, int i1, int i2) const restrict(amp)
  requires (_Np == 3)
  {
    return get(index<3>(i0, i1, i2));
  }
  value_type get(const index<_Np>& i, unsigned int mip_level = 0) const restrict(amp) { return details::__load<_Tp, _Np>(__m_slot, i, static_cast<int>(mip_level)); }

  Concurrency::extent<_Np> get_extent() const restrict(cpu, amp) { return Concurrency::extent<_Np>(__m_extent); }
  __declspec(property(get = get_extent)) Concurrency::extent<_Np> extent;
  Concurrency::extent<_Np> get_mipmap_extent(unsigned int mipmap_level) const restrict(cpu, amp) {
    details::__require_mip(mipmap_level < __m_levels);
    return details::__mip_extent<_Np>(__m_extent, mipmap_level);
  }
  [[nodiscard]] unsigned int __get_most_detailed_mip() const restrict(cpu, amp) { return __m_mip; }
  [[nodiscard]] unsigned int get_mipmap_levels() const restrict(cpu, amp) { return __m_levels; }
  __declspec(property(get = get_mipmap_levels)) unsigned int mipmap_levels;
  [[nodiscard]] unsigned int get_bits_per_scalar_element() const restrict(cpu) { return __m_bits; }
  __declspec(property(get = get_bits_per_scalar_element)) unsigned int bits_per_scalar_element;
  [[nodiscard]] unsigned int get_data_length() const restrict(cpu) { return details::__data_length(__m_tex, __m_mip, __m_levels); }
  __declspec(property(get = get_data_length)) unsigned int data_length;
  [[nodiscard]] Concurrency::accelerator_view get_accelerator_view() const restrict(cpu) { return details::__texture_av(__m_tex); }
  __declspec(property(get = get_accelerator_view)) Concurrency::accelerator_view accelerator_view;

  value_type sample(const sampler& s, const coordinates_type& coord, float level_of_detail = 0.0f) const restrict(amp)
  requires __traits::filterable
  {
    return details::__sample<_Tp, _Np>(__m_slot, s.__slot(), coord, level_of_detail);
  }
  template<filter_mode _Fp = filter_linear, address_mode _Ap = address_clamp>
  value_type sample(const coordinates_type& coord, float level_of_detail = 0.0f) const restrict(amp)
  requires __traits::filterable
  {
    static_assert(_Ap != address_border, "address_border needs a sampler object (spec 10.5.7)");
    static_assert(_Fp != filter_unknown && _Ap != address_unknown, "sample: unknown filter or address mode");
    return details::__sample<_Tp, _Np>(__m_slot, 0x80000000u | static_cast<unsigned>(_Fp) | (static_cast<unsigned>(_Ap) << 16u), coord, level_of_detail);
  }
#define NANOHA_GATHER(NAME, C) \
  const gather_return_type NAME(const sampler& s, const coordinates_type& coord) const restrict(amp) { \
    static_assert((C) < details::__texel<_Tp>::size, #NAME " needs a texture with more components"); \
    return details::__gather<_Tp, _Np>(__m_slot, s.__slot(), C, coord); \
  } \
  template<address_mode _Ap = address_clamp> \
  const gather_return_type NAME(const coordinates_type& coord) const restrict(amp) { \
    static_assert((C) < details::__texel<_Tp>::size, #NAME " needs a texture with more components"); \
    static_assert(_Ap != address_border, "address_border needs a sampler object (spec 10.5.8)"); \
    static_assert(_Ap != address_unknown, "gather: unknown address mode"); \
    return details::__gather<_Tp, _Np>(__m_slot, 0x80000000u | static_cast<unsigned>(filter_point) | (static_cast<unsigned>(_Ap) << 16u), C, coord); \
  }
  NANOHA_GATHER(gather_red, 0)
  NANOHA_GATHER(gather_green, 1)
  NANOHA_GATHER(gather_blue, 2)
  NANOHA_GATHER(gather_alpha, 3)
#undef NANOHA_GATHER

  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) { static_cast<texture_view*>(self)->__m_slot = slot; }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) {
    const auto* v = static_cast<const texture_view*>(self);
    otoha_bind_texture(ctx, v->__m_tex, v->__m_mip, v->__m_levels);
  }
  [[nodiscard]] otoha_texture __handle() const restrict(cpu) { return __m_tex; }

 private:
  void __from(const texture<_Tp, _Np>& t, unsigned mip, unsigned levels) restrict(cpu) {
    details::__require_not_staging(t.__is_staging());
    if(mip >= t.__m_mips || levels == 0 || levels > t.__m_mips - mip)
      throw runtime_exception("texture_view: mipmap levels out of range", ::Concurrency::details::__e_invalidarg);
    // NOLINTNEXTLINE(*-avoid-c-arrays)
    int e[_Np];
    for(int d = 0; d < _Np; ++d)
      e[d] = (std::max)(1, t.__m_extent[d] >> mip);
    __set(t.__m_tex, t.__m_bits, e, mip, levels);
  }
  void __set(otoha_texture t, unsigned bits, const int* e, unsigned mip, unsigned levels) restrict(cpu) {
    __m_tex = t;
    __m_bits = bits;
    __m_mip = mip;
    __m_levels = levels;
    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = e[d];
    otoha_texture_retain(__m_tex);
  }
  void __copy(const texture_view& o) restrict(cpu, amp) {
    __m_slot = o.__m_slot;
    __m_mip = o.__m_mip;
    __m_levels = o.__m_levels;
    __m_bits = o.__m_bits;
    for(int d = 0; d < _Np; ++d)
      __m_extent[d] = o.__m_extent[d];
    __m_tex = o.__m_tex;
    __retain();
  }
  void __retain() restrict(cpu) {
    if(__m_tex != nullptr)
      otoha_texture_retain(__m_tex);
  }
  void __retain() restrict(amp) {}
  void __release() restrict(cpu) {
    if(__m_tex != nullptr)
      otoha_texture_release(__m_tex);
    __m_tex = nullptr;
  }
  void __release() restrict(amp) {}

  unsigned __m_slot = 0;
  unsigned __m_mip = 0;
  unsigned __m_levels = 0;
  unsigned __m_bits = 0;
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  int __m_extent[_Np] = {};
  otoha_texture __m_tex = nullptr;
};

template<typename _Tp, int _Np>
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class [[clang::amp_resource]] writeonly_texture_view {
 public:
  static const int rank = _Np;
  using value_type = _Tp;
  using scalar_type = details::__texel<_Tp>::scalar_type;

  // NOLINTNEXTLINE(*-explicit-constructor)
  writeonly_texture_view(texture<_Tp, _Np>& t) restrict(cpu) : __m_view(t) {}
  // NOLINTNEXTLINE(*-explicit-constructor)
  writeonly_texture_view(texture<_Tp, _Np>& t) restrict(amp) : __m_view(t) {
    static_assert(
        details::__texel<_Tp>::size == 1,
        "a writeonly_texture_view of elements with more than one scalar "
        "cannot be made in a restrict(amp) function");
  }
  writeonly_texture_view(const writeonly_texture_view& o) restrict(cpu, amp) = default;
  writeonly_texture_view& operator=(const writeonly_texture_view& o) restrict(cpu, amp) = default;

  void set(const index<_Np>& i, const value_type& v) const restrict(amp) { __m_view.set(i, v); }
  Concurrency::extent<_Np> get_extent() const restrict(cpu, amp) { return __m_view.get_extent(); }
  __declspec(property(get = get_extent)) Concurrency::extent<_Np> extent;
  [[nodiscard]] unsigned int get_bits_per_scalar_element() const restrict(cpu) { return __m_view.get_bits_per_scalar_element(); }
  __declspec(property(get = get_bits_per_scalar_element)) unsigned int bits_per_scalar_element;
  [[nodiscard]] unsigned int get_data_length() const restrict(cpu) { return __m_view.get_data_length(); }
  __declspec(property(get = get_data_length)) unsigned int data_length;
  [[nodiscard]] Concurrency::accelerator_view get_accelerator_view() const restrict(cpu) { return __m_view.get_accelerator_view(); }
  __declspec(property(get = get_accelerator_view)) Concurrency::accelerator_view accelerator_view;
  // Not in the specification's synopsis; MSVC has them (one level, as the view writes one).
  Concurrency::extent<_Np> get_mipmap_extent(unsigned int mipmap_level) const restrict(cpu, amp) { return __m_view.get_mipmap_extent(mipmap_level); }
  [[nodiscard]] unsigned int get_mipmap_levels() const restrict(cpu, amp) { return __m_view.get_mipmap_levels(); }
  __declspec(property(get = get_mipmap_levels)) unsigned int mipmap_levels;

  static void __amp_device_bind(void* self, unsigned slot) restrict(amp) {
    texture_view<_Tp, _Np>::__amp_device_bind(&static_cast<writeonly_texture_view*>(self)->__m_view, slot);
  }
  static void __cdecl __amp_host_bind(const void* self, void* ctx) restrict(cpu) {
    texture_view<_Tp, _Np>::__amp_host_bind(&static_cast<const writeonly_texture_view*>(self)->__m_view, ctx);
  }
  [[nodiscard]] otoha_texture __handle() const restrict(cpu) { return __m_view.__handle(); }
  const texture_view<_Tp, _Np>& __view() const restrict(cpu) { return __m_view; }

 private:
  texture_view<_Tp, _Np> __m_view;
};

namespace details {

struct __tex_box {
  otoha_texture tex = nullptr;
  unsigned mip = 0;
  std::array<unsigned, 3> off = {0, 0, 0};
  std::array<unsigned, 3> ext = {1, 1, 1};
};

template<int _Np>
__tex_box __mip_box(otoha_texture t, const Concurrency::extent<_Np>& e, unsigned mip) {
  __tex_box b;
  b.tex = t;
  b.mip = mip;
  b.ext = __extent3<_Np>(e);
  for(unsigned& x : b.ext)
    x = (std::max)(1u, x >> mip);
  return b;
}
template<typename _Tp, int _Np>
__tex_box __box(const texture<_Tp, _Np>& t) {
  return __mip_box<_Np>(t.__handle(), t.get_extent(), 0);
}
template<int _Np>
__tex_box __level_box(otoha_texture t, const Concurrency::extent<_Np>& level_extent, unsigned mip) {
  __tex_box b;
  b.tex = t;
  b.mip = mip;
  b.ext = __extent3<_Np>(level_extent);
  return b;
}
template<typename _Tp, int _Np>
__tex_box __box(const texture_view<_Tp, _Np>& v) {
  return __level_box<_Np>(v.__handle(), v.get_extent(), v.__get_mip_level());
}
template<typename _Tp, int _Np>
__tex_box __box(const texture_view<const _Tp, _Np>& v) {
  return __level_box<_Np>(v.__handle(), v.get_extent(), v.__get_most_detailed_mip());
}
template<typename _Tp, int _Np>
__tex_box __box(const writeonly_texture_view<_Tp, _Np>& v) {
  return __box(v.__view());
}
template<typename _Sp, int _Np>
__tex_box __box(const _Sp& s, const index<_Np>& offset, const Concurrency::extent<_Np>& ext) {
  Concurrency::details::__require_section(s.get_extent(), offset, ext);
  __tex_box b = __box(s);
  b.ext = __extent3<_Np>(ext);
  b.off[0] = static_cast<unsigned>(offset[_Np - 1]);
  b.off[1] = _Np >= 2 ? static_cast<unsigned>(offset[_Np >= 2 ? _Np - 2 : 0]) : 0;
  b.off[2] = _Np == 3 ? static_cast<unsigned>(offset[0]) : 0;
  return b;
}

// Nonzero on a thread that calls copy() for the errors of its arguments only (copy_async, whose
// worker could report them through the completion_future alone).
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
inline thread_local int __only_check = 0;
inline void __require_bytes(const __tex_box& b, size_t size) {
  std::uint64_t bytes = 0;
  otoha_error err{};
  if(otoha_texture_box_bytes(b.tex, b.mip, b.off.data(), b.ext.data(), &bytes, &err) != 0)
    __throw(err);
  if(size < bytes)
    throw runtime_exception("copy: the host memory is smaller than the texels", ::Concurrency::details::__e_invalidarg);
}

inline void __read_box(const __tex_box& b, void* dst, size_t size) {
  __require_bytes(b, size);
  if(__only_check != 0)
    return;
  otoha_error err{};
  if(otoha_texture_read_region(b.tex, b.mip, b.off.data(), b.ext.data(), dst, size, &err) != 0)
    __throw(err);
}
inline void __require_copy(otoha_texture src, otoha_texture dst) {
  otoha_error err{};
  if(otoha_texture_check_copy(src, dst, &err) != 0)
    __throw(err);
}
inline void __write_box(const __tex_box& b, const void* src, size_t size) {
  __require_bytes(b, size);
  if(__only_check != 0)
    return __require_copy(nullptr, b.tex);
  otoha_error err{};
  if(otoha_texture_write_region(b.tex, b.mip, b.off.data(), b.ext.data(), src, size, &err) != 0)
    __throw(err);
}
inline void __copy_box(const __tex_box& src, const __tex_box& dst) {
  if(__only_check != 0)
    return __require_copy(src.tex, dst.tex);
  otoha_error err{};
  if(otoha_texture_copy_region(src.tex, src.mip, src.off.data(), dst.tex, dst.mip, dst.off.data(), src.ext.data(), &err) != 0)
    __throw(err);
}
template<int _Np>
void __copy_mips(otoha_texture src, otoha_texture dst, const Concurrency::extent<_Np>& e, unsigned mips) {
  for(unsigned m = 0; m < mips; ++m)
    __copy_box(__mip_box<_Np>(src, e, m), __mip_box<_Np>(dst, e, m));
}

template<typename _Tp, int _Np>
unsigned __levels(const texture<_Tp, _Np>& t) {
  return t.get_mipmap_levels();
}
template<typename _Tp, int _Np>
unsigned __levels(const texture_view<_Tp, _Np>&) {
  return 1;
}
template<typename _Tp, int _Np>
unsigned __levels(const texture_view<const _Tp, _Np>& v) {
  return v.get_mipmap_levels();
}
template<typename _Tp, int _Np>
unsigned __levels(const writeonly_texture_view<_Tp, _Np>&) {
  return 1;
}
// The box of a copy to or from host memory, which needs one mip level (as MSVC's C++ AMP).
template<typename _Sp, typename... _Ap>
__tex_box __host_box(const _Sp& s, const _Ap&... a) {
  if(__levels(s) != 1)
    throw runtime_exception("copy: a texture of more than one mipmap level cannot be copied to or from host memory", ::Concurrency::details::__e_invalidarg);
  return __box(s, a...);
}
template<typename _Sp>
__tex_box __box_level(const _Sp& s, unsigned m) {
  constexpr int __n = _Sp::rank;
  Concurrency::extent<__n> e = s.get_extent();
  for(int d = 0; d < __n; ++d)
    e[d] = (std::max)(1, e[d] >> m);
  __tex_box b = __box(s);
  b.mip += m;
  b.ext = __extent3<__n>(e);
  return b;
}

template<typename _Xp>
struct __tex_traits {
  static const bool source = false, dest = false;
};
template<typename _Tp, int _Np>
struct __tex_traits<texture<_Tp, _Np>> {
  static const bool source = true, dest = true;
  using value_type = _Tp;
};
template<typename _Tp, int _Np>
struct __tex_traits<texture_view<_Tp, _Np>> {
  static const bool source = true, dest = ! std::is_const_v<_Tp>;
  using value_type = std::remove_const_t<_Tp>;
};
template<typename _Tp, int _Np>
struct __tex_traits<writeonly_texture_view<_Tp, _Np>> {
  static const bool source = false, dest = true;
  using value_type = _Tp;
};
template<typename _Xp>
struct __is_texture : std::false_type {};
template<typename _Tp, int _Np>
struct __is_texture<texture<_Tp, _Np>> : std::true_type {};
// D writable: a view (const or not, it is a handle), or a texture that is not const.
template<typename _Dp, typename _Xp = std::remove_reference_t<_Dp>>
constexpr bool __tex_writable = __tex_traits<std::remove_cv_t<_Xp>>::dest && ! (std::is_const_v<_Xp> && __is_texture<std::remove_cv_t<_Xp>>::value);
template<typename _Sp, typename _Dp>
constexpr bool __tex_copyable = __tex_traits<_Sp>::source && __tex_writable<_Dp>;

} // namespace details

template<typename _Tp, int _Np>
void texture<_Tp, _Np>::__write(const void* src, size_t size) restrict(cpu) {
  // Only constructors call this, and one that throws does not run the destructor.
  try {
    details::__write_box(details::__mip_box<_Np>(__m_tex, get_extent(), 0), src, size);
  }
  catch(...) {
    __release_tex();
    throw;
  }
}
template<typename _Tp, int _Np>
void texture<_Tp, _Np>::__make_copy(otoha_texture src, unsigned bits, unsigned src_mip, const __ext& ext, unsigned mips, const __av& av, const __av* associated_av)
    restrict(cpu) {
  // The copy of a texture of the application (bits 0) has its format, not the TYPELESS one.
  __make(ext, bits, otoha_texture_format(src), (bits != 0u) ? 0 : otoha_texture_resource_format(src), mips, nullptr, av, associated_av);
  // Only constructors call this, and one that throws does not run the destructor.
  try {
    for(unsigned k = 0; k < __m_mips; ++k) {
      const __ext e = details::__mip_extent<_Np>(__m_extent, k);
      details::__copy_box(details::__level_box<_Np>(src, e, src_mip + k), details::__level_box<_Np>(__m_tex, e, k));
    }
  }
  catch(...) {
    __release_tex();
    throw;
  }
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture& src) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, 0, src.get_extent(), src.__m_mips, src.__m_av, src.__is_staging() ? &src.__m_associated : nullptr);
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture& src, const __av& av) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, 0, src.get_extent(), src.__m_mips, av, nullptr);
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture& src, const __av& av, const __av& associated_av) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, 0, src.get_extent(), src.__m_mips, av, &associated_av);
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture_view<_Tp, _Np>& src) restrict(cpu) : texture(src, src.get_accelerator_view()) {}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture_view<_Tp, _Np>& src, const __av& av) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, src.__m_mip, src.get_extent(), 1, av, nullptr);
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture_view<_Tp, _Np>& src, const __av& av, const __av& associated_av) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, src.__m_mip, src.get_extent(), 1, av, &associated_av);
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture_view<const _Tp, _Np>& src) restrict(cpu) : texture(src, src.get_accelerator_view()) {}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture_view<const _Tp, _Np>& src, const __av& av) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, src.__m_mip, src.get_extent(), src.__m_levels, av, nullptr);
}
template<typename _Tp, int _Np>
texture<_Tp, _Np>::texture(const texture_view<const _Tp, _Np>& src, const __av& av, const __av& associated_av) restrict(cpu) {
  __make_copy(src.__m_tex, src.__m_bits, src.__m_mip, src.get_extent(), src.__m_levels, av, &associated_av);
}
template<typename _Tp, int _Np>
void texture<_Tp, _Np>::copy_to(texture& dest) const restrict(cpu) {
  if(dest.get_extent() != get_extent() || dest.__m_mips != __m_mips || dest.__m_texel_size != __m_texel_size)
    throw runtime_exception("copy_to: the textures differ in extent, texel size or mip levels", ::Concurrency::details::__e_invalidarg);
  details::__copy_mips<_Np>(__m_tex, dest.__m_tex, get_extent(), __m_mips);
}
template<typename _Tp, int _Np>
void texture<_Tp, _Np>::copy_to(const writeonly_texture_view<_Tp, _Np>& dest) const restrict(cpu) {
  if(__m_mips != 1 || dest.get_extent() != get_extent() || otoha_texture_texel_size(dest.__handle()) != __m_texel_size)
    throw runtime_exception("copy_to: the texture has several mip levels, or differs in extent or texel size", ::Concurrency::details::__e_invalidarg);
  details::__copy_box(details::__box(*this), details::__box(dest));
}

template<typename _Tp, int _Np>
void copy(const texture<_Tp, _Np>& src, void* dst, unsigned int dst_byte_size) {
  details::__read_box(details::__host_box(src), dst, dst_byte_size);
}
template<typename _Tp, int _Np>
void copy(const texture<_Tp, _Np>& src, const index<_Np>& src_offset, const Concurrency::extent<_Np>& copy_extent, void* dst, unsigned int dst_byte_size) {
  details::__read_box(details::__host_box(src, src_offset, copy_extent), dst, dst_byte_size);
}
template<typename _Tp, int _Np>
void copy(const texture_view<_Tp, _Np>& src, void* dst, unsigned int dst_byte_size) {
  details::__read_box(details::__host_box(src), dst, dst_byte_size);
}
template<typename _Tp, int _Np>
void copy(const texture_view<_Tp, _Np>& src, const index<_Np>& src_offset, const Concurrency::extent<_Np>& copy_extent, void* dst, unsigned int dst_byte_size) {
  details::__read_box(details::__host_box(src, src_offset, copy_extent), dst, dst_byte_size);
}
template<typename _Tp, int _Np>
void copy(const void* src, unsigned int src_byte_size, texture<_Tp, _Np>& dst) {
  details::__write_box(details::__host_box(dst), src, src_byte_size);
}
template<typename _Tp, int _Np>
void copy(const void* src, unsigned int src_byte_size, texture<_Tp, _Np>& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  details::__write_box(details::__host_box(dst, dst_offset, copy_extent), src, src_byte_size);
}
template<typename _Tp, int _Np>
requires (! std::is_const_v<_Tp>)
void copy(const void* src, unsigned int src_byte_size, const texture_view<_Tp, _Np>& dst) {
  details::__write_box(details::__host_box(dst), src, src_byte_size);
}
template<typename _Tp, int _Np>
requires (! std::is_const_v<_Tp>)
void copy(const void* src, unsigned int src_byte_size, const texture_view<_Tp, _Np>& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  details::__write_box(details::__host_box(dst, dst_offset, copy_extent), src, src_byte_size);
}
template<typename _Tp, int _Np>
void copy(const void* src, unsigned int src_byte_size, const writeonly_texture_view<_Tp, _Np>& dst) {
  details::__write_box(details::__host_box(dst), src, src_byte_size);
}
template<typename _Tp, int _Np>
void copy(
    const void* src, unsigned int src_byte_size, const writeonly_texture_view<_Tp, _Np>& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  details::__write_box(details::__host_box(dst, dst_offset, copy_extent), src, src_byte_size);
}

template<typename _Tp, int _Np>
void copy(const texture<_Tp, _Np>& src, texture<_Tp, _Np>& dst) {
  src.copy_to(dst);
}
template<typename _Sp, typename _Dp>
requires details::__tex_copyable<_Sp, _Dp>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
void copy(const _Sp& src, _Dp&& dst) {
  static_assert(
      std::is_same_v<typename details::__tex_traits<_Sp>::value_type, typename details::__tex_traits<std::remove_cvref_t<_Dp>>::value_type>,
      "copy: the textures have different value types");
  const unsigned levels = details::__levels(src);
  if(src.get_extent() != dst.get_extent() || levels != details::__levels(dst) || otoha_texture_texel_size(src.__handle()) != otoha_texture_texel_size(dst.__handle()))
    throw runtime_exception("copy: the textures differ in extent, texel size or mip levels", ::Concurrency::details::__e_invalidarg);
  for(unsigned m = 0; m < levels; ++m)
    details::__copy_box(details::__box_level(src, m), details::__box_level(dst, m));
}
template<typename _Sp, typename _Dp, int _Np>
requires details::__tex_copyable<_Sp, _Dp>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
void copy(const _Sp& src, const index<_Np>& src_offset, _Dp&& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  static_assert(
      std::is_same_v<typename details::__tex_traits<_Sp>::value_type, typename details::__tex_traits<std::remove_cvref_t<_Dp>>::value_type>,
      "copy: the textures have different value types");
  const details::__tex_box from = details::__box(src, src_offset, copy_extent);
  const details::__tex_box to = details::__box(dst, dst_offset, copy_extent);
  if(from.tex == to.tex && from.mip == to.mip)
    throw runtime_exception("copy: the source and the destination are the same texture", ::Concurrency::details::__e_invalidarg);
  if(details::__levels(src) != 1 || details::__levels(dst) != 1)
    throw runtime_exception("copy: a section copy needs textures of one mip level", ::Concurrency::details::__e_invalidarg);
  if(otoha_texture_texel_size(from.tex) != otoha_texture_texel_size(to.tex))
    throw runtime_exception("copy: the textures differ in texel size", ::Concurrency::details::__e_invalidarg);
  details::__copy_box(from, to);
}

namespace details {
template<typename _Tp, typename InputIt>
void __copy_from_elements(InputIt first, InputIt last, const __tex_box& b) {
  const size_t n = static_cast<size_t>(b.ext[0]) * b.ext[1] * b.ext[2];
  if(otoha_texture_texel_size(b.tex) != sizeof(_Tp))
    throw runtime_exception("copy: texture texels are not value_type objects; copy from raw memory instead", ::Concurrency::details::__e_invalidarg);
  const char* const few = "copy: not enough source elements";
  if constexpr(std::is_base_of_v<std::forward_iterator_tag, typename std::iterator_traits<InputIt>::iterator_category>)
    if(static_cast<size_t>(std::distance(first, last)) < n)
      throw runtime_exception(few, ::Concurrency::details::__e_invalidarg);
  if(__only_check)
    return __require_copy(nullptr, b.tex);
  std::vector<_Tp> data(first, last);
  if(data.size() < n)
    throw runtime_exception(few, ::Concurrency::details::__e_invalidarg);
  __write_box(b, data.data(), n * sizeof(_Tp));
}
} // namespace details

template<Concurrency::details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, InputIt last, texture<_Tp, _Np>& dst) {
  details::__copy_from_elements<_Tp>(first, last, details::__host_box(dst));
}
template<Concurrency::details::__iterator InputIt, typename _Tp, int _Np>
requires (! std::is_const_v<_Tp>)
void copy(InputIt first, InputIt last, const texture_view<_Tp, _Np>& dst) {
  details::__copy_from_elements<_Tp>(first, last, details::__host_box(dst));
}
template<Concurrency::details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, InputIt last, const writeonly_texture_view<_Tp, _Np>& dst) {
  details::__copy_from_elements<_Tp>(first, last, details::__host_box(dst));
}
template<Concurrency::details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, InputIt last, texture<_Tp, _Np>& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  details::__copy_from_elements<_Tp>(first, last, details::__host_box(dst, dst_offset, copy_extent));
}
template<Concurrency::details::__iterator InputIt, typename _Tp, int _Np>
requires (! std::is_const_v<_Tp>)
void copy(InputIt first, InputIt last, const texture_view<_Tp, _Np>& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  details::__copy_from_elements<_Tp>(first, last, details::__host_box(dst, dst_offset, copy_extent));
}
template<Concurrency::details::__iterator InputIt, typename _Tp, int _Np>
void copy(InputIt first, InputIt last, const writeonly_texture_view<_Tp, _Np>& dst, const index<_Np>& dst_offset, const Concurrency::extent<_Np>& copy_extent) {
  details::__copy_from_elements<_Tp>(first, last, details::__host_box(dst, dst_offset, copy_extent));
}
namespace details {
template<typename _Tp, typename OutputIt>
void __copy_to_elements(const __tex_box& b, OutputIt dst) {
  const size_t n = static_cast<size_t>(b.ext[0]) * b.ext[1] * b.ext[2];
  if(otoha_texture_texel_size(b.tex) != sizeof(_Tp))
    throw runtime_exception("copy: texture texels are not value_type objects; copy to raw memory instead", ::Concurrency::details::__e_invalidarg);
  if(__only_check)
    return;
  std::vector<_Tp> data(n);
  __read_box(b, data.data(), n * sizeof(_Tp));
  std::copy(data.begin(), data.end(), dst);
}
} // namespace details
template<typename _Sp, Concurrency::details::__iterator OutputIt>
requires details::__tex_traits<_Sp>::source
void copy(const _Sp& src, const index<_Sp::rank>& src_offset, const Concurrency::extent<_Sp::rank>& copy_extent, OutputIt dst) {
  details::__copy_to_elements<typename details::__tex_traits<_Sp>::value_type>(details::__host_box(src, src_offset, copy_extent), dst);
}
template<typename _Sp, Concurrency::details::__iterator OutputIt>
requires details::__tex_traits<_Sp>::source
void copy(const _Sp& src, OutputIt dst) {
  details::__copy_to_elements<typename details::__tex_traits<_Sp>::value_type>(details::__host_box(src), dst);
}

namespace details {
// Another texture object for the same texels, so that the caller's may go before the copy is done.
// Moved only: a copy of a texture would have new texels.
template<typename _Xp>
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
struct __async_texture {
  explicit __async_texture(_Xp& t) : __m_texture(t.__share()) {}
  __async_texture(__async_texture&&) = default;
  __async_texture(const __async_texture&) = delete;
  std::remove_const_t<_Xp> __m_texture;
};
template<typename _Xp>
std::decay_t<_Xp> __async_arg(_Xp&& x) {
  return std::forward<_Xp>(x);
}
template<typename _Tp, int _Np>
__async_texture<texture<_Tp, _Np>> __async_arg(texture<_Tp, _Np>& t) {
  return __async_texture<texture<_Tp, _Np>>(t);
}
template<typename _Tp, int _Np>
__async_texture<const texture<_Tp, _Np>> __async_arg(const texture<_Tp, _Np>& t) {
  return __async_texture<const texture<_Tp, _Np>>(t);
}
template<typename _Xp>
_Xp& __unwrap(_Xp& x) {
  return x;
}
template<typename _Xp>
_Xp& __unwrap(__async_texture<_Xp>& a) {
  return a.__m_texture;
}
} // namespace details

template<typename... Args>
requires requires(Args&&... args) { graphics::copy(std::forward<Args>(args)...); }
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
completion_future copy_async(Args&&... args) {
  {
    // NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
    struct check_scope {
      check_scope() { ++details::__only_check; }
      ~check_scope() { --details::__only_check; }
    } check;
    graphics::copy(args...);
  }
  return Concurrency::details::__async([t = std::make_tuple(details::__async_arg(std::forward<Args>(args))...)]() mutable {
    std::apply([](auto&... a) { graphics::copy(details::__unwrap(a)...); }, t);
  });
}

namespace direct3d {

template<typename _Tp, int _Np>
texture<_Tp, _Np> make_texture(const Concurrency::accelerator_view& av, const IUnknown* d3d_texture, DXGI_FORMAT view_format) {
  texture<_Tp, _Np> t;
  otoha_error err{};
  unsigned dim = 0;
  std::array<unsigned, 3> e3{};
  unsigned mips = 0;
  unsigned texel = 0;
  if(otoha_texture_from_d3d(
         av.__m_impl,
         // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
         const_cast<IUnknown*>(d3d_texture),
         static_cast<unsigned>(view_format),
         static_cast<otoha_element>(details::__texel<_Tp>::kind),
         &t.__m_tex,
         &dim,
         e3.data(),
         &mips,
         &texel,
         &err))
    details::__throw(err);
  if(static_cast<int>(dim) != _Np) // t releases the texture
    throw runtime_exception("make_texture: texture rank does not match", ::Concurrency::details::__e_invalidarg);
  const Concurrency::extent<_Np> ext = details::__extent_n<_Np>(e3);
  for(int d = 0; d < _Np; ++d)
    t.__m_extent[d] = ext[d];
  t.__m_bits = 0;
  t.__m_mips = mips;
  t.__m_texel_size = texel;
  t.__m_av = av;
  if(otoha_texture_is_staging(t.__m_tex)) {
    t.__m_av = accelerator(accelerator::cpu_accelerator).default_view;
    t.__m_associated = av;
  }
  return t;
}

// The texture of one C++ AMP made is TYPELESS: a view of it names its format.
template<typename _Tp, int _Np>
IUnknown* get_texture(const texture<_Tp, _Np>& t) {
  return static_cast<IUnknown*>(otoha_texture_get_d3d(t.__handle()));
}
template<typename _Tp, int _Np>
IUnknown* get_texture(const texture_view<_Tp, _Np>& v) {
  return static_cast<IUnknown*>(otoha_texture_get_d3d(v.__handle()));
}
template<typename _Tp, int _Np>
IUnknown* get_texture(const writeonly_texture_view<_Tp, _Np>& v) {
  return static_cast<IUnknown*>(otoha_texture_get_d3d(v.__handle()));
}

inline sampler make_sampler(const IUnknown* d3d_sampler) {
  otoha_sampler_desc d{};
  otoha_error err{};
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
  if(otoha_sampler_from_d3d(const_cast<IUnknown*>(d3d_sampler), &d, &err) != 0)
    Concurrency::details::__throw(err);
  return sampler::__from_desc(d);
}
inline IUnknown* get_sampler(const Concurrency::accelerator_view& av, const sampler& s) {
  otoha_error err{};
  void* p = otoha_sampler_get_d3d(av.__m_impl, &s.__desc(), &err);
  if(p == nullptr)
    Concurrency::details::__throw(err);
  return static_cast<IUnknown*>(p);
}

// Not in <amp.h>'s Concurrency::direct3d as the specification says: its vector types are those of
// graphics::direct3d, as in MSVC.
inline uint_4 msad4(unsigned int reference, uint_2 source, uint_4 accum) restrict(amp) {
  // NOLINTNEXTLINE(*-avoid-c-arrays)
  unsigned sum[4];
#pragma unroll
  for(unsigned k = 0; k < 4; ++k) {
    const unsigned s = k == 0 ? source.x : (source.x >> (8u * k)) | (source.y << (32u - (8u * k)));
    unsigned t = 0;
#pragma unroll
    for(unsigned b = 0; b < 4; ++b) {
      const unsigned r = (reference >> (8u * b)) & 0xffu;
      const unsigned v = (s >> (8u * b)) & 0xffu;
      if(r != 0u)
        t += r > v ? r - v : v - r;
    }
    sum[k] = t;
  }
  // NOLINTNEXTLINE(modernize-return-braced-init-list): it changes the shader code.
  return uint_4(accum.x + sum[0], accum.y + sum[1], accum.z + sum[2], accum.w + sum[3]);
}
} // namespace direct3d

} // namespace Concurrency::graphics

#endif  // _NANOHA_AMP_GRAPHICS_H
