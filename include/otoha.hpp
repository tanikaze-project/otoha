// The caller's CRT may differ: no library types, exceptions or ownership cross this interface.
#ifndef OTOHA_HPP
#define OTOHA_HPP

#include <stddef.h>
#include <cstdint>

#include <type_traits>

#ifdef OTOHA_BUILD
#define OTOHA_API __declspec(dllexport)
#else
#define OTOHA_API __declspec(dllimport)
#endif
// The calling convention of the runtime's functions and of those it calls, whatever the default
// of the caller's translation unit is (/Gv).
#define OTOHA_CALL __cdecl

extern "C" {

// The version of this interface: its number is in the DLL's name, and the DLL exports a function of
// this name, which <amp.h> imports, so that a program built with another version of this header
// does not link with, or start with, this DLL. A new one with every change of the interface.
#define OTOHA_INTERFACE otoha_interface_0
OTOHA_API void OTOHA_CALL OTOHA_INTERFACE() noexcept;

using otoha_view = struct otoha_view_impl*;
using otoha_av = struct otoha_av_impl*;
using otoha_accel = struct otoha_accel_impl*;
using otoha_texture = struct otoha_texture_impl*;

// A C++ exception is reported here: E_OUTOFMEMORY where host memory ran out, else E_FAIL.
struct otoha_error {
  // NOLINTNEXTLINE(google-runtime-int)
  long hresult;
  // NOLINTNEXTLINE(google-runtime-int)
  long removed_reason;
  // Nonzero: operator new failed for an object the runtime keeps for itself, for which the headers
  // throw std::bad_alloc. Other memory that cannot be had is E_OUTOFMEMORY without it.
  int host_heap;
  char message[256];
};

// The whole message of err, which the runtime last set on this thread. Valid until the next call of
// the runtime on this thread.
OTOHA_API const char* OTOHA_CALL otoha_error_text(const otoha_error* err) noexcept;

enum class otoha_fixup_flag : unsigned {
  none = 0,
  by_reference = 1,
};

// Fixup entry and kernel record emitted by the compiler (nanoha's clang/lib/CodeGen/CGAMP.h).
struct otoha_fixup {
  unsigned closure_offset;
  otoha_fixup_flag flags;
  unsigned copy_offset;
  unsigned copy_size;
  void(OTOHA_CALL* host_bind)(const void* self, void* ctx);
};

struct otoha_kernel_record {
  const void* image;
  unsigned image_size;
  unsigned kernel_index;
  unsigned closure_size;
  unsigned fixup_count;
  const otoha_fixup* fixups;
};

// Returns 0 on success; on failure fills *err and returns nonzero. Every function that returns an
// otoha_av (directly or through out) hands the caller a reference, which otoha_av_release gives
// back.
OTOHA_API int OTOHA_CALL otoha_default_view(otoha_av* out, otoha_error* err) noexcept;

// The hardware adapters, then direct3d\warp, direct3d\ref (if installed) and cpu. Paths compare
// case-insensitively; "default" names the default one.
struct otoha_accel_info {
  const wchar_t* path;
  const wchar_t* description;
  unsigned version;
  size_t dedicated_memory_kb;
  // is_debug: with the Direct3D debug layer, which OTOHA_D3D_DEBUG other than 0 asks for.
  int is_emulated, has_display, is_debug, is_cpu;
};
// Returns the number of accelerators, of which the first capacity are stored to out; none where
// they cannot be enumerated for want of host memory.
OTOHA_API unsigned OTOHA_CALL otoha_accel_list(otoha_accel* out, unsigned capacity) noexcept;
OTOHA_API otoha_accel OTOHA_CALL otoha_accel_find(const wchar_t* path) noexcept;
// Returns 0 where no accelerator has the path, and once the default one has been set or used.
OTOHA_API int OTOHA_CALL otoha_accel_set_default(const wchar_t* path) noexcept;
// The access_type (C++ AMP enum values) that arrays created on acc get for access_type_auto. With
// use nonzero, otoha_accel_set_default_cpu_access fails from then on. It also fails for a type with
// read or write access that the CPU does not have; access_type_auto leaves the choice to the
// runtime.
OTOHA_API int OTOHA_CALL otoha_accel_default_cpu_access(otoha_accel acc, int use) noexcept;
OTOHA_API int OTOHA_CALL otoha_accel_set_default_cpu_access(otoha_accel acc, int type) noexcept;
OTOHA_API void OTOHA_CALL otoha_accel_get_info(otoha_accel a, otoha_accel_info* out) noexcept;
OTOHA_API int OTOHA_CALL otoha_accel_default_view(otoha_accel a, otoha_av* out, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_accel_create_view(otoha_accel a, int immediate, int disable_timeout, otoha_av* out, otoha_error* err) noexcept;
OTOHA_API otoha_accel OTOHA_CALL otoha_av_accelerator(otoha_av av) noexcept;
enum class otoha_av_flag : unsigned {
  none = 0,
  immediate = 1,
  debug = 2,
  timeout_disabled = 4,
};
OTOHA_API otoha_av_flag OTOHA_CALL otoha_av_flags(otoha_av av) noexcept;
OTOHA_API unsigned OTOHA_CALL otoha_av_version(otoha_av av) noexcept;
OTOHA_API void OTOHA_CALL otoha_av_flush(otoha_av av) noexcept;
OTOHA_API void OTOHA_CALL otoha_av_wait(otoha_av av) noexcept;
// A marker after the commands issued so far: null on the cpu accelerator, and where there is no
// memory for it, after waiting for those commands. otoha_marker_wait releases it.
OTOHA_API void* OTOHA_CALL otoha_av_marker(otoha_av av) noexcept;
OTOHA_API void OTOHA_CALL otoha_marker_wait(otoha_av av, void* marker) noexcept;
// iunknown is an ID3D11Device's. The accelerator_views over one device share its state: the data on
// it and its Direct3D access lock.
OTOHA_API int OTOHA_CALL otoha_av_from_device(void* iunknown, int immediate, otoha_av* out, otoha_error* err) noexcept;
OTOHA_API void OTOHA_CALL otoha_av_retain(otoha_av av) noexcept;
OTOHA_API void OTOHA_CALL otoha_av_release(otoha_av av) noexcept;
OTOHA_API void* OTOHA_CALL otoha_av_get_device(otoha_av av) noexcept; // AddRef'd ID3D11Device* as IUnknown*
enum class otoha_cap : unsigned {
  none = 0,
  limited_double = 1, // double add/mul/compare/convert-to-float (D3D11_FEATURE_DOUBLES)
  full_double = 2,    // plus division, fma and int conversions (extended doubles)
  shared_memory = 8,  // arrays the CPU accesses in place (MapOnDefaultBuffers)
};
OTOHA_API otoha_cap OTOHA_CALL otoha_av_caps(otoha_av av) noexcept;
// Arrays whose buffers the application holds are made current in them first. otoha_av_try_lock
// waits for no other thread: it returns 0 where another one has the lock or is in an operation on
// such an array.
OTOHA_API void OTOHA_CALL otoha_av_lock(otoha_av av) noexcept;
OTOHA_API int OTOHA_CALL otoha_av_try_lock(otoha_av av) noexcept;
OTOHA_API void OTOHA_CALL otoha_av_unlock(otoha_av av) noexcept;

// extent is {width, height, depth}; format is the DXGI_FORMAT of its views, resource_format that of
// the Direct3D texture (0: the TYPELESS one of its group); init (optional) holds mip 0. Host memory
// holds a box of texels tightly packed, as rows of the blocks of the format; a box that ends inside
// a block takes it whole. The texels of depth formats are not copied to or from host memory.
OTOHA_API int OTOHA_CALL otoha_texture_create(
    otoha_av av,
    unsigned dim,
    const unsigned extent[3],
    unsigned format,
    unsigned resource_format,
    unsigned mip_levels,
    const void* init,
    otoha_texture* out,
    otoha_error* err) noexcept;
// Usable only as a copy source or destination. The host reaches its texels through
// otoha_texture_data, rows (of blocks) and slices otoha_texture_pitch bytes apart; a copy on av may
// move them.
OTOHA_API int OTOHA_CALL otoha_texture_create_staging(
    otoha_av av, unsigned dim, const unsigned extent[3], unsigned format, const void* init, otoha_texture* out, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_texture_is_staging(otoha_texture t) noexcept;
OTOHA_API void* OTOHA_CALL otoha_texture_data(otoha_texture t) noexcept;
OTOHA_API void OTOHA_CALL otoha_texture_pitch(otoha_texture t, unsigned* row, unsigned* depth) noexcept;
enum class otoha_element : unsigned {
  unorm = 1,
  norm,
  int_,
  uint,
  float_,
  double_,
};
// iunknown is an ID3D11Texture1D/2D/3D's. view_format 0 uses the texture's format, or for a
// TYPELESS one the format of its group whose components are of element. One of
// D3D11_USAGE_STAGING, one mip level and CPU read and write access becomes a staging texture.
OTOHA_API int OTOHA_CALL otoha_texture_from_d3d(
    otoha_av av,
    void* iunknown,
    unsigned view_format,
    otoha_element element,
    otoha_texture* out,
    unsigned* dim,
    unsigned extent[3],
    unsigned* mip_levels,
    unsigned* texel_size,
    otoha_error* err) noexcept;
OTOHA_API void OTOHA_CALL otoha_texture_retain(otoha_texture t) noexcept;
// In bytes; 0 for block-compressed and depth formats.
OTOHA_API unsigned OTOHA_CALL otoha_texture_texel_size(otoha_texture t) noexcept;
OTOHA_API unsigned OTOHA_CALL otoha_texture_format(otoha_texture t) noexcept;
OTOHA_API unsigned OTOHA_CALL otoha_texture_resource_format(otoha_texture t) noexcept;
OTOHA_API std::uint64_t OTOHA_CALL otoha_texture_bytes(otoha_texture t, unsigned mip, unsigned levels) noexcept;
// Fails where the box is out of the level, neither on block boundaries nor the whole level, or of
// texels that are not copied to or from host memory, as reading and writing it do.
OTOHA_API int OTOHA_CALL
    otoha_texture_box_bytes(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned extent[3], std::uint64_t* bytes, otoha_error* err) noexcept;
// Checks the textures only, not a region of them. src is null for a copy from host memory.
OTOHA_API int OTOHA_CALL otoha_texture_check_copy(otoha_texture src, otoha_texture dst, otoha_error* err) noexcept;
OTOHA_API otoha_av OTOHA_CALL otoha_texture_get_av(otoha_texture t) noexcept;
OTOHA_API unsigned OTOHA_CALL otoha_texture_mip_levels(otoha_texture t) noexcept;
OTOHA_API void OTOHA_CALL otoha_texture_release(otoha_texture t) noexcept;
// AddRef'd ID3D11Resource* as IUnknown*. A staging texture is unmapped until the host next uses it:
// otoha_texture_data may then return another pointer.
OTOHA_API void* OTOHA_CALL otoha_texture_get_d3d(otoha_texture t) noexcept;
// offset and extent are {x, y, z}; host data is packed as for otoha_texture_create.
OTOHA_API int OTOHA_CALL
    otoha_texture_read_region(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned extent[3], void* dst, size_t size, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_texture_write_region(
    otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned extent[3], const void* src, size_t size, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_texture_copy_region(
    otoha_texture src,
    unsigned src_mip,
    const unsigned src_offset[3],
    otoha_texture dst,
    unsigned dst_mip,
    const unsigned dst_offset[3],
    const unsigned extent[3],
    otoha_error* err) noexcept;

struct otoha_copy_run {
  size_t src, dst, bytes;
};

// Host memory, or memory owned by the runtime, to which the pointer returned stays valid for the
// lifetime of the source. The part of a source that a view shows is the byte ranges [dst, dst +
// bytes) of runs (ascending, disjoint; src is not used), null for all of it.
// A source begins with an otoha_view_head, which the headers read without a call. ready is
// generation << 3 | otoha_ready, the accesses through the host copy to all of the source that
// need no otoha_view_host_access now (otoha_ready::array: those to the array object too, never once
// the application holds a buffer of the source). generation counts up when something that was ready
// no longer is, so that ready never comes back to a value it had, which otoha_view_state relies on.
// ready_span[0] (reads) and ready_span[1] (writes) are a part of the source that is ready, its
// dwords [span >> 32, span & 0xffffffff) (0: none). The runtime stores the spans before ready, and
// the headers load ready first, with acquire semantics.
// host_home (constant): nonzero where the data is host memory, zero where it is the buffer of an
// array on its accelerator_view.
struct otoha_view_head {
  std::uint64_t ready;
  std::uint64_t ready_span[2];
  // NOLINTNEXTLINE(google-runtime-int)
  long host_home;
};
enum class otoha_ready : std::uint64_t {
  none = 0,
  read = 1,
  write = 2,
  array = 4,
};
// The accesses ready for a part of a source: the head's ready as of which the part may be written
// through the host copy, or with read_only only read; none for neither.
enum class otoha_view_state : std::uint64_t {
  none = 0,
  read_only = 0x8000000000000000,
};
OTOHA_API otoha_view OTOHA_CALL otoha_view_create(void* host, size_t bytes, otoha_error* err) noexcept;
OTOHA_API otoha_view OTOHA_CALL otoha_view_create_owned(size_t bytes, void** host, otoha_error* err) noexcept;
// With read or write cpu_access (an access_type) on a device, *host is the mapped memory of the
// array's buffer, which stays at that address; otoha_cap::shared_memory is needed.
OTOHA_API otoha_view OTOHA_CALL otoha_view_create_array(otoha_av av, size_t bytes, int cpu_access, void** host, otoha_error* err) noexcept;
OTOHA_API size_t OTOHA_CALL otoha_view_bytes(otoha_view v) noexcept;
OTOHA_API int OTOHA_CALL otoha_view_owned(otoha_view v) noexcept;
OTOHA_API void OTOHA_CALL otoha_view_retain(otoha_view v) noexcept;
// otoha_view_release_array gives back the reference of the array that owns the source (the first
// one of otoha_view_create_array and otoha_view_from_buffer), otoha_view_release those of
// array_views.
OTOHA_API void OTOHA_CALL otoha_view_release(otoha_view v) noexcept;
OTOHA_API void OTOHA_CALL otoha_view_release_array(otoha_view v) noexcept;
// Makes the host copy current in a part of a source, with write the only valid copy
// there, and with sync puts what was written elsewhere into the buffer that the
// application holds. *state (if not null) gets what is ready for that part now. What the
// application wrote in its buffer is seen after its Direct3D access lock was released; without the
// lock, after otoha_view_refresh, or once no array_view of the array is left that the host copy was
// read for. With array (element access through the array object) the access to a source
// with such a buffer fails, as MSVC's C++ AMP does not let the host access such arrays either.
enum class otoha_host_flag : int {
  none = 0,
  write = 1,
  sync = 2,
  array = 4,
};
OTOHA_API int OTOHA_CALL
    otoha_view_host_access(otoha_view v, const otoha_copy_run* runs, size_t count, otoha_host_flag flags, otoha_view_state* state, otoha_error* err) noexcept;
// Makes the copy current where the data source is, and with write the only valid one there: for an
// array on a device that the CPU does not access in place, the copy there; otherwise the host copy.
OTOHA_API int OTOHA_CALL otoha_view_synchronize(otoha_view v, const otoha_copy_run* runs, size_t count, int write, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_view_sync_to(otoha_view v, otoha_av av, const otoha_copy_run* runs, size_t count, int write, otoha_error* err) noexcept;
// For after a copy that the host made element by element: makes the buffer that the application
// holds current, and unmaps it where it is the host copy.
OTOHA_API int OTOHA_CALL otoha_view_commit(otoha_view v, otoha_error* err) noexcept;
// What was written through views elsewhere since the last synchronize is lost, and what the
// application wrote to the data is seen. An array_view without a data source keeps its contents.
OTOHA_API int OTOHA_CALL otoha_view_refresh(otoha_view v, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept;
OTOHA_API void OTOHA_CALL otoha_view_discard(otoha_view v, const otoha_copy_run* runs, size_t count) noexcept;
OTOHA_API void OTOHA_CALL otoha_view_set_av(otoha_view v, otoha_av av) noexcept;
OTOHA_API otoha_av OTOHA_CALL otoha_view_get_av(otoha_view v) noexcept;
// The AddRef'd ID3D11Buffer* (as IUnknown*) holding v on the accelerator_view it lives on, and an
// owned data source over an application's raw buffer (with D3D11_BIND_UNORDERED_ACCESS for kernels
// to write it), its host copy in *host.
OTOHA_API void* OTOHA_CALL otoha_view_get_buffer(otoha_view v, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_view_from_buffer(otoha_av av, void* iunknown, size_t bytes, void** host, otoha_view* out, otoha_error* err) noexcept;

// The ranges of runs do not overlap. An array_view of host memory may be written on the device
// where the data is instead, until it is synchronized.
OTOHA_API int OTOHA_CALL otoha_view_copy(otoha_view src, otoha_view dst, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_view_write(otoha_view v, const void* from, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_view_read(otoha_view v, void* to, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept;

// Called during otoha_launch, once per resource in kernel-object order. runs: the part of the
// source that the kernel uses (it writes there only), null for all of it. An array object must live
// on the kernel's accelerator_view; a null v (an array that was moved from) makes otoha_launch fail.
enum class otoha_bind_kind : int {
  array_view = 0,
  array = 1,
};
OTOHA_API void OTOHA_CALL otoha_bind_buffer(void* ctx, otoha_view v, const otoha_copy_run* runs, size_t count, otoha_bind_kind kind) noexcept;
struct otoha_sampler_desc {
  unsigned filter;
  unsigned address[3];
  float mip_lod_bias;
  unsigned max_anisotropy;
  unsigned comparison;
  float border[4];
  float min_lod, max_lod;
};
// The AddRef'd ID3D11SamplerState* (as IUnknown*) of desc on av, and the description of one.
OTOHA_API void* OTOHA_CALL otoha_sampler_get_d3d(otoha_av av, const otoha_sampler_desc* desc, otoha_error* err) noexcept;
OTOHA_API int OTOHA_CALL otoha_sampler_from_d3d(void* iunknown, otoha_sampler_desc* out, otoha_error* err) noexcept;
OTOHA_API void OTOHA_CALL otoha_bind_sampler(void* ctx, const otoha_sampler_desc* desc) noexcept;
// mip_levels 0: all remaining. A writable binding uses most_detailed_mip as its mip slice.
OTOHA_API void OTOHA_CALL otoha_bind_texture(void* ctx, otoha_texture t, unsigned most_detailed_mip, unsigned mip_levels) noexcept;

// av null: the accelerator_view of the captured arrays and textures, else the default one.
OTOHA_API int OTOHA_CALL otoha_launch(
    otoha_av av, const otoha_kernel_record* record, const void* closure, const unsigned groups[3], const void* params, unsigned params_size, otoha_error* err) noexcept;
}

template<typename _Tp>
inline constexpr bool otoha_is_flags = false;
template<>
inline constexpr bool otoha_is_flags<otoha_fixup_flag> = true;
template<>
inline constexpr bool otoha_is_flags<otoha_av_flag> = true;
template<>
inline constexpr bool otoha_is_flags<otoha_cap> = true;
template<>
inline constexpr bool otoha_is_flags<otoha_ready> = true;
template<>
inline constexpr bool otoha_is_flags<otoha_view_state> = true;
template<>
inline constexpr bool otoha_is_flags<otoha_host_flag> = true;

template<typename _Tp>
requires otoha_is_flags<_Tp>
constexpr _Tp operator|(_Tp a, _Tp b) noexcept {
  using value = std::underlying_type_t<_Tp>;
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  return static_cast<_Tp>(static_cast<value>(a) | static_cast<value>(b));
}
template<typename _Tp>
requires otoha_is_flags<_Tp>
constexpr _Tp operator&(_Tp a, _Tp b) noexcept {
  using value = std::underlying_type_t<_Tp>;
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  return static_cast<_Tp>(static_cast<value>(a) & static_cast<value>(b));
}
template<typename _Tp>
requires otoha_is_flags<_Tp>
constexpr _Tp operator~(_Tp a) noexcept {
  // NOLINTNEXTLINE(bugprone-signed-bitwise)
  return static_cast<_Tp>(~static_cast<std::underlying_type_t<_Tp>>(a));
}
template<typename _Tp>
requires otoha_is_flags<_Tp>
constexpr _Tp& operator|=(_Tp& a, _Tp b) noexcept {
  return a = a | b;
}

#endif  // OTOHA_HPP
