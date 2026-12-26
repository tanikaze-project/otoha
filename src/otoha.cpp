#define OTOHA_BUILD
#include "otoha.hpp"
#include "otoha_kernels.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <d3d11_4.h>
#include <winternl.h>
#include <wrl/client.h>

#include <d3dkmthk.h>
#include <setupapi.h>
// After the others, whose GUIDs are in libraries: defines those of ntddvdeo.h here.
#include <initguid.h>
#include <ntddvdeo.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <climits>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

// A register of a kernel's DXBC renamed: operand type 30 (u#) or 7 (t#) and register, then the type
// and register it becomes.
using reg_rename = std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>;

namespace {
// The values of llvm::dxbc::ResourceKind, which the device image has.
// NOLINTNEXTLINE(performance-enum-size): reader::u32 gives it any value of the image
enum class resource_kind : unsigned {
  raw_buffer,
  texture_srv,
  texture_uav,
  sampler,
  static_sampler,
  messages,
  raw_buffer_srv,
};

struct kernel_desc {
  struct resource {
    unsigned logical;
    resource_kind kind;
    unsigned reg, flags;
  };
  std::string name;
  std::array<unsigned, 3> numthreads{};
  std::array<unsigned, 2> cb_bytes{};
  unsigned closure_size = 0;
  std::vector<resource> resources;
  struct fixup {
    unsigned closure_offset;
    otoha_fixup_flag flags;
    unsigned copy_offset;
  };
  std::vector<fixup> fixups;
  // direct3d_printf (kind 0), direct3d_errorf (1), direct3d_abort (2); args has one letter
  // per argument: 'i' int, 'f' float, 'd' double.
  struct message {
    unsigned kind = 0;
    std::string args, format;
  };
  std::vector<message> messages;
  struct variant {
    unsigned mask = 0, value = 0;
    const void* dxbc = nullptr;
    unsigned dxbc_size = 0;
  };
  std::vector<variant> variants;
};

class reader {
 public:
  reader(const void* data, size_t size) : p_(static_cast<const unsigned char*>(data)), size_(size) {}
  bool u32(unsigned& v) {
    if(pos_ + 4 > size_)
      return false;
    std::memcpy(&v, p_ + pos_, 4);
    pos_ += 4;
    return true;
  }
  template<typename Enum>
  bool u32(Enum& v) {
    unsigned value = 0;
    if(! u32(value))
      return false;
    v = static_cast<Enum>(value);
    return true;
  }
  bool bytes(unsigned n, const void*& out) {
    const size_t padded = (static_cast<size_t>(n) + 3) & ~static_cast<size_t>(3);
    if(pos_ + padded > size_)
      return false;
    out = p_ + pos_;
    pos_ += padded;
    return true;
  }
  [[nodiscard]] size_t left() const { return size_ - pos_; }

 private:
  const unsigned char* p_;
  size_t size_;
  size_t pos_ = 0;
};
}  // namespace

// The format is in nanoha's clang/lib/CodeGen/CGAMP.h. Returns null, or why the image cannot be used.
static const char* parse_image(const void* data, size_t size, std::vector<kernel_desc>& out) {
  constexpr const char* malformed = "malformed otoha device image";
  constexpr std::array<unsigned, 7> registers = {
      D3D11_1_UAV_SLOT_COUNT,
      D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT,
      D3D11_1_UAV_SLOT_COUNT,
      D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT,
      D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT,
      D3D11_1_UAV_SLOT_COUNT,
      D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT,
  };
  reader r(data, size);
  unsigned magic = 0;
  unsigned version = 0;
  unsigned bytecode = 0;
  unsigned count = 0;
  std::array<unsigned, 4> hash{};
  if(! r.u32(magic) || ! r.u32(version) || ! r.u32(bytecode) || ! r.u32(count) || std::memcmp(&magic, "OTHI", 4) != 0 || version != 0)
    return malformed;
  for(unsigned& h : hash)
    if(! r.u32(h))
      return malformed;
  if(bytecode != 0)
    return "the otoha device image does not hold DXBC kernels";
  for(unsigned k = 0; k < count; ++k) {
    kernel_desc d;
    unsigned name_len = 0;
    unsigned nres = 0;
    unsigned nfix = 0;
    const void* name = nullptr;
    if(! r.u32(name_len) || ! r.bytes(name_len, name))
      return malformed;
    d.name.assign(static_cast<const char*>(name), name_len);
    for(unsigned& t : d.numthreads)
      if(! r.u32(t))
        return malformed;
    if(! r.u32(d.cb_bytes[0]) || ! r.u32(d.cb_bytes[1]) || ! r.u32(d.closure_size) || ! r.u32(nres))
      return malformed;
    for(unsigned i = 0; i < nres; ++i) {
      kernel_desc::resource res{};
      if(! r.u32(res.logical) || ! r.u32(res.kind) || ! r.u32(res.reg) || ! r.u32(res.flags) || static_cast<unsigned>(res.kind) >= registers.size() ||
         res.reg >= registers[static_cast<unsigned>(res.kind)])
        return malformed;
      d.resources.push_back(res);
    }
    if(! r.u32(nfix) || nfix > r.left() / 12)
      return malformed;
    d.fixups.resize(nfix);
    for(auto& f : d.fixups)
      if(! r.u32(f.closure_offset) || ! r.u32(f.flags) || ! r.u32(f.copy_offset))
        return malformed;
    unsigned nmsg = 0;
    if(! r.u32(nmsg) || nmsg > r.left() / 12)
      return malformed;
    d.messages.resize(nmsg);
    for(auto& m : d.messages) {
      unsigned args_len = 0;
      unsigned format_len = 0;
      const void* args = nullptr;
      const void* format = nullptr;
      if(! r.u32(m.kind) || ! r.u32(args_len) || ! r.bytes(args_len, args) || ! r.u32(format_len) || ! r.bytes(format_len, format))
        return malformed;
      m.args.assign(static_cast<const char*>(args), args_len);
      m.format.assign(static_cast<const char*>(format), format_len);
    }
    unsigned nvar = 0;
    if(! r.u32(nvar) || nvar > r.left() / 12)
      return malformed;
    d.variants.resize(nvar);
    for(auto& v : d.variants)
      if(! r.u32(v.mask) || ! r.u32(v.value) || ! r.u32(v.dxbc_size) || ! r.bytes(v.dxbc_size, v.dxbc))
        return malformed;
    out.push_back(std::move(d));
  }
  return nullptr;
}

namespace {
struct error_text {
  const otoha_error* err = nullptr;
  std::string text;
};
}  // namespace

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables): otoha_error_text returns a part of it
static thread_local error_text t_error_text;

static void set_message(otoha_error* err, std::string text) {
  err->message[text.copy(err->message, sizeof(err->message) - 1)] = 0;
  try {
    t_error_text.text = std::move(text);
    t_error_text.err = err;
  }
  catch(const std::bad_alloc&) {
    t_error_text.err = nullptr; // message has the start
  }
}

static void set_error(otoha_error* err, HRESULT hr, const char* fmt, ...) {
  if(err == nullptr)
    return;
  err->hresult = hr;
  err->host_heap = 0;
  va_list ap = nullptr;
  va_start(ap, fmt);
  va_list again = nullptr;
  va_copy(again, ap);
  const int n = std::vsnprintf(nullptr, 0, fmt, ap);
  std::string text;
  if(n > 0) {
    try {
      text.resize(static_cast<size_t>(n));
      std::ignore = std::vsnprintf(text.data(), text.size() + 1, fmt, again);
    }
    catch(const std::bad_alloc&) {
      text.clear();
      std::ignore = std::vsnprintf(err->message, sizeof(err->message), fmt, again);
      t_error_text.err = nullptr;
      va_end(again);
      va_end(ap);
      return;
    }
  }
  va_end(again);
  va_end(ap);
  set_message(err, std::move(text));
}

static void set_heap_error(otoha_error* err) {
  set_error(err, E_OUTOFMEMORY, "out of host memory");
  if(err != nullptr)
    err->host_heap = 1;
}

template<typename R, typename F>
static R guarded(otoha_error* err, R failed, const F& f) noexcept {
  try {
    return f();
  }
  catch(const std::bad_alloc&) {
    set_heap_error(err);
  }
  catch(const std::exception& e) {
    set_error(err, E_FAIL, "%s", e.what());
  }
  catch(...) {
    set_error(err, E_FAIL, "unexpected exception in the runtime");
  }
  return failed;
}

static void add_removed_reason(otoha_error* err, ID3D11Device* dev) {
  if(err == nullptr || dev == nullptr || (err->hresult != DXGI_ERROR_DEVICE_REMOVED && err->hresult != DXGI_ERROR_DEVICE_RESET))
    return;
  err->removed_reason = dev->GetDeviceRemovedReason();
  if(err->removed_reason == 0)
    err->removed_reason = err->hresult;
  std::array<char, 48> reason{};
  std::ignore = std::snprintf(reason.data(), reason.size(), "; device removed reason 0x%08x", static_cast<unsigned>(err->removed_reason));
  try {
    set_message(err, (t_error_text.err == err ? t_error_text.text : std::string(err->message)) + reason.data());
  }
  // NOLINTNEXTLINE(bugprone-empty-catch): the message stays without it
  catch(const std::bad_alloc&) {
  }
}

// The enumerators of the flags of Direct3D are signed.
template<typename... Flags>
static constexpr UINT flags_of(Flags... flags) {
  return (0u | ... | static_cast<UINT>(flags));
}

constexpr int access_none = 0;       // access_type_none (amp.h)
constexpr int access_read_write = 3; // access_type_read_write (amp.h)
constexpr int access_auto = 4;       // access_type_auto (amp.h)

struct otoha_accel_impl {
  std::wstring path, description;
  Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
  D3D_DRIVER_TYPE type = D3D_DRIVER_TYPE_UNKNOWN;
  LUID luid{};
  size_t dedicated_kb = 0;
  unsigned version = 0;
  bool emulated = false, display = false, cpu = false;
  std::atomic<bool> debug_failed{false};
  int cpu_access = -1;
  bool cpu_access_set = false, cpu_access_used = false;
  std::once_flag default_once;
  otoha_av_impl* default_view = nullptr;
  otoha_error default_error{};
};

namespace {
// The mutex of a device: recursive, and taken in the order threads come to it. A thread that takes
// it again and again (the Direct3D access lock in a loop, kernels back to back) does not keep the
// others out, and try_lock fails while another thread waits for it.
class device_mutex {
 public:
  void lock() {
    const DWORD me = GetCurrentThreadId();
    std::unique_lock<std::mutex> l(m_);
    if(owner_ == me) {
      ++depth_;
      return;
    }
    const uint64_t ticket = next_++;
    turn_.wait(l, [&] { return serving_ == ticket; });
    owner_ = me;
    depth_ = 1;
  }
  bool try_lock() {
    const DWORD me = GetCurrentThreadId();
    const std::scoped_lock l(m_);
    if(owner_ == me) {
      ++depth_;
      return true;
    }
    if(owner_ != 0 || next_ != serving_)
      return false;
    ++next_;
    owner_ = me;
    depth_ = 1;
    return true;
  }
  void unlock() {
    {
      const std::scoped_lock l(m_);
      if(--depth_ != 0)
        return;
      owner_ = 0;
      ++serving_;
    }
    turn_.notify_all();
  }
  bool held() {
    const std::scoped_lock l(m_);
    return owner_ == GetCurrentThreadId();
  }

 private:
  std::mutex m_;
  std::condition_variable turn_;
  DWORD owner_ = 0;
  unsigned depth_ = 0;
  uint64_t next_ = 0, serving_ = 0;
};

// Shared by the accelerator_views over one Direct3D device, whose immediate context takes one
// thread at a time (mutex).
struct otoha_device_impl {
  explicit otoha_device_impl(std::shared_ptr<device_mutex> m = std::make_shared<device_mutex>()) : mutex_owner(std::move(m)), mutex(*mutex_owner) {}
  otoha_device_impl(const otoha_device_impl&) = delete;
  otoha_device_impl& operator=(const otoha_device_impl&) = delete;
  // The mutex is that of the Direct3D device: a state of it made while this one goes takes the same
  // one (device_of), which this one's destructor takes for what it does on the immediate context.
  std::shared_ptr<device_mutex> mutex_owner;
  device_mutex& mutex;
  Microsoft::WRL::ComPtr<ID3D11Device> dev;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> ctx;
  // The accelerator_views with queuing_mode_immediate. A copy between data sources is the
  // command of none of them: it is flushed while there is one.
  std::atomic<int> immediate_views{0};
  // NOLINTNEXTLINE(bugprone-exception-escape): MSVC's std::map allocates when it is moved
  struct image {
    std::vector<kernel_desc> kernels;
    std::map<std::pair<unsigned, std::vector<reg_rename>>, Microsoft::WRL::ComPtr<ID3D11ComputeShader>> shaders;
  };
  std::map<std::pair<const void*, std::array<uint32_t, 4>>, image> images;
  std::array<Microsoft::WRL::ComPtr<ID3D11Buffer>, 2> cb;
  std::array<unsigned, 2> cb_size{};
  std::map<std::vector<unsigned>, Microsoft::WRL::ComPtr<ID3D11SamplerState>> samplers;
  Microsoft::WRL::ComPtr<ID3D11Buffer> messages, messages_staging;
  Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> messages_uav;
  Microsoft::WRL::ComPtr<ID3D11Buffer> readback;
  UINT readback_bytes = 0;
  std::array<Microsoft::WRL::ComPtr<ID3D11Buffer>, 3> pieces;
  bool emulated = false, map_caches = false;
  std::array<Microsoft::WRL::ComPtr<ID3D11ComputeShader>, 2> rows_kernels;
  bool fence_checked = false;
  Microsoft::WRL::ComPtr<ID3D11Fence> fence;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext4> ctx4;
  UINT64 fence_value = 0;
  bool fence_may_be_early = false;
  // Takings and releases of the Direct3D access lock: odd while the application holds it.
  alignas(8) std::uint64_t d3d_epoch = 0;
  std::mutex exported_mutex;
  std::vector<otoha_view_impl*> exported;
  // Kept for reuse: creating buffers is slow on some drivers. Last, so that they go before the
  // device.
  struct pooled_buffer {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buf;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> uav;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    UINT width = 0;
    bool mappable = false;
  };
  std::deque<pooled_buffer> pool;
  size_t pool_bytes = 0;
  // The same for the buffers of arrays the CPU accesses in place, mapped at `mapped` (null:
  // unmapped): creating a buffer and its views is slow on WARP.
  struct pooled_in_place {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buf;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> uav;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    UINT width = 0;
    void* mapped = nullptr;
  };
  std::deque<pooled_in_place> in_place_pool;
  size_t in_place_pool_bytes = 0;
  ~otoha_device_impl() {
    const std::scoped_lock lock(mutex);
    for(const pooled_in_place& b : in_place_pool)
      if(b.mapped != nullptr)
        ctx->Unmap(b.buf.Get(), 0);
  }
};
}  // namespace

// Reference counted: by accelerator_view objects, the arrays and textures on it, and (for its
// default view) the accelerator.
struct otoha_av_impl {
  otoha_av_impl(std::shared_ptr<otoha_device_impl> d, otoha_accel_impl* accel, bool immediate) : device(std::move(d)), accel(accel), immediate(immediate) {
    if(immediate)
      ++device->immediate_views;
  }
  otoha_av_impl(const otoha_av_impl&) = delete;
  otoha_av_impl& operator=(const otoha_av_impl&) = delete;
  ~otoha_av_impl() {
    if(immediate)
      --device->immediate_views;
  }
  std::atomic<std::int32_t> refs{1};
  const std::shared_ptr<otoha_device_impl> device;
  otoha_accel_impl* const accel;
  const bool immediate;
};

namespace {
class range_set {
 public:
  struct range {
    size_t begin, end;
  };
  range_set() = default;
  static range_set whole(size_t bytes) {
    range_set s;
    if(bytes != 0)
      s.r_.push_back({.begin = 0, .end = bytes});
    return s;
  }
  static range_set of(const otoha_copy_run* runs, size_t count, size_t otoha_copy_run::* at) {
    range_set s;
    for(size_t i = 0; i < count; ++i)
      s.add(runs[i].*at, runs[i].*at + runs[i].bytes);
    return s;
  }
  [[nodiscard]] bool empty() const { return r_.empty(); }
  [[nodiscard]] bool is_whole(size_t bytes) const { return bytes == 0 ? r_.empty() : r_.size() == 1 && r_[0].begin == 0 && r_[0].end == bytes; }
  [[nodiscard]] size_t total() const {
    size_t n = 0;
    for(const range& x : r_)
      n += x.end - x.begin;
    return n;
  }
  [[nodiscard]] const std::vector<range>& ranges() const { return r_; }
  void clear() { r_.clear(); }

  void add(size_t b, size_t e) {
    if(b >= e)
      return;
    auto lo = std::ranges::lower_bound(r_, b, {}, &range::end);
    const auto hi = std::upper_bound(lo, r_.end(), e, [](size_t v, const range& x) { return v < x.begin; });
    if(lo != hi) {
      b = (std::min)(b, lo->begin);
      e = (std::max)(e, std::prev(hi)->end);
      lo = r_.erase(lo, hi);
    }
    r_.insert(lo, {.begin = b, .end = e});
  }
  void add(const range_set& o) {
    for(const range& x : o.r_)
      add(x.begin, x.end);
  }
  void remove(size_t b, size_t e) {
    if(b >= e)
      return;
    auto lo = std::ranges::lower_bound(r_, b, std::ranges::less_equal{}, &range::end);
    const auto hi = std::lower_bound(lo, r_.end(), e, [](const range& x, size_t v) { return x.begin < v; });
    if(lo == hi)
      return;
    const range left{.begin = lo->begin, .end = b};
    const range right{.begin = e, .end = std::prev(hi)->end};
    lo = r_.erase(lo, hi);
    if(right.begin < right.end)
      lo = r_.insert(lo, right);
    if(left.begin < left.end)
      r_.insert(lo, left);
  }
  void remove(const range_set& o) {
    for(const range& x : o.r_)
      remove(x.begin, x.end);
  }
  [[nodiscard]] bool covers(size_t b, size_t e) const {
    if(b >= e)
      return true;
    const auto at = std::ranges::upper_bound(r_, b, {}, &range::begin);
    return at != r_.begin() && std::prev(at)->end >= e;
  }
  [[nodiscard]] bool covers(const range_set& o) const {
    return std::ranges::all_of(o.r_, [&](const range& x) { return covers(x.begin, x.end); });
  }
  [[nodiscard]] bool overlaps(const range_set& o) const {
    for(size_t i = 0, j = 0; i < r_.size() && j < o.r_.size();) {
      if((std::max)(r_[i].begin, o.r_[j].begin) < (std::min)(r_[i].end, o.r_[j].end))
        return true;
      if(r_[i].end < o.r_[j].end)
        ++i;
      else
        ++j;
    }
    return false;
  }
  [[nodiscard]] range holding(size_t b, size_t e) const {
    const auto at = std::ranges::upper_bound(r_, b, {}, &range::begin);
    if(at != r_.begin() && b < e && std::prev(at)->end >= e)
      return *std::prev(at);
    range best{.begin = 0, .end = 0};
    for(const range& x : r_)
      if(x.end - x.begin > best.end - best.begin)
        best = x;
    return best;
  }
  range_set operator&(const range_set& o) const {
    range_set s;
    size_t i = 0;
    size_t j = 0;
    while(i < r_.size() && j < o.r_.size()) {
      const size_t b = (std::max)(r_[i].begin, o.r_[j].begin);
      const size_t e = (std::min)(r_[i].end, o.r_[j].end);
      if(b < e)
        s.r_.push_back({.begin = b, .end = e});
      if(r_[i].end < o.r_[j].end)
        ++i;
      else
        ++j;
    }
    return s;
  }
  range_set operator-(const range_set& o) const {
    range_set s = *this;
    s.remove(o);
    return s;
  }
  bool operator==(const range_set& o) const {
    return r_.size() == o.r_.size() &&
           std::equal(r_.begin(), r_.end(), o.r_.begin(), [](const range& a, const range& b) { return a.begin == b.begin && a.end == b.end; });
  }
  [[nodiscard]] std::vector<otoha_copy_run> runs() const {
    std::vector<otoha_copy_run> out;
    out.reserve(r_.size());
    for(const range& x : r_)
      out.push_back({.src = x.begin, .dst = x.begin, .bytes = x.end - x.begin});
    return out;
  }

 private:
  std::vector<range> r_;
};
}  // namespace

constexpr UINT pool_max_buffer = 4u << 20u;
constexpr size_t pool_max_bytes = 32u << 20u;

struct otoha_view_impl : otoha_view_head {
  otoha_view_impl() :
      otoha_view_head{
          .ready = 1u << 3u,
          .ready_span = {0, 0},
          .host_home = 1,
  } {}
  otoha_view_impl(const otoha_view_impl&) = delete;
  otoha_view_impl& operator=(const otoha_view_impl&) = delete;
  struct copy {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buf;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> uav;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    // A snapshot of buf for reading through a shader resource view when buf has no
    // D3D11_BIND_SHADER_RESOURCE (an application's buffer).
    Microsoft::WRL::ComPtr<ID3D11Buffer> snapshot;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> snapshot_srv;
    range_set valid;
    bool exported = false;
    bool in_place = false;
  };
  ~otoha_view_impl() {
    // First: commit_exported passes over a data source that is listed and has no references.
    for(auto& [dv, c] : copies)
      if(c.exported) {
        const std::scoped_lock lock(dv->exported_mutex);
        std::erase(dv->exported, this);
      }
    for(auto& [dv, c] : copies) {
      if(c.in_place && ! c.exported && pool_in_place(dv.get(), c))
        mapped = false;
      if(c.in_place && mapped) {
        const std::scoped_lock lock(dv->mutex);
        dv->ctx->Unmap(c.buf.Get(), 0);
      }
      if(c.buf != nullptr && ! c.exported && ! c.in_place)
        pool_buffer(dv.get(), c);
      c = copy();
    }
    otoha_av_release(home);
  }
  // Kept mapped only if it is already: mapping it here would wait for the device.
  bool pool_in_place(otoha_device_impl* dv, copy& c) const {
    D3D11_BUFFER_DESC bd{};
    c.buf->GetDesc(&bd);
    if(bd.ByteWidth > pool_max_buffer)
      return false;
    const std::scoped_lock lock(dv->mutex);
    try {
      dv->in_place_pool.push_back({.buf = c.buf, .uav = c.uav, .srv = c.srv, .width = bd.ByteWidth, .mapped = mapped ? host : nullptr});
    }
    catch(const std::bad_alloc&) {
      return false;
    }
    dv->in_place_pool_bytes += bd.ByteWidth;
    while(dv->in_place_pool_bytes > pool_max_bytes) {
      const otoha_device_impl::pooled_in_place& f = dv->in_place_pool.front();
      if(f.mapped != nullptr)
        dv->ctx->Unmap(f.buf.Get(), 0);
      dv->in_place_pool_bytes -= f.width;
      dv->in_place_pool.pop_front();
    }
    return true;
  }
  static void pool_buffer(otoha_device_impl* dv, copy& c) {
    D3D11_BUFFER_DESC bd{};
    c.buf->GetDesc(&bd);
    if(bd.ByteWidth > pool_max_buffer)
      return;
    const std::scoped_lock lock(dv->mutex);
    try {
      dv->pool.push_back({.buf = std::move(c.buf), .uav = std::move(c.uav), .srv = std::move(c.srv), .width = bd.ByteWidth, .mappable = bd.CPUAccessFlags != 0});
    }
    catch(const std::bad_alloc&) {
      return;
    }
    dv->pool_bytes += bd.ByteWidth;
    while(dv->pool_bytes > pool_max_bytes) {
      dv->pool_bytes -= dv->pool.front().width;
      dv->pool.pop_front();
    }
  }
  std::atomic<std::int32_t> refs{1};
  std::mutex mutex;
  std::atomic<bool> has_exported{false};
  void* host = nullptr;
  size_t bytes = 0;
  otoha_av_impl* home = nullptr;
  std::map<std::shared_ptr<otoha_device_impl>, copy> copies;
  range_set host_valid;
  // Where the application holds the buffer: the d3d_epoch of its device as of which the host copy
  // was last put together with it, and what the buffer held then (base, in base_valid). What the
  // host copy differs from base in, C++ AMP wrote; what the buffer differs in, the application did.
  std::uint64_t seen_epoch = 0;
  std::vector<unsigned char> base;
  range_set base_valid;
  bool owned = false;
  bool array = false;
  // Where the buffer of an array with one of its own (home_buffer) has had the data, for refresh to
  // go back to, though another copy may be the valid one since.
  range_set home_filled;
  bool read_directly = false;
  // Host memory owned by the runtime, from calloc: an array that the host never touches costs no
  // pages of it.
  std::unique_ptr<unsigned char, decltype(&std::free)> storage{nullptr, &std::free};
  // host is the mapped memory of the buffer on the device of home, mapped while the host may use it
  // and unmapped while the device does; the host copy and that copy are one, valid together.
  bool in_place = false;
  bool mapped = false;
  bool device_only_read_since_unmap = false;
  range_set ready_read, ready_write;
  range_set::range last_access{.begin = 0, .end = 0};
  range_set host_may_write_since_lock;
};

struct otoha_texture_impl {
  otoha_texture_impl() = default;
  otoha_texture_impl(const otoha_texture_impl&) = delete;
  otoha_texture_impl& operator=(const otoha_texture_impl&) = delete;
  ~otoha_texture_impl() {
    srvs.clear();
    uavs.clear();
    res.Reset();
    otoha_av_release(av);
  }
  std::atomic<std::int32_t> refs{1};
  otoha_av_impl* av = nullptr;
  bool staging = false;
  void* mapped = nullptr;
  UINT row_pitch = 0, depth_pitch = 0;
  // Of an application's texture: IMMUTABLE ones are never written, DYNAMIC ones by Map only and
  // STAGING ones by copies (UpdateSubresource does nothing to either).
  D3D11_USAGE usage = D3D11_USAGE_DEFAULT;
  unsigned dim = 0;
  std::array<unsigned, 3> extent = {1, 1, 1};
  unsigned mips = 1;
  DXGI_FORMAT view_format = DXGI_FORMAT_UNKNOWN;
  Microsoft::WRL::ComPtr<ID3D11Resource> res;
  std::map<std::pair<unsigned, unsigned>, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> srvs;
  std::map<unsigned, Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView>> uavs;
};

namespace {
struct otoha_bind_ctx_impl {
  struct bind {
    otoha_view view = nullptr;
    range_set part;
    bool array = false;
    otoha_texture tex = nullptr;
    unsigned mip = 0, levels = 0;
    bool sampler = false;
    otoha_sampler_desc desc{};
  };
  std::vector<bind> binds;
  bool out_of_memory = false;
  void add(const bind& b) noexcept {
    try {
      binds.push_back(b);
    }
    catch(const std::bad_alloc&) {
      out_of_memory = true;
    }
  }
};
}  // namespace

// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables,fuchsia-statically-constructed-objects): the accelerators are the process's
static std::once_flag g_accels_once;
static std::recursive_mutex g_accels_mutex;
static std::vector<otoha_accel_impl*> g_accels;
static otoha_accel_impl* g_default_accel = nullptr;
static bool g_default_set = false;
static bool g_default_used = false;
// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables,fuchsia-statically-constructed-objects)

constexpr std::array g_levels = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};

static unsigned probe(IDXGIAdapter* adapter, D3D_DRIVER_TYPE type) {
  D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
  return SUCCEEDED(D3D11CreateDevice(adapter, type, nullptr, 0, g_levels.data(), static_cast<UINT>(g_levels.size()), D3D11_SDK_VERSION, nullptr, &fl, nullptr)) ?
             static_cast<unsigned>(fl) :
             0;
}

constexpr unsigned max_device_path = 256; // an instance path has at most 200 characters (MAX_DEVICE_ID_LEN)

// Empty where no device has the adapter (software adapters).
static std::wstring device_instance_path(LUID luid) {
  const GUID& display = GUID_DISPLAY_DEVICE_ARRIVAL;
  const std::unique_ptr<void, BOOL(WINAPI*)(HDEVINFO)> devices(
      SetupDiGetClassDevsW(&display, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE), SetupDiDestroyDeviceInfoList);
  if(devices.get() == INVALID_HANDLE_VALUE)
    return {};
  SP_DEVICE_INTERFACE_DATA itf{};
  itf.cbSize = sizeof(itf);
  for(DWORD i = 0; SetupDiEnumDeviceInterfaces(devices.get(), nullptr, &display, i, &itf) != 0; ++i) {
    DWORD size = 0;
    SetupDiGetDeviceInterfaceDetailW(devices.get(), &itf, nullptr, 0, &size, nullptr);
    if(size < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))
      continue;
    std::vector<DWORD> buffer((size + 3) / 4);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): a structure of variable size
    auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buffer.data());
    detail->cbSize = sizeof(*detail);
    SP_DEVINFO_DATA device{};
    device.cbSize = sizeof(device);
    D3DKMT_OPENADAPTERFROMDEVICENAME open{};
    open.pDeviceName = detail->DevicePath;
    if(SetupDiGetDeviceInterfaceDetailW(devices.get(), &itf, detail, size, nullptr, &device) == 0 || D3DKMTOpenAdapterFromDeviceName(&open) < 0)
      continue;
    const D3DKMT_CLOSEADAPTER close{open.hAdapter};
    D3DKMTCloseAdapter(&close);
    std::array<wchar_t, max_device_path> path{};
    if(open.AdapterLuid.LowPart == luid.LowPart && open.AdapterLuid.HighPart == luid.HighPart &&
       SetupDiGetDeviceInstanceIdW(devices.get(), &device, path.data(), max_device_path, nullptr) != 0)
      return path.data();
  }
  return {};
}

static otoha_accel_impl* hardware_accel(const Microsoft::WRL::ComPtr<IDXGIAdapter1>& a, unsigned version) {
  DXGI_ADAPTER_DESC1 d{};
  a->GetDesc1(&d);
  auto acc = std::make_unique<otoha_accel_impl>();
  acc->path = device_instance_path(d.AdapterLuid);
  if(acc->path.empty()) { // one of the same form that no other adapter has
    std::array<wchar_t, max_device_path> path{};
    std::ignore = std::swprintf(
        path.data(),
        max_device_path,
        L"PCI\\VEN_%04X&DEV_%04X&SUBSYS_%08X&REV_%02X\\%08lX%08lX",
        d.VendorId,
        d.DeviceId,
        d.SubSysId,
        d.Revision,
        static_cast<unsigned>(d.AdapterLuid.HighPart),
        static_cast<unsigned>(d.AdapterLuid.LowPart));
    acc->path = path.data();
  }
  acc->description = d.Description;
  acc->adapter = a;
  acc->luid = d.AdapterLuid;
  acc->dedicated_kb = d.DedicatedVideoMemory / 1024;
  acc->version = version;
  Microsoft::WRL::ComPtr<IDXGIOutput> out;
  acc->display = SUCCEEDED(a->EnumOutputs(0, &out));
  acc->emulated = (d.Flags & flags_of(DXGI_ADAPTER_FLAG_SOFTWARE)) != 0; // an application's device on one
  return acc.release();
}

static void enumerate_accelerators() {
  Microsoft::WRL::ComPtr<IDXGIFactory1> f;
  if(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&f)))) {
    Microsoft::WRL::ComPtr<IDXGIAdapter1> a;
    for(UINT i = 0; f->EnumAdapters1(i, &a) != DXGI_ERROR_NOT_FOUND; ++i, a.Reset()) {
      DXGI_ADAPTER_DESC1 d{};
      a->GetDesc1(&d);
      if((d.Flags & flags_of(DXGI_ADAPTER_FLAG_SOFTWARE)) != 0)
        continue; // WARP is listed as direct3d\warp
      if(const unsigned v = probe(a.Get(), D3D_DRIVER_TYPE_UNKNOWN))
        g_accels.push_back(hardware_accel(a, v));
    }
  }
  const auto emulated = [](const wchar_t* path, const wchar_t* desc, D3D_DRIVER_TYPE type, unsigned version) {
    auto acc = std::make_unique<otoha_accel_impl>();
    acc->path = path;
    acc->description = desc;
    acc->type = type;
    acc->version = version;
    acc->emulated = true;
    g_accels.push_back(acc.release());
  };
  if(const unsigned v = probe(nullptr, D3D_DRIVER_TYPE_WARP))
    emulated(L"direct3d\\warp", L"Microsoft Basic Render Driver", D3D_DRIVER_TYPE_WARP, v);
  if(const unsigned v = probe(nullptr, D3D_DRIVER_TYPE_REFERENCE))
    emulated(L"direct3d\\ref", L"Software Adapter", D3D_DRIVER_TYPE_REFERENCE, v);
  // version 1 (in D3D_FEATURE_LEVEL's form, major << 12 | minor << 8), as MSVC gives.
  emulated(L"cpu", L"CPU accelerator", D3D_DRIVER_TYPE_NULL, 0x100);
  g_accels.back()->cpu = true;

  std::array<wchar_t, max_device_path> env{};
  if(GetEnvironmentVariableW(L"CPPAMP_DEFAULT_ACCELERATOR", env.data(), max_device_path) >= max_device_path)
    env[0] = 0; // longer than any device path, and env is undefined then
  for(otoha_accel_impl* acc : g_accels)
    if(env[0] != 0 && _wcsicmp(acc->path.c_str(), env.data()) == 0) // the cpu accelerator too (as MSVC takes it)
      g_default_accel = acc;
  if(g_default_accel != nullptr)
    return;
  const auto rank = [](const otoha_accel_impl* a) { return std::make_tuple(! a->emulated, a->dedicated_kb, ! a->display, a->type == D3D_DRIVER_TYPE_WARP); };
  for(otoha_accel_impl* acc : g_accels)
    if(! acc->cpu && (g_default_accel == nullptr || rank(acc) > rank(g_default_accel)))
      g_default_accel = acc;
}

static std::vector<otoha_accel_impl*>& accelerators() noexcept {
  try {
    std::call_once(g_accels_once, enumerate_accelerators);
  }
  catch(const std::bad_alloc&) {
    for(const otoha_accel_impl* acc : g_accels)
      delete acc; // NOLINT(cppcoreguidelines-owning-memory): g_accels owns them
    g_accels.clear();
    g_default_accel = nullptr;
  }
  return g_accels;
}

// A device of the null driver can be created with D3D11_CREATE_DEVICE_DEBUG where the layer is
// installed.
static bool debug_layer() {
  static const bool debug = [] {
    std::array<wchar_t, 8> env{};
    const DWORD length = GetEnvironmentVariableW(L"OTOHA_D3D_DEBUG", env.data(), 8);
    if(length < 8 && (length == 0 || wcscmp(env.data(), L"0") == 0)) // too long for env: not "0"
      return false;
    return SUCCEEDED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_NULL, nullptr, D3D11_CREATE_DEVICE_DEBUG, nullptr, 0, D3D11_SDK_VERSION, nullptr, nullptr, nullptr));
  }();
  return debug;
}

static std::shared_ptr<otoha_device_impl> device_of(ID3D11Device* dev, const otoha_accel_impl* acc) {
  static std::mutex guard;
  struct known_device {
    std::weak_ptr<otoha_device_impl> state;
    std::weak_ptr<device_mutex> mutex;
  };
  static std::map<IUnknown*, known_device> known;
  if(dev == nullptr)
    return std::make_shared<otoha_device_impl>();
  Microsoft::WRL::ComPtr<IUnknown> identity;
  if(FAILED(dev->QueryInterface(IID_PPV_ARGS(&identity))))
    identity = dev;
  const std::scoped_lock lock(guard);
  // The entries of devices whose state is gone: another device may get the address.
  std::erase_if(known, [](const auto& entry) { return entry.second.state.expired() && entry.second.mutex.expired(); });
  known_device& entry = known[identity.Get()];
  std::shared_ptr<otoha_device_impl> dv = entry.state.lock();
  if(! dv) {
    std::shared_ptr<device_mutex> mutex = entry.mutex.lock();
    if(! mutex)
      mutex = std::make_shared<device_mutex>();
    entry.mutex = mutex;
    dv = std::make_shared<otoha_device_impl>(std::move(mutex));
    dv->dev = dev;
    dv->emulated = acc->emulated;
    D3D11_FEATURE_DATA_D3D11_OPTIONS1 o1{};
    dv->map_caches = acc->emulated && SUCCEEDED(dev->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS1, &o1, sizeof(o1))) && o1.MapOnDefaultBuffers != 0;
    dev->GetImmediateContext(&dv->ctx);
    entry.state = dv;
  }
  return dv;
}

static otoha_av_impl* create_view(otoha_accel_impl* acc, bool immediate, bool disable_timeout, otoha_error* err) {
  Microsoft::WRL::ComPtr<ID3D11Device> dev;
  if(! acc->cpu) {
    UINT flags = disable_timeout ? D3D11_CREATE_DEVICE_DISABLE_GPU_TIMEOUT : 0;
    if(debug_layer() && ! acc->debug_failed)
      flags |= flags_of(D3D11_CREATE_DEVICE_DEBUG);
    IDXGIAdapter* adapter = acc->adapter.Get();
    const D3D_DRIVER_TYPE type = adapter != nullptr ? D3D_DRIVER_TYPE_UNKNOWN : acc->type;
    HRESULT hr = D3D11CreateDevice(adapter, type, nullptr, flags, g_levels.data(), static_cast<UINT>(g_levels.size()), D3D11_SDK_VERSION, &dev, nullptr, nullptr);
    if(FAILED(hr) && (flags & flags_of(D3D11_CREATE_DEVICE_DEBUG)) != 0) {
      acc->debug_failed = true;
      flags &= ~flags_of(D3D11_CREATE_DEVICE_DEBUG);
      hr = D3D11CreateDevice(adapter, type, nullptr, flags, g_levels.data(), static_cast<UINT>(g_levels.size()), D3D11_SDK_VERSION, &dev, nullptr, nullptr);
    }
    if(FAILED(hr)) {
      set_error(err, hr, "D3D11CreateDevice failed for %ls (0x%08x)", acc->path.c_str(), static_cast<unsigned>(hr));
      return nullptr;
    }
  }
  return std::make_unique<otoha_av_impl>(device_of(dev.Get(), acc), acc, immediate).release();
}

static otoha_av_impl* default_view(otoha_accel_impl* acc, otoha_error* err) {
  std::call_once(acc->default_once, [acc] {
    otoha_error e{};
    acc->default_view = create_view(acc, false, false, &e);
    acc->default_error = e;
  });
  if(acc->default_view == nullptr && err != nullptr)
    *err = acc->default_error;
  return acc->default_view;
}

static Microsoft::WRL::ComPtr<IDXGIAdapter> adapter_of(ID3D11Device* dev, DXGI_ADAPTER_DESC* d) {
  Microsoft::WRL::ComPtr<IDXGIDevice> dxgi;
  Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
  if(FAILED(dev->QueryInterface(IID_PPV_ARGS(&dxgi))) || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetDesc(d)))
    return nullptr;
  return adapter;
}
static bool is_warp(const DXGI_ADAPTER_DESC& d) {
  return d.VendorId == 0x1414 && d.DeviceId == 0x8c;
}

static otoha_accel_impl* accel_of_device(ID3D11Device* dev) {
  DXGI_ADAPTER_DESC d{};
  const Microsoft::WRL::ComPtr<IDXGIAdapter> adapter = adapter_of(dev, &d);
  if(adapter == nullptr)
    return nullptr;
  const std::scoped_lock lock(g_accels_mutex);
  std::vector<otoha_accel_impl*>& all = accelerators();
  if(is_warp(d)) {
    for(otoha_accel_impl* acc : all)
      if(acc->type == D3D_DRIVER_TYPE_WARP)
        return acc;
  }
  for(otoha_accel_impl* acc : all)
    if(acc->adapter != nullptr && acc->luid.LowPart == d.AdapterLuid.LowPart && acc->luid.HighPart == d.AdapterLuid.HighPart)
      return acc;
  Microsoft::WRL::ComPtr<IDXGIAdapter1> a1;
  if(FAILED(adapter.As(&a1)))
    return nullptr;
  otoha_accel_impl* acc = hardware_accel(a1, static_cast<unsigned>(dev->GetFeatureLevel()));
  all.insert(all.end() - 1, acc); // before the cpu accelerator
  return acc;
}

static_assert(sizeof(otoha_sampler_desc) == sizeof(D3D11_SAMPLER_DESC), "otoha_sampler_desc mirrors D3D11_SAMPLER_DESC");

static ID3D11SamplerState* sampler_state(otoha_device_impl* dv, const otoha_sampler_desc& d, otoha_error* err) {
  assert(dv->mutex.held());
  if(d.filter == 0xFFFFFFFFu || d.address[0] == 0xFFFFFFFFu) {
    set_error(err, E_INVALIDARG, "a sampler with filter_unknown or address_unknown cannot be used");
    return nullptr;
  }
  std::vector<unsigned> key(sizeof(d) / 4);
  std::memcpy(key.data(), &d, sizeof(d));
  auto& s = dv->samplers[key];
  if(s == nullptr) {
    D3D11_SAMPLER_DESC dd;
    std::memcpy(&dd, &d, sizeof(dd));
    const HRESULT hr = dv->dev->CreateSamplerState(&dd, &s);
    if(FAILED(hr)) {
      set_error(err, hr, "CreateSamplerState failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, dv->dev.Get());
      return nullptr;
    }
  }
  return s.Get();
}

static otoha_sampler_desc static_sampler(unsigned filter, unsigned address) {
  otoha_sampler_desc d{};
  d.filter = filter;
  d.address[0] = d.address[1] = d.address[2] = address;
  d.max_anisotropy = 1;
  d.comparison = D3D11_COMPARISON_NEVER;
  d.max_lod = D3D11_FLOAT32_MAX;
  return d;
}

static uint64_t shader_requirements(const void* dxbc, size_t size) {
  const auto* p = static_cast<const unsigned char*>(dxbc);
  if(size < 32 || std::memcmp(p, "DXBC", 4) != 0)
    return 0;
  uint32_t chunks = 0;
  std::memcpy(&chunks, p + 28, 4);
  for(size_t i = 0; i < chunks && 32 + (4 * (i + 1)) <= size; ++i) {
    uint32_t off = 0;
    std::memcpy(&off, p + 32 + (4 * i), 4);
    if(static_cast<size_t>(off) + 16 <= size && std::memcmp(p + off, "SFI0", 4) == 0) {
      uint64_t flags = 0;
      std::memcpy(&flags, p + off + 8, 8);
      return flags;
    }
  }
  return 0;
}

// The DXBC container checksum: MD5 over bytes [20, size) with a non-standard last block (the
// bit count in its first dword, (bits >> 2) | 1 in its last), as in the compiler
// (nanoha's llvm/lib/DXBC/Container.cpp).
static std::array<uint32_t, 4> dxbc_checksum(const unsigned char* blob, size_t size) {
  static constexpr std::array<uint32_t, 64> k = {
      0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122,
      0xfd987193, 0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6,
      0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60,
      0xbebfbc70, 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
      0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
  };
  static constexpr std::array<uint32_t, 64> r = {
      7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20, 5, 9,  14, 20,
      4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
  };
  std::array<uint32_t, 4> st = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
  const auto block = [&](const unsigned char* b) {
    std::array<uint32_t, 16> m{};
    std::memcpy(m.data(), b, 64);
    uint32_t a = st[0];
    uint32_t bb = st[1];
    uint32_t c = st[2];
    uint32_t d = st[3];
    for(uint32_t i = 0; i < 64; ++i) {
      uint32_t f = 0;
      uint32_t g = 0;
      if(i < 16) {
        f = (bb & c) | (~bb & d);
        g = i;
      }
      else if(i < 32) {
        f = (d & bb) | (~d & c);
        g = ((5 * i) + 1) % 16;
      }
      else if(i < 48) {
        f = bb ^ c ^ d;
        g = ((3 * i) + 5) % 16;
      }
      else {
        f = c ^ (bb | ~d);
        g = (7 * i) % 16;
      }
      const uint32_t t = d;
      const uint32_t x = a + f + k[i] + m[g];
      d = c;
      c = bb;
      bb = bb + ((x << r[i]) | (x >> (32 - r[i])));
      a = t;
    }
    st[0] += a;
    st[1] += bb;
    st[2] += c;
    st[3] += d;
  };
  const unsigned char* data = blob + 20;
  const size_t len = size - 20;
  const size_t full = len & ~static_cast<size_t>(63);
  const size_t rest = len - full;
  const auto bits = static_cast<uint32_t>(len * 8);
  const uint32_t last = (bits >> 2u) | 1u;
  for(size_t i = 0; i < full; i += 64)
    block(data + i);
  std::array<unsigned char, 64> b{};
  if(rest >= 56) {
    std::memcpy(b.data(), data + full, rest);
    b[rest] = 0x80;
    block(b.data());
    b.fill(0);
    std::memcpy(b.data(), &bits, 4);
  }
  else {
    std::memcpy(b.data(), &bits, 4);
    std::memcpy(b.data() + 4, data + full, rest);
    b[4 + rest] = 0x80;
  }
  std::memcpy(b.data() + 60, &last, 4);
  block(b.data());
  return st;
}

// Empty if dxbc does not parse. Token layout as in d3d12TokenizedProgramFormat.hpp.
static std::vector<unsigned char> rename_registers(const void* dxbc, size_t size, const std::vector<reg_rename>& remap) {
  const auto* p = static_cast<const unsigned char*>(dxbc);
  const auto rd = [&](size_t off) {
    uint32_t v = 0;
    std::memcpy(&v, p + off, 4);
    return v;
  };
  if(size < 32 || std::memcmp(p, "DXBC", 4) != 0)
    return {};
  const uint32_t chunks = rd(28);
  if(32 + (4 * static_cast<size_t>(chunks)) > size)
    return {};
  auto rename_of = [&](uint32_t type, uint32_t reg) -> const reg_rename* {
    for(const reg_rename& r : remap)
      if(std::get<0>(r) == type && std::get<1>(r) == reg)
        return &r;
    return nullptr;
  };
  constexpr uint32_t srv_operand = 7;
  constexpr uint32_t imm32 = 4;
  constexpr uint32_t imm64 = 5;
  std::function<bool(std::vector<uint32_t>&, size_t&)> operand = [&](std::vector<uint32_t>& t, size_t& j) {
    if(j >= t.size())
      return false;
    const size_t at = j;
    const uint32_t tok = t[j++];
    for(bool extended = tok >> 31u != 0; extended && j < t.size(); ++j)
      extended = t[j] >> 31u != 0;
    const uint32_t type = (tok >> 12u) & 0xffu;
    const uint32_t comps = tok & 3u;
    const uint32_t dims = (tok >> 20u) & 3u;
    if(type == imm32 || type == imm64) {
      const uint32_t scalar = type == imm32 ? 1 : 2;
      j += comps == 2 ? 4 : scalar;
      return j <= t.size();
    }
    for(uint32_t d = 0; d < dims; ++d) {
      const uint32_t rep = (tok >> (22 + (3 * d))) & 7u;
      if(rep > 4)
        return false;
      if(rep == 0 || rep == 3) {
        if(j >= t.size())
          return false;
        if(const reg_rename* r = d == 0 ? rename_of(type, t[j]) : nullptr) {
          t[j] = std::get<3>(*r);
          t[at] = (t[at] & ~(0xffu << 12u)) | std::get<2>(*r) << 12u;
        }
        ++j;
      }
      else if(rep == 1 || rep == 4) {
        j += 2;
      }
      if((rep == 2 || rep == 3 || rep == 4) && ! operand(t, j))
        return false;
    }
    return j <= t.size();
  };
  struct chunk {
    uint32_t fourcc;
    std::vector<unsigned char> data;
  };
  std::vector<chunk> out;
  for(size_t c = 0; c < chunks; ++c) {
    const size_t off = rd(32 + (4 * c));
    if(off + 8 > size || off + 8 + rd(off + 4) > size)
      return {};
    chunk ch{.fourcc = rd(off), .data = std::vector<unsigned char>(p + off + 8, p + off + 8 + rd(off + 4))};
    if(std::memcmp(p + off, "SHEX", 4) == 0 || std::memcmp(p + off, "SHDR", 4) == 0) {
      std::vector<uint32_t> in(ch.data.size() / 4);
      std::vector<uint32_t> toks;
      std::memcpy(in.data(), ch.data.data(), in.size() * 4);
      if(in.size() < 2 || in[1] > in.size())
        return {};
      toks = {in[0], 0};
      for(size_t i = 2; i < in[1];) {
        const uint32_t op = in[i] & 0x7ffu;
        size_t len = (in[i] >> 24u) & 0x7fu;
        if(op == 53) // a custom data block, whose length is a token
          len = i + 1 < in.size() ? in[i + 1] : 0;
        if(len == 0 || i + len > in[1])
          return {};
        std::vector<uint32_t> inst(in.data() + i, in.data() + i + len);
        i += len;
        const bool dcl = (op >= 88 && op <= 106) || (op >= 143 && op <= 162) || op == 206 || op == 53;
        if(dcl) {
          // dcl_uav_typed (156), dcl_uav_raw (157), dcl_resource_raw (161): the operand token, then
          // the register.
          const reg_rename* r = (op == 156 || op == 157 || op == 161) && len >= 3 ? rename_of((inst[1] >> 12u) & 0xffu, inst[2]) : nullptr;
          if(r != nullptr && op == 157 && std::get<2>(*r) == srv_operand)
            inst = {161u | 3u << 24u, (inst[1] & ~(0xffu << 12u)) | srv_operand << 12u, std::get<3>(*r)};
          else if(r != nullptr)
            continue;
        }
        else {
          size_t j = 1;
          for(bool extended = inst[0] >> 31u != 0; extended && j < len; ++j)
            extended = inst[j] >> 31u != 0;
          while(j < len)
            if(! operand(inst, j))
              return {};
        }
        toks.insert(toks.end(), inst.begin(), inst.end());
      }
      toks[1] = static_cast<uint32_t>(toks.size());
      ch.data.resize(toks.size() * 4);
      std::memcpy(ch.data.data(), toks.data(), ch.data.size());
    }
    out.push_back(std::move(ch));
  }
  size_t total = 32 + (4 * out.size());
  for(const chunk& ch : out)
    total += 8 + ch.data.size();
  std::vector<unsigned char> blob(total, 0);
  const auto wr = [&](size_t off, uint32_t v) { std::memcpy(blob.data() + off, &v, 4); };
  std::memcpy(blob.data(), p, 32);
  wr(24, static_cast<uint32_t>(total));
  size_t at = 32 + (4 * out.size());
  for(size_t c = 0; c < out.size(); ++c) {
    wr(32 + (4 * c), static_cast<uint32_t>(at));
    wr(at, out[c].fourcc);
    wr(at + 4, static_cast<uint32_t>(out[c].data.size()));
    std::memcpy(blob.data() + at + 8, out[c].data.data(), out[c].data.size());
    at += 8 + out[c].data.size();
  }
  const std::array<uint32_t, 4> sum = dxbc_checksum(blob.data(), blob.size());
  std::memcpy(blob.data() + 4, sum.data(), 16);
  return blob;
}

// OTOHA_DISABLE_DOUBLE=1: every device reports no double precision (a program's float-only
// path can then be run where no such device is at hand).
static bool double_disabled() {
  static const bool disabled = [] {
    std::array<wchar_t, 8> env{};
    const DWORD length = GetEnvironmentVariableW(L"OTOHA_DISABLE_DOUBLE", env.data(), 8);
    return length >= 8 || (length > 0 && wcscmp(env.data(), L"0") != 0); // too long for env: not "0"
  }();
  return disabled;
}

static otoha_cap device_caps(const otoha_av_impl* av) {
  otoha_cap caps = otoha_cap::none;
  if(av->device->dev == nullptr) // the cpu accelerator: storage only, no kernels with double operations
    return otoha_cap::shared_memory;
  D3D11_FEATURE_DATA_DOUBLES d{};
  if(! double_disabled() && SUCCEEDED(av->device->dev->CheckFeatureSupport(D3D11_FEATURE_DOUBLES, &d, sizeof(d))) && d.DoublePrecisionFloatShaderOps != 0)
    caps |= otoha_cap::limited_double;
  D3D11_FEATURE_DATA_D3D11_OPTIONS o{};
  if((caps & otoha_cap::limited_double) != otoha_cap::none && SUCCEEDED(av->device->dev->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &o, sizeof(o))) &&
     o.ExtendedDoublesShaderInstructions != 0)
    caps |= otoha_cap::full_double;
  D3D11_FEATURE_DATA_D3D11_OPTIONS1 o1{};
  if(SUCCEEDED(av->device->dev->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS1, &o1, sizeof(o1))) && o1.MapOnDefaultBuffers != 0)
    caps |= otoha_cap::shared_memory;
  return caps;
}

// llvm::dxbc::VariantEmulated in the LLVM fork.
constexpr unsigned variant_emulated = 1;
static unsigned variant_flags(const otoha_av_impl* av) {
  return av->accel->emulated ? variant_emulated : 0;
}

static HRESULT fail(otoha_error* err, HRESULT hr, const otoha_device_impl* dv, const char* what) {
  set_error(err, hr, "%s failed (0x%08x)", what, static_cast<unsigned>(hr));
  if(dv != nullptr)
    add_removed_reason(err, dv->dev.Get());
  return hr;
}

// The C term only: on devices with little memory the limit is lower, and CreateBuffer fails.
constexpr size_t max_buffer_bytes = static_cast<size_t>(D3D11_REQ_RESOURCE_SIZE_IN_MEGABYTES_EXPRESSION_C_TERM) << 20u;

// An application's buffer (otoha_view_from_buffer) may be larger.
static UINT buffer_width(otoha_view v) {
  return static_cast<UINT>(((v->bytes != 0 ? v->bytes : 4) + 3) & ~static_cast<size_t>(3));
}

static std::shared_ptr<otoha_device_impl> home_buffer(otoha_view v) {
  return v->home != nullptr && v->home->device->dev != nullptr && ! v->in_place ? v->home->device : nullptr;
}

static range_set part_of(otoha_view v, const otoha_copy_run* runs, size_t count) {
  return runs != nullptr ? range_set::of(runs, count, &otoha_copy_run::dst) : range_set::whole(v->bytes);
}

static const range_set& valid_on(otoha_view v, const otoha_device_impl* dv) {
  static const range_set none;
  for(const auto& [where, c] : v->copies)
    if(where.get() == dv)
      return c.valid;
  return none;
}

static range_set nowhere(otoha_view v) {
  range_set some = v->host_valid;
  for(const auto& [dv, c] : v->copies)
    some.add(c.valid);
  return range_set::whole(v->bytes) - some;
}

// The home first: what is cached elsewhere of a buffer that the application writes may be older.
static std::shared_ptr<otoha_device_impl> holder(otoha_view v, const range_set& part) {
  const range_set need = part - v->host_valid;
  if(need.empty())
    return nullptr;
  if(const std::shared_ptr<otoha_device_impl> home = home_buffer(v); home && valid_on(v, home.get()).overlaps(need))
    return home;
  for(const auto& [dv, c] : v->copies)
    if(c.valid.overlaps(need))
      return dv;
  return nullptr;
}

// What otoha_view_host_access would let through without doing anything. Caller holds v->mutex.
static void ready_parts(otoha_view v, range_set& read, range_set& write) {
  read.clear();
  write.clear();
  if(v->in_place && ! v->mapped)
    return;
  read = v->host_valid;
  write = v->host_valid;
  const otoha_device_impl* one = v->in_place ? v->home->device.get() : nullptr;
  for(const auto& [dv, c] : v->copies)
    if(dv.get() != one)
      write.remove(c.valid);
  if(home_buffer(v))
    write = write & v->home_filled;
}

static std::uint64_t ready_span(otoha_view v, const range_set& s) {
  const range_set::range r = s.holding(v->last_access.begin, v->last_access.end);
  const std::uint64_t first = (r.begin + 3) / 4;
  const std::uint64_t end = r.end / 4;
  return first < end ? first << 32u | end : 0;
}

static std::uint64_t epoch_of(otoha_device_impl* dv);

// Caller holds v->mutex.
static bool held_by_application(otoha_view v) {
  if(! v->has_exported)
    return false;
  const std::uint64_t epoch = epoch_of(v->home->device.get());
  return (epoch & 1u) != 0 || v->seen_epoch != epoch;
}

// Caller holds v->mutex.
static void update_ready(otoha_view v) noexcept {
  const std::uint64_t before = v->ready;
  bool lowered = false;
  try {
    range_set read;
    range_set write;
    if(! held_by_application(v))
      ready_parts(v, read, write);
    lowered = ! read.covers(v->ready_read) || ! write.covers(v->ready_write);
    v->host_may_write_since_lock.add(write);
    v->ready_read = std::move(read);
    v->ready_write = std::move(write);
  }
  catch(const std::bad_alloc&) {
    v->ready_read.clear();
    v->ready_write.clear();
    lowered = true;
  }
  const auto bits = static_cast<std::uint64_t>(
      (v->ready_read.is_whole(v->bytes) ? otoha_ready::read : otoha_ready::none) | (v->ready_write.is_whole(v->bytes) ? otoha_ready::write : otoha_ready::none) |
      (v->has_exported ? otoha_ready::none : otoha_ready::array));
  const std::uint64_t generation = (before >> 3u) + static_cast<std::uint64_t>(lowered || (before & ~bits & 7u) != 0);
  // The spans first: a header that finds ready new finds them new (amp.h, __host_access_part).
  std::atomic_ref<std::uint64_t>(v->ready_span[0]).store(ready_span(v, v->ready_read), std::memory_order_release);
  std::atomic_ref<std::uint64_t>(v->ready_span[1]).store(ready_span(v, v->ready_write), std::memory_order_release);
  std::atomic_ref<std::uint64_t>(v->ready).store(generation << 3u | bits, std::memory_order_release);
}

// Caller holds v->mutex, after the last update_ready.
static otoha_view_state state_of(otoha_view v, const range_set& part) {
  const auto ready = static_cast<otoha_view_state>(v->ready);
  if(v->ready_write.covers(part))
    return ready;
  return v->ready_read.covers(part) ? ready | otoha_view_state::read_only : otoha_view_state::none;
}

namespace {
struct span {
  size_t total = 0, first = SIZE_MAX, end = 0;
  [[nodiscard]] bool whole(size_t bytes) const { return total == bytes; }
};
}  // namespace

static span span_of(const otoha_copy_run* runs, size_t count, size_t otoha_copy_run::* at) {
  span s;
  for(size_t i = 0; i < count; ++i) {
    s.total += runs[i].bytes;
    s.first = (std::min)(s.first, runs[i].*at);
    s.end = (std::max)(s.end, runs[i].*at + runs[i].bytes);
  }
  return s;
}
// One command for each range, or one for all they span: a command takes about as long as the
// copy of this many bytes.
constexpr size_t bytes_per_command = 16384;

constexpr UINT readback_cache_bytes = 1u << 20u;

// Transfers of more than twice this go in pieces of it, for the accelerator to move one while the
// CPU copies another; smaller pieces gain no more. Not on WARP, where no other processor moves
// anything and pieces take longer.
constexpr UINT piece_bytes = 4u << 20u;
static bool in_pieces(const otoha_device_impl* dv, size_t bytes) {
  return ! dv->emulated && bytes > 2 * static_cast<size_t>(piece_bytes);
}

static HRESULT read_in_pieces(otoha_device_impl* dv, ID3D11Buffer* buf, UINT first, UINT bytes, void* to, otoha_error* err) {
  assert(dv->mutex.held());
  for(Microsoft::WRL::ComPtr<ID3D11Buffer>& b : dv->pieces) {
    if(b != nullptr)
      continue;
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = piece_bytes;
    bd.Usage = D3D11_USAGE_STAGING;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    const HRESULT hr = dv->dev->CreateBuffer(&bd, nullptr, &b);
    if(FAILED(hr))
      return fail(err, hr, dv, "CreateBuffer(staging)");
  }
  const UINT count = (bytes + piece_bytes - 1) / piece_bytes;
  const UINT ahead = static_cast<UINT>(dv->pieces.size());
  auto staging = [&](UINT k) { return dv->pieces[k % ahead].Get(); };
  const auto start = [&](UINT k) {
    const D3D11_BOX box{.left = first + (k * piece_bytes), .top = 0, .front = 0, .right = first + (std::min)(bytes, (k + 1) * piece_bytes), .bottom = 1, .back = 1};
    dv->ctx->CopySubresourceRegion(staging(k), 0, 0, 0, 0, buf, 0, &box);
    dv->ctx->Flush();
  };
  for(UINT k = 0; k < (std::min)(count, ahead); ++k)
    start(k);
  for(UINT k = 0; k < count; ++k) {
    D3D11_MAPPED_SUBRESOURCE m{};
    const HRESULT hr = dv->ctx->Map(staging(k), 0, D3D11_MAP_READ, 0, &m);
    if(FAILED(hr))
      return fail(err, hr, dv, "copy to host");
    const size_t at = static_cast<size_t>(k) * piece_bytes;
    std::memcpy(static_cast<unsigned char*>(to) + at, m.pData, (std::min)(static_cast<size_t>(piece_bytes), bytes - at));
    dv->ctx->Unmap(staging(k), 0);
    if(k + ahead < count)
      start(k + ahead);
  }
  return S_OK;
}

static HRESULT read_ranges(otoha_device_impl* dv, ID3D11Buffer* buf, const otoha_copy_run* runs, size_t count, void* to, otoha_error* err) {
  assert(dv->mutex.held());
  const span s = span_of(runs, count, &otoha_copy_run::src);
  if(s.total == 0)
    return S_OK;
  const bool one = s.end - s.first <= (std::max)(s.total, count * bytes_per_command);
  const UINT bytes = static_cast<UINT>(one ? s.end - s.first : s.total);
  if(count == 1 && in_pieces(dv, bytes))
    return read_in_pieces(dv, buf, static_cast<UINT>(s.first), bytes, static_cast<unsigned char*>(to) + runs[0].dst, err);
  const bool cached = bytes <= readback_cache_bytes;
  Microsoft::WRL::ComPtr<ID3D11Buffer> staging = cached ? dv->readback : nullptr;
  if(! cached || dv->readback_bytes < bytes) {
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = cached ? (bytes + 0xffff) & ~0xffffu : (bytes + 3) & ~3u;
    bd.Usage = D3D11_USAGE_STAGING;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    staging.Reset();
    const HRESULT hr = dv->dev->CreateBuffer(&bd, nullptr, &staging);
    if(FAILED(hr))
      return fail(err, hr, dv, "CreateBuffer(staging)");
    if(cached) {
      dv->readback = staging;
      dv->readback_bytes = bd.ByteWidth;
    }
  }
  const auto copy = [&](size_t from, size_t n, size_t at) {
    const D3D11_BOX box{.left = static_cast<UINT>(from), .top = 0, .front = 0, .right = static_cast<UINT>(from + n), .bottom = 1, .back = 1};
    dv->ctx->CopySubresourceRegion(staging.Get(), 0, static_cast<UINT>(at), 0, 0, buf, 0, &box);
  };
  if(one)
    copy(s.first, s.end - s.first, 0);
  else
    for(size_t i = 0, at = 0; i < count; at += runs[i++].bytes)
      copy(runs[i].src, runs[i].bytes, at);
  D3D11_MAPPED_SUBRESOURCE m{};
  const HRESULT hr = dv->ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &m);
  if(FAILED(hr))
    return fail(err, hr, dv, "copy to host");
  const auto* from = static_cast<const unsigned char*>(m.pData);
  for(size_t i = 0, at = 0; i < count; at += runs[i++].bytes)
    std::memcpy(static_cast<unsigned char*>(to) + runs[i].dst, from + (one ? runs[i].src - s.first : at), runs[i].bytes);
  dv->ctx->Unmap(staging.Get(), 0);
  return S_OK;
}

static HRESULT update_buffer(otoha_device_impl* dv, ID3D11Buffer* buf, size_t first, size_t bytes, const void* from, otoha_error* err) {
  assert(dv->mutex.held());
  D3D11_BUFFER_DESC bd{};
  buf->GetDesc(&bd);
  if(bd.Usage == D3D11_USAGE_IMMUTABLE) {
    set_error(err, E_INVALIDARG, "the array's buffer was created with D3D11_USAGE_IMMUTABLE and cannot be written");
    return E_INVALIDARG;
  }
  if(bd.Usage != D3D11_USAGE_DYNAMIC) {
    const bool pieces = in_pieces(dv, bytes);
    for(size_t at = 0, n = 0; at < bytes; at += n) {
      n = pieces ? (std::min)(static_cast<size_t>(piece_bytes), bytes - at) : bytes;
      const D3D11_BOX box{.left = static_cast<UINT>(first + at), .top = 0, .front = 0, .right = static_cast<UINT>(first + at + n), .bottom = 1, .back = 1};
      dv->ctx->UpdateSubresource(buf, 0, n == bd.ByteWidth ? nullptr : &box, static_cast<const unsigned char*>(from) + at, 0, 0);
      if(pieces)
        dv->ctx->Flush();
    }
    return S_OK;
  }
  // Only Map writes a dynamic buffer, and gives it new memory: the bytes beside the range are
  // read first.
  std::vector<unsigned char> all;
  if(bytes != bd.ByteWidth) {
    all.resize(bd.ByteWidth);
    const otoha_copy_run run{.src = 0, .dst = 0, .bytes = bd.ByteWidth};
    const HRESULT hr = read_ranges(dv, buf, &run, 1, all.data(), err);
    if(FAILED(hr))
      return hr;
    std::memcpy(all.data() + first, from, bytes);
    from = all.data();
  }
  D3D11_MAPPED_SUBRESOURCE m{};
  const HRESULT hr = dv->ctx->Map(buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
  if(FAILED(hr))
    return fail(err, hr, dv, "mapping a dynamic buffer");
  std::memcpy(m.pData, from, bd.ByteWidth);
  dv->ctx->Unmap(buf, 0);
  return S_OK;
}

static void wait_idle(otoha_device_impl* dv);

// Where the commands that use the buffer only read it, a driver may map other memory with the same
// contents instead of waiting (DXVK does, but not where Map must not wait). Caller holds v->mutex.
static HRESULT map_in_place(otoha_view v, otoha_error* err) {
  assert(v->home->device->mutex.held());
  if(v->mapped)
    return S_OK;
  otoha_device_impl* dv = v->home->device.get();
  ID3D11Buffer* buf = v->copies[v->home->device].buf.Get();
  D3D11_MAPPED_SUBRESOURCE m{};
  const UINT flags = v->device_only_read_since_unmap ? D3D11_MAP_FLAG_DO_NOT_WAIT : 0;
  HRESULT hr = dv->ctx->Map(buf, 0, D3D11_MAP_READ_WRITE, flags, &m);
  if(hr == DXGI_ERROR_WAS_STILL_DRAWING) {
    wait_idle(dv);
    while((hr = dv->ctx->Map(buf, 0, D3D11_MAP_READ_WRITE, flags, &m)) == DXGI_ERROR_WAS_STILL_DRAWING)
      SwitchToThread();
  }
  if(FAILED(hr))
    return fail(err, hr, dv, "mapping an array with CPU access");
  // The elements stay where data() said they are.
  if(m.pData != v->host) {
    dv->ctx->Unmap(buf, 0);
    set_error(err, E_FAIL, "the driver mapped the buffer of an array with CPU access at another address");
    return E_FAIL;
  }
  v->mapped = true;
  v->device_only_read_since_unmap = false;
  return S_OK;
}

// Caller holds v->mutex.
static void unmap_in_place(otoha_view v) {
  assert(v->home->device->mutex.held());
  v->device_only_read_since_unmap = true;
  if(! v->mapped)
    return;
  const otoha_device_impl* dv = v->home->device.get();
  dv->ctx->Unmap(v->copies[v->home->device].buf.Get(), 0);
  v->mapped = false;
}

// For when what the host wrote is complete, so that the application may use the buffer. Caller
// holds v->mutex.
static void unmap_exported(otoha_view v) {
  if(v->in_place && v->has_exported)
    unmap_in_place(v);
}

static void set_base(otoha_view v, const range_set& part);

static std::uint64_t epoch_of(otoha_device_impl* dv) {
  return std::atomic_ref<std::uint64_t>(dv->d3d_epoch).load(std::memory_order_acquire);
}
// Caller holds v->mutex.
static void set_seen_epoch(otoha_view v, std::uint64_t epoch) {
  v->seen_epoch = epoch;
}

// dv null: a write by the host. host_too: the host copy got the same. Caller holds v->mutex.
static void written(otoha_view v, const otoha_device_impl* dv, const range_set& part, bool host_too = false) {
  const otoha_device_impl* one = v->in_place ? v->home->device.get() : nullptr;
  if(dv != nullptr && dv == one)
    v->device_only_read_since_unmap = false;
  if(host_too || dv == nullptr || dv == one)
    v->host_valid.add(part);
  else
    v->host_valid.remove(part);
  for(auto& [where, c] : v->copies)
    if(where.get() == dv || (dv == nullptr && where.get() == one))
      c.valid.add(part);
    else
      c.valid.remove(part);
  if(dv != nullptr && dv == home_buffer(v).get())
    v->home_filled.add(part);
  v->read_directly = false;
  if(dv != nullptr && v->has_exported && dv == v->home->device.get()) {
    if(host_too)
      set_base(v, part);
    else
      v->base_valid.remove(part);
  }
}

// Caller holds v->mutex.
static void set_base(otoha_view v, const range_set& part) {
  v->base.resize(v->bytes);
  for(const range_set::range& r : part.ranges())
    std::memcpy(v->base.data() + r.begin, static_cast<const unsigned char*>(v->host) + r.begin, r.end - r.begin);
  v->base_valid.add(part);
}

// Caller holds v->mutex.
static void drop_caches(otoha_view v, const range_set& part) {
  const range_set there = valid_on(v, v->home->device.get()) & part;
  for(auto& [dv, c] : v->copies)
    if(dv != v->home->device)
      c.valid.remove(there);
  if(! v->in_place)
    v->host_valid.remove(there);
  v->base_valid.remove(there);
}

// Where no copy is current (the contents were discarded), what the host copy holds is as good as
// anything. Caller holds v->mutex.
static void settle(otoha_view v, const range_set& part) {
  const range_set gone = part & nowhere(v);
  if(gone.empty())
    return;
  v->host_valid.add(gone);
  if(v->in_place)
    v->copies[v->home->device].valid.add(gone);
}

static HRESULT read_copy(otoha_device_impl* dv, otoha_view_impl::copy& c, const otoha_copy_run* runs, size_t count, void* to, otoha_error* err);

// Compared with base per dword, not read back whole: C++ AMP may have written the host copy too,
// also through a reference to an element from before the lock. Caller holds v->mutex.
static HRESULT merge_application(otoha_view v, otoha_error* err) {
  const std::shared_ptr<otoha_device_impl>& home = v->home->device;
  assert(home->mutex.held());
  if(v->in_place) {
    // The buffer of an array the CPU accesses in place is its host copy, which the application may
    // have written anywhere.
    for(auto& [dv, c] : v->copies)
      if(dv != home)
        c.valid.remove(v->host_valid);
    return S_OK;
  }
  otoha_view_impl::copy& hc = v->copies[home];
  const range_set both = v->host_valid & v->base_valid;
  const range_set buffer = hc.valid - both;
  for(auto& [dv, c] : v->copies)
    if(dv != home)
      c.valid.remove(buffer);
  v->host_valid.remove(buffer);
  v->base_valid.remove(buffer);
  if(both.empty())
    return S_OK;
  std::vector<unsigned char> now(v->bytes);
  const std::vector<otoha_copy_run> runs = both.runs();
  const HRESULT hr = read_copy(home.get(), hc, runs.data(), runs.size(), now.data(), err);
  if(FAILED(hr))
    return hr;
  auto* const host = static_cast<unsigned char*>(v->host);
  const unsigned char* const base = v->base.data();
  range_set cpp_amp;
  range_set application;
  for(const range_set::range& r : both.ranges()) {
    // A dword is taken from the buffer only where the host copy still holds what it did: a thread
    // may be writing the host copy through a reference to an element (otoha_view_head's ready
    // accesses). The parts of the views of a source are whole dwords; the source may end in fewer.
    size_t i = r.begin;
    for(; i + 4 <= r.end; i += 4) {
      uint32_t b = 0;
      uint32_t a = 0;
      std::memcpy(&b, base + i, 4);
      std::memcpy(&a, now.data() + i, 4);
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the host's memory is of any type
      const std::atomic_ref<uint32_t> at(*reinterpret_cast<uint32_t*>(host + i));
      uint32_t h = at.load(std::memory_order_relaxed);
      if(h != b) {
        cpp_amp.add(i, i + 4);
      }
      else if(a != b) {
        if(at.compare_exchange_strong(h, a, std::memory_order_relaxed))
          application.add(i, i + 4);
        else
          cpp_amp.add(i, i + 4);
      }
    }
    if(i < r.end) {
      const size_t n = r.end - i;
      if(std::memcmp(host + i, base + i, n) != 0) {
        cpp_amp.add(i, r.end);
      }
      else if(std::memcmp(now.data() + i, base + i, n) != 0) {
        std::memcpy(host + i, now.data() + i, n);
        application.add(i, r.end);
      }
    }
    std::memcpy(v->base.data() + r.begin, now.data() + r.begin, r.end - r.begin);
  }
  hc.valid.remove(cpp_amp);
  hc.valid.add(application);
  for(auto& [dv, c] : v->copies)
    if(dv != home)
      c.valid.remove(application);
  return S_OK;
}

// Caller holds v->mutex.
static HRESULT see_application(otoha_view v, otoha_error* err = nullptr) {
  // A step on another device takes in nothing: the next one on the home device does.
  if(! v->has_exported || ! v->home->device->mutex.held())
    return S_OK;
  const uint64_t epoch = epoch_of(v->home->device.get());
  if(v->seen_epoch == epoch)
    return S_OK;
  const HRESULT hr = merge_application(v, err);
  if(SUCCEEDED(hr))
    set_seen_epoch(v, epoch);
  return hr;
}

// Caller holds v->mutex.
static HRESULT fetch(otoha_view v, const std::shared_ptr<otoha_device_impl>& dv, const range_set& part, otoha_error* err) {
  assert(dv->mutex.held());
  if(v->in_place && dv == v->home->device)
    return map_in_place(v, err);
  if(v->in_place && ! v->mapped)
    return S_OK;
  const range_set got = (part - v->host_valid) & valid_on(v, dv.get());
  if(got.empty())
    return S_OK;
  const std::vector<otoha_copy_run> runs = got.runs();
  const HRESULT hr = read_copy(dv.get(), v->copies[dv], runs.data(), runs.size(), v->host, err);
  if(FAILED(hr))
    return hr;
  v->host_valid.add(got);
  if(v->in_place)
    v->copies[v->home->device].valid.add(got);
  if(v->has_exported && dv == v->home->device)
    set_base(v, got);
  return S_OK;
}

namespace {
// A thread that holds a data source never waits for a device, nor holds two devices; the
// application's Direct3D access lock, which holds a device, may then wait for any data source
// (commit_exported), which may wait for the device of another step (a copy back from it).
class locked_step {
 public:
  locked_step(otoha_device_impl* dv, std::initializer_list<otoha_view> views) : dv_(dv), views_(views) {
    std::ranges::sort(views_);
    views_.erase(std::ranges::unique(views_).begin(), views_.end());
    if(dv_ != nullptr)
      dv_->mutex.lock();
    for(otoha_view v : views_)
      v->mutex.lock();
  }
  locked_step(const std::shared_ptr<otoha_device_impl>& dv, std::initializer_list<otoha_view> views) : locked_step(dv.get(), views) {}
  locked_step(otoha_device_impl* dv, std::vector<otoha_view> views) : dv_(dv), views_(std::move(views)) {
    std::ranges::sort(views_);
    views_.erase(std::ranges::unique(views_).begin(), views_.end());
    if(dv_ != nullptr)
      dv_->mutex.lock();
    for(otoha_view v : views_)
      v->mutex.lock();
  }
  locked_step(const locked_step&) = delete;
  locked_step& operator=(const locked_step&) = delete;
  ~locked_step() { release(); }
  void release(bool heads_updated = false) {
    if(done_)
      return;
    done_ = true;
    for(auto& view : std::views::reverse(views_)) {
      if(! heads_updated)
        update_ready(view);
      view->mutex.unlock();
    }
    if(dv_ != nullptr)
      dv_->mutex.unlock();
  }
  [[nodiscard]] otoha_device_impl* device() const { return dv_; }

 private:
  otoha_device_impl* dv_;
  std::vector<otoha_view> views_;
  bool done_ = false;
};
}  // namespace

static otoha_device_impl* home_device(otoha_view v) {
  return v->home != nullptr && v->home->device->dev != nullptr ? v->home->device.get() : nullptr;
}
static bool at_home(otoha_view v) {
  return home_device(v) != nullptr && (v->has_exported || v->in_place);
}

// Caller holds no mutex; another thread may change it before a following step.
static HRESULT host_current(otoha_view v, const range_set& part, otoha_error* err) {
  for(;;) {
    std::shared_ptr<otoha_device_impl> from;
    {
      const std::scoped_lock lock(v->mutex);
      settle(v, part);
      if(v->in_place && ! v->mapped)
        from = v->home->device;
      else
        from = holder(v, part);
      if(! from)
        return S_OK;
    }
    const locked_step step(from, {v});
    const HRESULT hr = fetch(v, from, part, err);
    if(FAILED(hr))
      return hr;
  }
}

static HRESULT check_device(otoha_view v, const otoha_device_impl* dv, otoha_error* err) {
  if(dv->dev == nullptr) {
    set_error(err, E_NOTIMPL, "the cpu accelerator cannot be used for accelerator data or kernels");
    return E_NOTIMPL;
  }
  if(v->bytes > max_buffer_bytes) {
    set_error(err, E_OUTOFMEMORY, "a data source of %zu bytes does not fit a buffer of an accelerator (at most 2 GiB)", v->bytes);
    return E_OUTOFMEMORY;
  }
  return S_OK;
}

// mappable: one that the CPU reads (Map), for the copies of data sources on accelerators that run
// on the CPU, where copying a buffer to a staging one is slower than mapping it.
static HRESULT make_buffer(otoha_device_impl* dv, UINT width, otoha_view_impl::copy& c, otoha_error* err, bool mappable = false) {
  assert(dv->mutex.held());
  for(auto p = dv->pool.rbegin(); p != dv->pool.rend(); ++p)
    if(p->width == width && p->mappable == mappable) {
      c.buf = std::move(p->buf);
      c.uav = std::move(p->uav);
      c.srv = std::move(p->srv);
      dv->pool_bytes -= width;
      dv->pool.erase(std::next(p).base());
      return S_OK;
    }
  D3D11_BUFFER_DESC bd{};
  bd.ByteWidth = width;
  bd.Usage = D3D11_USAGE_DEFAULT;
  bd.BindFlags = flags_of(D3D11_BIND_UNORDERED_ACCESS, D3D11_BIND_SHADER_RESOURCE);
  bd.CPUAccessFlags = mappable ? D3D11_CPU_ACCESS_READ : 0;
  bd.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
  HRESULT hr = dv->dev->CreateBuffer(&bd, nullptr, &c.buf);
  if(FAILED(hr))
    return fail(err, hr, dv, "CreateBuffer");
  const CD3D11_UNORDERED_ACCESS_VIEW_DESC ud(c.buf.Get(), DXGI_FORMAT_R32_TYPELESS, 0, bd.ByteWidth / 4, D3D11_BUFFER_UAV_FLAG_RAW);
  hr = dv->dev->CreateUnorderedAccessView(c.buf.Get(), &ud, &c.uav);
  if(FAILED(hr)) {
    c.buf.Reset();
    return fail(err, hr, dv, "CreateUnorderedAccessView");
  }
  return S_OK;
}

static bool mappable_copy(otoha_view v, const std::shared_ptr<otoha_device_impl>& device) {
  return device->map_caches && device != home_buffer(v);
}

static ID3D11ShaderResourceView* buffer_srv(otoha_device_impl* dv, otoha_view_impl::copy& c, otoha_error* err);
static HRESULT update_cbuffer(otoha_device_impl* dv, unsigned slot, const void* data, unsigned size, otoha_error* err);

static bool uniform_rows(const otoha_copy_run* runs, size_t count) {
  const size_t bytes = runs[0].bytes;
  if(bytes == 0 || (bytes % 4) != 0 || bytes * count >= (static_cast<size_t>(1) << 31u))
    return false;
  return std::all_of(runs, runs + count, [&](const otoha_copy_run& r) { return r.bytes == bytes && r.src % 4 == 0 && r.dst % 4 == 0; });
}

// The rows from which a kernel (move_rows) is the fastest way, as measured.
static size_t rows_for_kernel(const otoha_device_impl* dv, bool read) {
  if(dv->emulated)
    return read ? 16 : 256;
  return read ? 32 : 16;
}

static HRESULT move_rows(
    otoha_device_impl* dv, otoha_view_impl::copy& c, bool gather, const otoha_copy_run* runs, size_t count, const void* from, void* to, otoha_error* err) {
  assert(dv->mutex.held());
  assert(uniform_rows(runs, count));
  const UINT words = static_cast<UINT>(runs[0].bytes / 4);
  const UINT total = words * static_cast<UINT>(count);
  std::vector<uint32_t> packed(gather ? count : total + count);
  uint32_t* table = packed.data() + (gather ? 0 : total);
  for(size_t i = 0; i < count; ++i) {
    table[i] = static_cast<uint32_t>((gather ? runs[i].src : runs[i].dst) / 4);
    if(! gather)
      std::memcpy(&packed[i * words], static_cast<const unsigned char*>(from) + runs[i].src, runs[i].bytes);
  }
  otoha_view_impl::copy temp;
  HRESULT hr = make_buffer(dv, (total + static_cast<UINT>(count)) * 4, temp, err);
  if(FAILED(hr))
    return hr;
  // NOLINTBEGIN(misc-const-correctness): their addresses are passed as those of pointers to non-const
  ID3D11ShaderResourceView* srv = buffer_srv(dv, gather ? c : temp, err);
  ID3D11UnorderedAccessView* uav = gather ? temp.uav.Get() : c.uav.Get();
  // NOLINTEND(misc-const-correctness)
  Microsoft::WRL::ComPtr<ID3D11ComputeShader>& kernel = dv->rows_kernels[gather ? 1 : 0];
  if(srv != nullptr && kernel == nullptr) {
    hr = gather ? dv->dev->CreateComputeShader(gather_rows, sizeof gather_rows, nullptr, &kernel) :
                  dv->dev->CreateComputeShader(scatter_rows, sizeof scatter_rows, nullptr, &kernel);
    if(FAILED(hr))
      fail(err, hr, dv, "CreateComputeShader(rows)");
  }
  const UINT groups = (std::min)((total + rows_threads_per_group - 1) / rows_threads_per_group, 65535u);
  const std::array<UINT, 3> params = {words, total, groups * rows_threads_per_group};
  if(srv != nullptr && SUCCEEDED(hr))
    hr = update_cbuffer(dv, 0, params.data(), sizeof params, err);
  if(srv == nullptr || FAILED(hr)) {
    otoha_view_impl::pool_buffer(dv, temp);
    return FAILED(hr) ? hr : E_FAIL;
  }
  const D3D11_BOX box{.left = gather ? total * 4 : 0, .top = 0, .front = 0, .right = (total + static_cast<UINT>(count)) * 4, .bottom = 1, .back = 1};
  dv->ctx->UpdateSubresource(temp.buf.Get(), 0, &box, packed.data(), 0, 0);
  dv->ctx->CSSetShader(kernel.Get(), nullptr, 0);
  dv->ctx->CSSetConstantBuffers(0, 1, dv->cb[0].GetAddressOf());
  dv->ctx->CSSetUnorderedAccessViews(0, 1, &uav, nullptr);
  dv->ctx->CSSetShaderResources(0, 1, &srv);
  dv->ctx->Dispatch(groups, 1, 1);
  // NOLINTBEGIN(misc-const-correctness): their addresses are passed as those of pointers to non-const
  ID3D11UnorderedAccessView* no_uav = nullptr;
  ID3D11ShaderResourceView* no_srv = nullptr;
  ID3D11Buffer* no_cb = nullptr;
  // NOLINTEND(misc-const-correctness)
  dv->ctx->CSSetUnorderedAccessViews(0, 1, &no_uav, nullptr);
  dv->ctx->CSSetShaderResources(0, 1, &no_srv);
  dv->ctx->CSSetConstantBuffers(0, 1, &no_cb);
  dv->ctx->CSSetShader(nullptr, nullptr, 0);
  if(gather) {
    std::vector<otoha_copy_run> out(runs, runs + count);
    for(size_t i = 0; i < count; ++i)
      out[i].src = i * runs[i].bytes;
    hr = read_ranges(dv, temp.buf.Get(), out.data(), count, to, err);
  }
  otoha_view_impl::pool_buffer(dv, temp);
  return hr;
}

static HRESULT read_copy(otoha_device_impl* dv, otoha_view_impl::copy& c, const otoha_copy_run* runs, size_t count, void* to, otoha_error* err) {
  assert(dv->mutex.held());
  D3D11_BUFFER_DESC bd{};
  c.buf->GetDesc(&bd);
  if(bd.Usage == D3D11_USAGE_DEFAULT && (bd.CPUAccessFlags & flags_of(D3D11_CPU_ACCESS_READ)) != 0 && ! c.in_place) {
    D3D11_MAPPED_SUBRESOURCE m{};
    const HRESULT hr = dv->ctx->Map(c.buf.Get(), 0, D3D11_MAP_READ, 0, &m);
    if(FAILED(hr))
      return fail(err, hr, dv, "copy to host");
    for(size_t i = 0; i < count; ++i)
      std::memcpy(static_cast<unsigned char*>(to) + runs[i].dst, static_cast<const unsigned char*>(m.pData) + runs[i].src, runs[i].bytes);
    dv->ctx->Unmap(c.buf.Get(), 0);
    return S_OK;
  }
  if(count >= rows_for_kernel(dv, true) && uniform_rows(runs, count) && SUCCEEDED(move_rows(dv, c, true, runs, count, nullptr, to, nullptr)))
    return S_OK;
  return read_ranges(dv, c.buf.Get(), runs, count, to, err);
}

static range_set changed_since_base(otoha_view v, const range_set& put) {
  constexpr size_t block_bytes = 256;
  const auto* const host = static_cast<const unsigned char*>(v->host);
  const unsigned char* const base = v->base.data();
  range_set out;
  const range_set known = put & v->base_valid;
  for(const range_set::range& r : known.ranges())
    for(size_t at = r.begin; at < r.end;) {
      const size_t block = (std::min)(block_bytes, r.end - at);
      if(std::memcmp(host + at, base + at, block) == 0) {
        at += block;
        continue;
      }
      for(const size_t stop = at + block; at < stop;) {
        const size_t n = (std::min)(static_cast<size_t>(4), stop - at);
        if(std::memcmp(host + at, base + at, n) == 0) {
          at += n;
          continue;
        }
        size_t end = at + n;
        while(end < stop && std::memcmp(host + end, base + end, (std::min)(static_cast<size_t>(4), stop - end)) != 0)
          end += (std::min)(static_cast<size_t>(4), stop - end);
        out.add(at, end);
        at = end;
      }
    }
  out.add(put - v->base_valid);
  return out;
}

// Into the buffer that the application holds, the host copy is read once: a thread may be writing
// it through a reference to an element, and what it writes later differs from base. Where the
// application may have written that buffer since the host copy took in what it wrote (seen_epoch),
// only what the host copy changed since base goes there, which keeps what the application wrote
// elsewhere. Caller holds v->mutex.
static HRESULT push(otoha_view v, const std::shared_ptr<otoha_device_impl>& device, const range_set& part, otoha_error* err, bool make_current = true) {
  otoha_device_impl* dv = device.get();
  assert(dv->mutex.held());
  HRESULT hr = check_device(v, dv, err);
  if(FAILED(hr))
    return hr;
  if(v->in_place && device == v->home->device) {
    unmap_in_place(v);
    return S_OK;
  }
  otoha_view_impl::copy& c = v->copies[device];
  const range_set need = part - c.valid;
  if(need.empty())
    return S_OK;
  if(c.buf == nullptr) {
    hr = make_buffer(dv, buffer_width(v), c, err, mappable_copy(v, device));
    if(FAILED(hr))
      return hr;
  }
  const range_set put = need - nowhere(v);
  assert(v->host_valid.covers(put));
  const bool application = v->has_exported && device == v->home->device;
  if(! put.empty()) {
    std::vector<otoha_copy_run> runs = put.runs();
    const void* from = v->host;
    if(application) {
      if(v->seen_epoch != epoch_of(dv))
        runs = changed_since_base(v, put).runs();
      v->base.resize(v->bytes);
      for(const otoha_copy_run& r : runs)
        std::memcpy(v->base.data() + r.dst, static_cast<const unsigned char*>(v->host) + r.dst, r.bytes);
      from = v->base.data();
    }
    const bool moved = ! runs.empty() && runs.size() >= rows_for_kernel(dv, false) && c.uav != nullptr && uniform_rows(runs.data(), runs.size()) &&
                       SUCCEEDED(move_rows(dv, c, false, runs.data(), runs.size(), from, nullptr, nullptr));
    if(! moved) {
      for(const otoha_copy_run& r : runs) {
        hr = update_buffer(dv, c.buf.Get(), r.dst, r.bytes, static_cast<const unsigned char*>(from) + r.src, err);
        if(FAILED(hr)) {
          if(application)
            v->base_valid.remove(range_set::of(runs.data(), runs.size(), &otoha_copy_run::dst));
          return hr;
        }
      }
    }
    if(dv->immediate_views != 0)
      dv->ctx->Flush();
    if(application)
      v->base_valid.add(put);
  }
  if(make_current)
    c.valid.add(need);
  if(device == home_buffer(v))
    v->home_filled.add(make_current ? need : put);
  return S_OK;
}

// For refresh to go back to: an array filled by the host has no data in its own buffer until a
// kernel uses it. Where the host copy does not have the data, refresh keeps what was written.
// Caller holds v->mutex.
static void fill_home(otoha_view v, const range_set& part) {
  const std::shared_ptr<otoha_device_impl> home = home_buffer(v);
  if(! home)
    return;
  assert(home->mutex.held());
  const range_set need = part - v->home_filled - nowhere(v);
  if(! need.empty() && v->host_valid.covers(need))
    push(v, home, need, nullptr);
}

// Caller holds no mutex.
static void fill_home_steps(otoha_view v, const range_set& part) {
  otoha_device_impl* home = home_device(v);
  if(home == nullptr || v->in_place)
    return;
  for(int tries = 0; tries < 2; ++tries) {
    {
      const locked_step step(home, {v});
      see_application(v);
      const range_set need = part - v->home_filled - nowhere(v);
      if(need.empty() || v->host_valid.covers(need)) {
        fill_home(v, part);
        return;
      }
    }
    if(FAILED(host_current(v, part, nullptr)))
      return;
  }
}

// Caller holds v->mutex.
static HRESULT write_device(otoha_view v, const std::shared_ptr<otoha_device_impl>& device, const void* from, const otoha_copy_run* runs, size_t count, otoha_error* err) {
  assert(device->mutex.held());
  const range_set part = range_set::of(runs, count, &otoha_copy_run::dst);
  const span s = span_of(runs, count, &otoha_copy_run::dst);
  otoha_device_impl* dv = device.get();
  HRESULT hr = check_device(v, dv, err);
  if(FAILED(hr))
    return hr;
  // A current host copy stays so: it may serve the next reads by the host.
  const bool host_too = v->host_valid.covers(part) && ! part.is_whole(v->bytes);
  const auto to_host_copy = [&] {
    for(size_t i = 0; i < count; ++i)
      std::memmove(static_cast<unsigned char*>(v->host) + runs[i].dst, static_cast<const unsigned char*>(from) + runs[i].src, runs[i].bytes);
  };
  otoha_view_impl::copy& c = v->copies[device];
  if(c.buf == nullptr) {
    hr = make_buffer(dv, buffer_width(v), c, err, mappable_copy(v, device));
    if(FAILED(hr))
      return hr;
  }
  if(count >= rows_for_kernel(dv, false) && c.uav != nullptr && uniform_rows(runs, count) && SUCCEEDED(move_rows(dv, c, false, runs, count, from, nullptr, nullptr))) {
    if(host_too)
      to_host_copy();
  }
  else if(host_too && ! v->has_exported && count > 1 && s.end - s.first <= count * bytes_per_command && v->host_valid.covers(s.first, s.end) && c.valid.covers(s.first, s.end)) {
    // One command for the span, which the host copy has beside the ranges too.
    to_host_copy();
    hr = update_buffer(dv, c.buf.Get(), s.first, s.end - s.first, static_cast<unsigned char*>(v->host) + s.first, err);
  }
  else {
    for(size_t i = 0; i < count && SUCCEEDED(hr); ++i)
      hr = update_buffer(dv, c.buf.Get(), runs[i].dst, runs[i].bytes, static_cast<const unsigned char*>(from) + runs[i].src, err);
    if(SUCCEEDED(hr) && host_too)
      to_host_copy();
  }
  if(FAILED(hr))
    return hr;
  if(dv->immediate_views != 0)
    dv->ctx->Flush();
  written(v, dv, part, host_too);
  return S_OK;
}

// Caller holds v->mutex.
static void mark_exported(otoha_view v, const std::shared_ptr<otoha_device_impl>& device) {
  assert(v->home->device == device);
  v->copies[device].exported = true;
  v->has_exported = true;
  set_seen_epoch(v, epoch_of(device.get()));
  const std::scoped_lock lock(device->exported_mutex);
  if(std::find(device->exported.begin(), device->exported.end(), v) == device->exported.end())
    device->exported.push_back(v);
}

// The buffer becomes current only in owned: a thread that writes another part through a reference
// may be writing it now, believing the host copy the only valid one there, and a write that lands
// after merge_application compared it would be taken for one in the buffer. Caller holds v->mutex.
static HRESULT put_host_in_buffer(otoha_view v, const range_set& owned, otoha_error* err, bool take_in = true) {
  assert(v->home->device->mutex.held());
  HRESULT hr = take_in ? see_application(v, err) : S_OK;
  if(FAILED(hr))
    return hr;
  const range_set put = v->host_valid - valid_on(v, v->home->device.get());
  hr = push(v, v->home->device, put & owned, err);
  if(FAILED(hr))
    return hr;
  return push(v, v->home->device, put - owned, err, false);
}

// owned: the part of v that the operation uses. Caller holds no mutex.
static HRESULT commit(otoha_view v, const range_set& owned, otoha_error* err) {
  if(! v->has_exported)
    return S_OK;
  for(;;) {
    range_set elsewhere;
    {
      const locked_step step(v->home->device, {v});
      const HRESULT hr = see_application(v, err);
      if(FAILED(hr))
        return hr;
      elsewhere = range_set::whole(v->bytes) - valid_on(v, v->home->device.get()) - v->host_valid - nowhere(v);
      if(elsewhere.empty())
        return put_host_in_buffer(v, owned, err);
    }
    const HRESULT hr = host_current(v, elsewhere, err);
    if(FAILED(hr))
      return hr;
  }
}

// Does not commit what the host wrote. Caller holds no mutex.
static void drop_view(otoha_view v) noexcept {
  if(--v->refs != 0)
    return;
  if(! v->owned)
    try {
      host_current(v, range_set::whole(v->bytes), nullptr);
    }
    // NOLINTNEXTLINE(bugprone-empty-catch): a release reports nothing
    catch(...) {
    }
  delete v; // NOLINT(cppcoreguidelines-owning-memory): the last reference
}

// The epoch moves before the heads are updated: they then show nothing ready (update_ready), and
// the accesses wait for the lock in the runtime. The buffers are not read: what the application
// wrote under the lock before is kept (push). A buffer does not become current where the host may
// have written without the runtime since the last lock (host_may_write_since_lock): a thread may be
// writing there through a reference now. A thread in an operation on a data source holds it while
// that waits for its device: without wait nothing waits, and where another thread holds the list or
// a data source nothing is done and the result is false. While the list is held a data source in it
// is not deleted (its destructor takes the list first); one without references is being deleted.
// NOLINTNEXTLINE(bugprone-exception-escape): held has reserved the memory it takes
static bool commit_exported(otoha_device_impl* dv, bool wait) noexcept {
  assert(dv->mutex.held());
  const auto put = [](otoha_view_impl* v) {
    try {
      put_host_in_buffer(v, range_set::whole(v->bytes) - v->host_may_write_since_lock, nullptr, false);
    }
    // NOLINTNEXTLINE(bugprone-empty-catch): a failure is the device's, which its next use reports
    catch(...) {
    }
    v->host_may_write_since_lock.clear();
    update_ready(v);
  };
  const auto take = [dv] { std::atomic_ref<std::uint64_t>(dv->d3d_epoch).fetch_add(1, std::memory_order_release); };
  if(wait) {
    const std::scoped_lock list(dv->exported_mutex);
    take();
    for(otoha_view_impl* v : dv->exported)
      if(v->refs.load() != 0) {
        const std::scoped_lock lock(v->mutex);
        put(v);
      }
    return true;
  }
  const std::unique_lock<std::mutex> list(dv->exported_mutex, std::try_to_lock);
  if(! list.owns_lock())
    return false;
  std::vector<std::pair<otoha_view_impl*, std::unique_lock<std::mutex>>> held;
  try {
    held.reserve(dv->exported.size());
  }
  catch(const std::bad_alloc&) {
    return false;
  }
  for(otoha_view_impl* v : dv->exported)
    if(v->refs.load() != 0) {
      held.emplace_back(v, std::unique_lock<std::mutex>(v->mutex, std::try_to_lock));
      if(! held.back().second.owns_lock())
        return false;
    }
  take();
  for(auto& [v, lock] : held)
    put(v);
  return true;
}

static HRESULT update_cbuffer(otoha_device_impl* dv, unsigned slot, const void* data, unsigned size, otoha_error* err) {
  const size_t padded = (static_cast<size_t>(size != 0 ? size : 1) + 15) & ~static_cast<size_t>(15);
  if(padded > 65536) {
    set_error(err, E_INVALIDARG, "kernel arguments exceed 64 KiB");
    return E_INVALIDARG;
  }
  const auto bytes = static_cast<unsigned>(padded);
  // A dynamic buffer rewritten with WRITE_DISCARD gets fresh memory from the driver, so a
  // launch does not wait for the previous one to stop reading its arguments.
  if(dv->cb_size[slot] < bytes) {
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = bytes;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    Microsoft::WRL::ComPtr<ID3D11Buffer> larger;
    const HRESULT hr = dv->dev->CreateBuffer(&bd, nullptr, &larger);
    if(FAILED(hr)) {
      set_error(err, hr, "CreateBuffer(constant) failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, dv->dev.Get());
      return hr;
    }
    dv->cb[slot] = std::move(larger);
    dv->cb_size[slot] = bytes;
  }
  D3D11_MAPPED_SUBRESOURCE m{};
  const HRESULT hr = dv->ctx->Map(dv->cb[slot].Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
  if(FAILED(hr)) {
    set_error(err, hr, "Map(constant) failed (0x%08x)", static_cast<unsigned>(hr));
    add_removed_reason(err, dv->dev.Get());
    return hr;
  }
  std::memcpy(m.pData, data, size);
  std::memset(static_cast<unsigned char*>(m.pData) + size, 0, bytes - size);
  dv->ctx->Unmap(dv->cb[slot].Get(), 0);
  return S_OK;
}

namespace {
struct packed_size {
  size_t row, rows, slices;
  [[nodiscard]] size_t bytes() const { return row * rows * slices; }
};

struct block_layout {
  unsigned bytes = 0, width = 1, height = 1;
  bool depth = false;
  [[nodiscard]] bool host_copies() const { return bytes != 0 && ! depth; }
  [[nodiscard]] unsigned texel() const { return host_copies() && width == 1 && height == 1 ? bytes : 0; }
  // NOLINTNEXTLINE(*-avoid-c-arrays): as the functions of the interface have it
  [[nodiscard]] packed_size packed(const unsigned ext[3]) const {
    return {.row = static_cast<size_t>((ext[0] + width - 1) / width) * bytes, .rows = (ext[1] + height - 1) / height, .slices = ext[2]};
  }
};
}  // namespace

static block_layout format_layout(DXGI_FORMAT f) {
  switch(f) {
  case DXGI_FORMAT_R32G32B32A32_FLOAT:
  case DXGI_FORMAT_R32G32B32A32_UINT:
  case DXGI_FORMAT_R32G32B32A32_SINT: return {.bytes = 16};
  case DXGI_FORMAT_R32G32B32_FLOAT:
  case DXGI_FORMAT_R32G32B32_UINT:
  case DXGI_FORMAT_R32G32B32_SINT: return {.bytes = 12};
  case DXGI_FORMAT_R16G16B16A16_FLOAT:
  case DXGI_FORMAT_R16G16B16A16_UNORM:
  case DXGI_FORMAT_R16G16B16A16_UINT:
  case DXGI_FORMAT_R16G16B16A16_SNORM:
  case DXGI_FORMAT_R16G16B16A16_SINT:
  case DXGI_FORMAT_R32G32_FLOAT:
  case DXGI_FORMAT_R32G32_UINT:
  case DXGI_FORMAT_R32G32_SINT: return {.bytes = 8};
  case DXGI_FORMAT_R8G8B8A8_UNORM:
  case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
  case DXGI_FORMAT_R8G8B8A8_UINT:
  case DXGI_FORMAT_R8G8B8A8_SNORM:
  case DXGI_FORMAT_R8G8B8A8_SINT:
  case DXGI_FORMAT_R16G16_FLOAT:
  case DXGI_FORMAT_R16G16_UNORM:
  case DXGI_FORMAT_R16G16_UINT:
  case DXGI_FORMAT_R16G16_SNORM:
  case DXGI_FORMAT_R16G16_SINT:
  case DXGI_FORMAT_R32_FLOAT:
  case DXGI_FORMAT_R32_UINT:
  case DXGI_FORMAT_R32_SINT:
  case DXGI_FORMAT_B8G8R8A8_UNORM:
  case DXGI_FORMAT_B8G8R8X8_UNORM:
  case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
  case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB:
  case DXGI_FORMAT_R10G10B10A2_UNORM:
  case DXGI_FORMAT_R10G10B10A2_UINT:
  case DXGI_FORMAT_R11G11B10_FLOAT:
  case DXGI_FORMAT_R9G9B9E5_SHAREDEXP: return {.bytes = 4};
  case DXGI_FORMAT_R8G8_UNORM:
  case DXGI_FORMAT_R8G8_UINT:
  case DXGI_FORMAT_R8G8_SNORM:
  case DXGI_FORMAT_R8G8_SINT:
  case DXGI_FORMAT_R16_FLOAT:
  case DXGI_FORMAT_R16_UNORM:
  case DXGI_FORMAT_R16_UINT:
  case DXGI_FORMAT_R16_SNORM:
  case DXGI_FORMAT_R16_SINT:
  case DXGI_FORMAT_B5G6R5_UNORM:
  case DXGI_FORMAT_B5G5R5A1_UNORM:
  case DXGI_FORMAT_B4G4R4A4_UNORM: return {.bytes = 2};
  case DXGI_FORMAT_R8_UNORM:
  case DXGI_FORMAT_R8_UINT:
  case DXGI_FORMAT_R8_SNORM:
  case DXGI_FORMAT_R8_SINT:
  case DXGI_FORMAT_A8_UNORM: return {.bytes = 1};
  case DXGI_FORMAT_R8G8_B8G8_UNORM:
  case DXGI_FORMAT_G8R8_G8B8_UNORM: return {.bytes = 4, .width = 2};
  case DXGI_FORMAT_BC1_UNORM:
  case DXGI_FORMAT_BC1_UNORM_SRGB:
  case DXGI_FORMAT_BC4_UNORM:
  case DXGI_FORMAT_BC4_SNORM: return {.bytes = 8, .width = 4, .height = 4};
  case DXGI_FORMAT_BC2_UNORM:
  case DXGI_FORMAT_BC2_UNORM_SRGB:
  case DXGI_FORMAT_BC3_UNORM:
  case DXGI_FORMAT_BC3_UNORM_SRGB:
  case DXGI_FORMAT_BC5_UNORM:
  case DXGI_FORMAT_BC5_SNORM:
  case DXGI_FORMAT_BC6H_UF16:
  case DXGI_FORMAT_BC6H_SF16:
  case DXGI_FORMAT_BC7_UNORM:
  case DXGI_FORMAT_BC7_UNORM_SRGB: return {.bytes = 16, .width = 4, .height = 4};
  case DXGI_FORMAT_R24_UNORM_X8_TYPELESS:
  case DXGI_FORMAT_X24_TYPELESS_G8_UINT: return {.bytes = 4, .width = 1, .height = 1, .depth = true};
  case DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS:
  case DXGI_FORMAT_X32_TYPELESS_G8X24_UINT: return {.bytes = 8, .width = 1, .height = 1, .depth = true};
  default: return {.bytes = 0};
  }
}

static DXGI_FORMAT copy_group(DXGI_FORMAT f) {
  switch(f) {
  case DXGI_FORMAT_R32G32B32A32_FLOAT:
  case DXGI_FORMAT_R32G32B32A32_UINT:
  case DXGI_FORMAT_R32G32B32A32_SINT: return DXGI_FORMAT_R32G32B32A32_TYPELESS;
  case DXGI_FORMAT_R32G32B32_FLOAT:
  case DXGI_FORMAT_R32G32B32_UINT:
  case DXGI_FORMAT_R32G32B32_SINT: return DXGI_FORMAT_R32G32B32_TYPELESS;
  case DXGI_FORMAT_R16G16B16A16_FLOAT:
  case DXGI_FORMAT_R16G16B16A16_UNORM:
  case DXGI_FORMAT_R16G16B16A16_UINT:
  case DXGI_FORMAT_R16G16B16A16_SNORM:
  case DXGI_FORMAT_R16G16B16A16_SINT: return DXGI_FORMAT_R16G16B16A16_TYPELESS;
  case DXGI_FORMAT_R32G32_FLOAT:
  case DXGI_FORMAT_R32G32_UINT:
  case DXGI_FORMAT_R32G32_SINT: return DXGI_FORMAT_R32G32_TYPELESS;
  case DXGI_FORMAT_R10G10B10A2_UNORM:
  case DXGI_FORMAT_R10G10B10A2_UINT: return DXGI_FORMAT_R10G10B10A2_TYPELESS;
  case DXGI_FORMAT_R8G8B8A8_UNORM:
  case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
  case DXGI_FORMAT_R8G8B8A8_UINT:
  case DXGI_FORMAT_R8G8B8A8_SNORM:
  case DXGI_FORMAT_R8G8B8A8_SINT: return DXGI_FORMAT_R8G8B8A8_TYPELESS;
  case DXGI_FORMAT_R16G16_FLOAT:
  case DXGI_FORMAT_R16G16_UNORM:
  case DXGI_FORMAT_R16G16_UINT:
  case DXGI_FORMAT_R16G16_SNORM:
  case DXGI_FORMAT_R16G16_SINT: return DXGI_FORMAT_R16G16_TYPELESS;
  case DXGI_FORMAT_R32_FLOAT:
  case DXGI_FORMAT_R32_UINT:
  case DXGI_FORMAT_R32_SINT:
  case DXGI_FORMAT_D32_FLOAT: return DXGI_FORMAT_R32_TYPELESS;
  case DXGI_FORMAT_B8G8R8A8_UNORM:
  case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8A8_TYPELESS;
  case DXGI_FORMAT_B8G8R8X8_UNORM:
  case DXGI_FORMAT_B8G8R8X8_UNORM_SRGB: return DXGI_FORMAT_B8G8R8X8_TYPELESS;
  case DXGI_FORMAT_R8G8_UNORM:
  case DXGI_FORMAT_R8G8_UINT:
  case DXGI_FORMAT_R8G8_SNORM:
  case DXGI_FORMAT_R8G8_SINT: return DXGI_FORMAT_R8G8_TYPELESS;
  case DXGI_FORMAT_R16_FLOAT:
  case DXGI_FORMAT_R16_UNORM:
  case DXGI_FORMAT_R16_UINT:
  case DXGI_FORMAT_R16_SNORM:
  case DXGI_FORMAT_R16_SINT:
  case DXGI_FORMAT_D16_UNORM: return DXGI_FORMAT_R16_TYPELESS;
  case DXGI_FORMAT_D24_UNORM_S8_UINT:
  case DXGI_FORMAT_R24_UNORM_X8_TYPELESS:
  case DXGI_FORMAT_X24_TYPELESS_G8_UINT: return DXGI_FORMAT_R24G8_TYPELESS;
  case DXGI_FORMAT_D32_FLOAT_S8X24_UINT:
  case DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS:
  case DXGI_FORMAT_X32_TYPELESS_G8X24_UINT: return DXGI_FORMAT_R32G8X24_TYPELESS;
  case DXGI_FORMAT_BC1_UNORM:
  case DXGI_FORMAT_BC1_UNORM_SRGB: return DXGI_FORMAT_BC1_TYPELESS;
  case DXGI_FORMAT_BC2_UNORM:
  case DXGI_FORMAT_BC2_UNORM_SRGB: return DXGI_FORMAT_BC2_TYPELESS;
  case DXGI_FORMAT_BC3_UNORM:
  case DXGI_FORMAT_BC3_UNORM_SRGB: return DXGI_FORMAT_BC3_TYPELESS;
  case DXGI_FORMAT_BC4_UNORM:
  case DXGI_FORMAT_BC4_SNORM: return DXGI_FORMAT_BC4_TYPELESS;
  case DXGI_FORMAT_BC5_UNORM:
  case DXGI_FORMAT_BC5_SNORM: return DXGI_FORMAT_BC5_TYPELESS;
  case DXGI_FORMAT_BC6H_UF16:
  case DXGI_FORMAT_BC6H_SF16: return DXGI_FORMAT_BC6H_TYPELESS;
  case DXGI_FORMAT_BC7_UNORM:
  case DXGI_FORMAT_BC7_UNORM_SRGB: return DXGI_FORMAT_BC7_TYPELESS;
  case DXGI_FORMAT_R8_UNORM:
  case DXGI_FORMAT_R8_UINT:
  case DXGI_FORMAT_R8_SNORM:
  case DXGI_FORMAT_R8_SINT: return DXGI_FORMAT_R8_TYPELESS;
  default: return f;
  }
}

// Not SRGB: a view in an SRGB format is the application's choice. The groups of depth buffers and
// BC6H have none, as in MSVC's C++ AMP.
static bool typeless_view_format(DXGI_FORMAT f, otoha_element element, DXGI_FORMAT* typed) {
  struct group {
    DXGI_FORMAT typeless, unorm, norm, sint, uint, flt;
  };
  constexpr DXGI_FORMAT u = DXGI_FORMAT_UNKNOWN;
  // clang-format off
  // NOLINTBEGIN(modernize-use-designated-initializers): a table
  static constexpr auto groups = std::to_array<group>({
      {DXGI_FORMAT_R32G32B32A32_TYPELESS, u, u, DXGI_FORMAT_R32G32B32A32_SINT, DXGI_FORMAT_R32G32B32A32_UINT, DXGI_FORMAT_R32G32B32A32_FLOAT},
      {DXGI_FORMAT_R32G32B32_TYPELESS, u, u, DXGI_FORMAT_R32G32B32_SINT, DXGI_FORMAT_R32G32B32_UINT, DXGI_FORMAT_R32G32B32_FLOAT},
      {DXGI_FORMAT_R16G16B16A16_TYPELESS, DXGI_FORMAT_R16G16B16A16_UNORM, DXGI_FORMAT_R16G16B16A16_SNORM, DXGI_FORMAT_R16G16B16A16_SINT,
       DXGI_FORMAT_R16G16B16A16_UINT, DXGI_FORMAT_R16G16B16A16_FLOAT,},
      {DXGI_FORMAT_R32G32_TYPELESS, u, u, DXGI_FORMAT_R32G32_SINT, DXGI_FORMAT_R32G32_UINT, DXGI_FORMAT_R32G32_FLOAT},
      {DXGI_FORMAT_R10G10B10A2_TYPELESS, DXGI_FORMAT_R10G10B10A2_UNORM, u, u, DXGI_FORMAT_R10G10B10A2_UINT, u},
      {DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_SNORM, DXGI_FORMAT_R8G8B8A8_SINT,
       DXGI_FORMAT_R8G8B8A8_UINT, u,},
      {DXGI_FORMAT_R16G16_TYPELESS, DXGI_FORMAT_R16G16_UNORM, DXGI_FORMAT_R16G16_SNORM, DXGI_FORMAT_R16G16_SINT,
       DXGI_FORMAT_R16G16_UINT, DXGI_FORMAT_R16G16_FLOAT,},
      {DXGI_FORMAT_R32_TYPELESS, u, u, DXGI_FORMAT_R32_SINT, DXGI_FORMAT_R32_UINT, DXGI_FORMAT_R32_FLOAT},
      {DXGI_FORMAT_R8G8_TYPELESS, DXGI_FORMAT_R8G8_UNORM, DXGI_FORMAT_R8G8_SNORM, DXGI_FORMAT_R8G8_SINT, DXGI_FORMAT_R8G8_UINT, u},
      {DXGI_FORMAT_R16_TYPELESS, DXGI_FORMAT_R16_UNORM, DXGI_FORMAT_R16_SNORM, DXGI_FORMAT_R16_SINT, DXGI_FORMAT_R16_UINT,
       DXGI_FORMAT_R16_FLOAT,},
      {DXGI_FORMAT_R8_TYPELESS, DXGI_FORMAT_R8_UNORM, DXGI_FORMAT_R8_SNORM, DXGI_FORMAT_R8_SINT, DXGI_FORMAT_R8_UINT, u},
      {DXGI_FORMAT_B8G8R8A8_TYPELESS, DXGI_FORMAT_B8G8R8A8_UNORM, u, u, u, u},
      {DXGI_FORMAT_B8G8R8X8_TYPELESS, DXGI_FORMAT_B8G8R8X8_UNORM, u, u, u, u},
      {DXGI_FORMAT_BC1_TYPELESS, DXGI_FORMAT_BC1_UNORM, u, u, u, u},
      {DXGI_FORMAT_BC2_TYPELESS, DXGI_FORMAT_BC2_UNORM, u, u, u, u},
      {DXGI_FORMAT_BC3_TYPELESS, DXGI_FORMAT_BC3_UNORM, u, u, u, u},
      {DXGI_FORMAT_BC4_TYPELESS, DXGI_FORMAT_BC4_UNORM, u, u, u, u},
      {DXGI_FORMAT_BC5_TYPELESS, DXGI_FORMAT_BC5_UNORM, u, u, u, u},
      {DXGI_FORMAT_BC6H_TYPELESS, u, u, u, u, u},
      {DXGI_FORMAT_BC7_TYPELESS, DXGI_FORMAT_BC7_UNORM, u, u, u, u},
      {DXGI_FORMAT_R24G8_TYPELESS, u, u, u, u, u},
      {DXGI_FORMAT_R32G8X24_TYPELESS, u, u, u, u, u},
  });
  // NOLINTEND(modernize-use-designated-initializers)
  // clang-format on
  for(const group& g : groups) {
    if(g.typeless != f)
      continue;
    switch(element) {
    case otoha_element::unorm: *typed = g.unorm; break;
    case otoha_element::norm: *typed = g.norm; break;
    case otoha_element::int_: *typed = g.sint; break;
    case otoha_element::uint:
    case otoha_element::double_: *typed = g.uint; break;
    case otoha_element::float_: *typed = g.flt; break;
    default: *typed = u; break;
    }
    return true;
  }
  return false;
}

static bool is_r32(DXGI_FORMAT f) {
  return f == DXGI_FORMAT_R32_FLOAT || f == DXGI_FORMAT_R32_UINT || f == DXGI_FORMAT_R32_SINT;
}

static ID3D11ShaderResourceView* texture_srv(otoha_texture t, unsigned mip, unsigned levels, otoha_error* err) {
  assert(t->av->device->mutex.held());
  auto& v = t->srvs[{mip, levels}];
  if(v != nullptr)
    return v.Get();
  D3D11_SRV_DIMENSION dimension = D3D11_SRV_DIMENSION_TEXTURE3D;
  if(t->dim == 1)
    dimension = D3D11_SRV_DIMENSION_TEXTURE1D;
  else if(t->dim == 2)
    dimension = D3D11_SRV_DIMENSION_TEXTURE2D;
  const CD3D11_SHADER_RESOURCE_VIEW_DESC d(dimension, t->view_format, mip, levels != 0 ? levels : static_cast<UINT>(-1));
  const HRESULT hr = t->av->device->dev->CreateShaderResourceView(t->res.Get(), &d, &v);
  if(FAILED(hr)) {
    set_error(err, hr, "CreateShaderResourceView failed (0x%08x)", static_cast<unsigned>(hr));
    add_removed_reason(err, t->av->device->dev.Get());
    return nullptr;
  }
  return v.Get();
}

static ID3D11UnorderedAccessView* texture_uav(otoha_texture t, unsigned mip, otoha_error* err) {
  auto& v = t->uavs[mip];
  if(v != nullptr)
    return v.Get();
  D3D11_UAV_DIMENSION dimension = D3D11_UAV_DIMENSION_TEXTURE3D;
  if(t->dim == 1)
    dimension = D3D11_UAV_DIMENSION_TEXTURE1D;
  else if(t->dim == 2)
    dimension = D3D11_UAV_DIMENSION_TEXTURE2D;
  const CD3D11_UNORDERED_ACCESS_VIEW_DESC d(dimension, t->view_format, mip);
  const HRESULT hr = t->av->device->dev->CreateUnorderedAccessView(t->res.Get(), &d, &v);
  if(FAILED(hr)) {
    set_error(
        err,
        hr,
        "CreateUnorderedAccessView for the texture failed (0x%08x); the format may not "
        "support typed UAV stores",
        static_cast<unsigned>(hr));
    add_removed_reason(err, t->av->device->dev.Get());
    return nullptr;
  }
  return v.Get();
}

// NOLINTNEXTLINE(*-avoid-c-arrays): as the functions of the interface have it
static HRESULT texture_staging(otoha_texture t, const unsigned box[3], Microsoft::WRL::ComPtr<ID3D11Resource>& out) {
  assert(t->av->device->mutex.held());
  const block_layout f = format_layout(t->view_format);
  const std::array<unsigned, 3> ext = {(box[0] + f.width - 1) / f.width * f.width, (box[1] + f.height - 1) / f.height * f.height, box[2]};
  HRESULT hr = S_OK;
  if(t->dim == 1) {
    D3D11_TEXTURE1D_DESC d{};
    Microsoft::WRL::ComPtr<ID3D11Texture1D> src;
    t->res.As(&src);
    src->GetDesc(&d);
    d.Width = ext[0];
    d.ArraySize = 1;
    d.MipLevels = 1;
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.MiscFlags = 0;
    d.CPUAccessFlags = flags_of(D3D11_CPU_ACCESS_READ, D3D11_CPU_ACCESS_WRITE);
    Microsoft::WRL::ComPtr<ID3D11Texture1D> s;
    hr = t->av->device->dev->CreateTexture1D(&d, nullptr, &s);
    out = s;
  }
  else if(t->dim == 2) {
    D3D11_TEXTURE2D_DESC d{};
    Microsoft::WRL::ComPtr<ID3D11Texture2D> src;
    t->res.As(&src);
    src->GetDesc(&d);
    d.Width = ext[0];
    d.Height = ext[1];
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.SampleDesc = {.Count = 1, .Quality = 0};
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.MiscFlags = 0;
    d.CPUAccessFlags = flags_of(D3D11_CPU_ACCESS_READ, D3D11_CPU_ACCESS_WRITE);
    Microsoft::WRL::ComPtr<ID3D11Texture2D> s;
    hr = t->av->device->dev->CreateTexture2D(&d, nullptr, &s);
    out = s;
  }
  else {
    D3D11_TEXTURE3D_DESC d{};
    Microsoft::WRL::ComPtr<ID3D11Texture3D> src;
    t->res.As(&src);
    src->GetDesc(&d);
    d.Width = ext[0];
    d.Height = ext[1];
    d.Depth = ext[2];
    d.MipLevels = 1;
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.MiscFlags = 0;
    d.CPUAccessFlags = flags_of(D3D11_CPU_ACCESS_READ, D3D11_CPU_ACCESS_WRITE);
    Microsoft::WRL::ComPtr<ID3D11Texture3D> s;
    hr = t->av->device->dev->CreateTexture3D(&d, nullptr, &s);
    out = s;
  }
  return hr;
}

static unsigned char* map_staging(otoha_texture t, otoha_error* err) {
  assert(t->av->device->mutex.held());
  if(t->mapped == nullptr) {
    D3D11_MAPPED_SUBRESOURCE m{};
    const HRESULT hr = t->av->device->ctx->Map(t->res.Get(), 0, D3D11_MAP_READ_WRITE, 0, &m);
    if(FAILED(hr)) {
      set_error(err, hr, "mapping a staging texture failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, t->av->device->dev.Get());
      return nullptr;
    }
    t->mapped = m.pData;
    t->row_pitch = m.RowPitch;
    t->depth_pitch = m.DepthPitch;
  }
  return static_cast<unsigned char*>(t->mapped);
}

static void unmap_staging(otoha_texture t) {
  assert(t->av->device->mutex.held());
  if(t->mapped != nullptr) {
    t->av->device->ctx->Unmap(t->res.Get(), 0);
    t->mapped = nullptr;
  }
}

extern "C" {

void OTOHA_INTERFACE() noexcept {}

const char* otoha_error_text(const otoha_error* err) noexcept {
  return err == t_error_text.err ? t_error_text.text.c_str() : err->message;
}

int otoha_default_view(otoha_av* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    otoha_accel_impl* acc = nullptr;
    {
      const std::scoped_lock lock(g_accels_mutex);
      accelerators();
      acc = g_default_accel;
      g_default_used = true;
    }
    if(! acc) {
      set_error(err, E_FAIL, "no Direct3D 11 accelerator is available");
      return 1;
    }
    return otoha_accel_default_view(acc, out, err);
  });
}

unsigned otoha_accel_list(otoha_accel* out, unsigned capacity) noexcept {
  const std::scoped_lock lock(g_accels_mutex);
  const std::vector<otoha_accel_impl*>& all = accelerators();
  std::copy_n(all.begin(), (std::min<size_t>)(capacity, all.size()), out);
  return static_cast<unsigned>(all.size());
}

otoha_accel otoha_accel_find(const wchar_t* path) noexcept {
  const std::scoped_lock lock(g_accels_mutex);
  const std::vector<otoha_accel_impl*>& all = accelerators();
  if(_wcsicmp(path, L"default") == 0)
    return g_default_accel;
  for(otoha_accel_impl* acc : all)
    if(_wcsicmp(acc->path.c_str(), path) == 0)
      return acc;
  return nullptr;
}

int otoha_accel_set_default(const wchar_t* path) noexcept {
  const std::scoped_lock lock(g_accels_mutex);
  accelerators();
  if(g_default_used || g_default_set)
    return 0;
  otoha_accel_impl* acc = otoha_accel_find(path);
  if(acc == nullptr) // any of them, the cpu accelerator too
    return 0;
  g_default_accel = acc;
  g_default_set = true;
  return 1;
}

// Outside g_accels_mutex: it may create acc's default view. The noexcept callers report no error:
// an accelerator whose default view cannot be made has no CPU access.
static bool cpu_accessible(otoha_accel_impl* acc) noexcept {
  if(acc->cpu)
    return true;
  try {
    const otoha_av_impl* av = default_view(acc, nullptr);
    return av != nullptr && (device_caps(av) & otoha_cap::shared_memory) != otoha_cap::none;
  }
  catch(...) {
    return false;
  }
}

// As MSVC's C++ AMP chooses (it looks for the Microsoft Basic Render Driver adapter).
static int runtime_cpu_access(otoha_accel_impl* acc) noexcept {
  return (acc->cpu || acc->type == D3D_DRIVER_TYPE_WARP) && cpu_accessible(acc) ? access_read_write : access_none;
}

int otoha_accel_default_cpu_access(otoha_accel acc, int use) noexcept {
  bool unresolved = false;
  {
    const std::scoped_lock lock(g_accels_mutex);
    unresolved = acc->cpu_access < 0;
  }
  const int runtime = unresolved ? runtime_cpu_access(acc) : access_none;
  const std::scoped_lock lock(g_accels_mutex);
  if(acc->cpu_access < 0)
    acc->cpu_access = runtime;
  if(use != 0)
    acc->cpu_access_used = true;
  return acc->cpu_access;
}

int otoha_accel_set_default_cpu_access(otoha_accel acc, int type) noexcept {
  if(type != access_auto && (static_cast<unsigned>(type) & static_cast<unsigned>(access_read_write)) != 0 && ! cpu_accessible(acc))
    return 0;
  const std::scoped_lock lock(g_accels_mutex);
  if(acc->cpu_access_set || acc->cpu_access_used)
    return 0;
  if(type == access_auto) // the choice stays the runtime's, which another call may still override
    return 1;
  acc->cpu_access = type;
  acc->cpu_access_set = true;
  return 1;
}

void otoha_accel_get_info(otoha_accel acc, otoha_accel_info* out) noexcept {
  out->path = acc->path.c_str();
  out->description = acc->description.c_str();
  out->version = acc->version;
  out->dedicated_memory_kb = acc->dedicated_kb;
  out->is_emulated = static_cast<int>(acc->emulated);
  out->has_display = static_cast<int>(acc->display);
  out->is_debug = static_cast<int>(! acc->cpu && debug_layer() && ! acc->debug_failed);
  out->is_cpu = static_cast<int>(acc->cpu);
}

int otoha_accel_default_view(otoha_accel acc, otoha_av* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    *out = default_view(acc, err);
    otoha_av_retain(*out);
    return *out ? 0 : 1;
  });
}

int otoha_accel_create_view(otoha_accel acc, int immediate, int disable_timeout, otoha_av* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    *out = create_view(acc, immediate != 0, disable_timeout != 0, err);
    return *out ? 0 : 1;
  });
}

otoha_accel otoha_av_accelerator(otoha_av av) noexcept {
  return av->accel;
}

otoha_av_flag otoha_av_flags(otoha_av av) noexcept {
  const UINT created = av->device->dev != nullptr ? av->device->dev->GetCreationFlags() : 0;
  return (av->immediate ? otoha_av_flag::immediate : otoha_av_flag::none) |
         ((created & flags_of(D3D11_CREATE_DEVICE_DEBUG)) != 0 ? otoha_av_flag::debug : otoha_av_flag::none) |
         ((created & flags_of(D3D11_CREATE_DEVICE_DISABLE_GPU_TIMEOUT)) != 0 ? otoha_av_flag::timeout_disabled : otoha_av_flag::none);
}

unsigned otoha_av_version(otoha_av av) noexcept {
  return av->device->dev != nullptr ? static_cast<unsigned>(av->device->dev->GetFeatureLevel()) : av->accel->version;
}

void* otoha_sampler_get_d3d(otoha_av av, const otoha_sampler_desc* desc, otoha_error* err) noexcept {
  return guarded(err, static_cast<void*>(nullptr), [&]() -> void* {
    if(! av->device->dev) {
      set_error(err, E_NOTIMPL, "the cpu accelerator has no sampler states");
      return nullptr;
    }
    const std::scoped_lock lock(av->device->mutex);
    ID3D11SamplerState* s = sampler_state(av->device.get(), *desc, err);
    if(! s)
      return nullptr;
    s->AddRef();
    return static_cast<IUnknown*>(s);
  });
}

int otoha_sampler_from_d3d(void* iunknown, otoha_sampler_desc* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    Microsoft::WRL::ComPtr<ID3D11SamplerState> s;
    if(! iunknown || FAILED(static_cast<IUnknown*>(iunknown)->QueryInterface(IID_PPV_ARGS(&s)))) {
      set_error(err, E_INVALIDARG, "make_sampler: not an ID3D11SamplerState");
      return 1;
    }
    D3D11_SAMPLER_DESC d;
    s->GetDesc(&d);
    std::memcpy(out, &d, sizeof(d));
    return 0;
  });
}

void otoha_av_flush(otoha_av av) noexcept {
  if(av->device->dev == nullptr)
    return;
  const std::scoped_lock lock(av->device->mutex);
  av->device->ctx->Flush();
}

void otoha_av_wait(otoha_av av) noexcept {
  otoha_marker_wait(av, otoha_av_marker(av));
}
}

namespace {
// Event queries are only the fallback: WARP reports some kernels done to them only a scheduler tick
// after they are, to a program that waits for nothing else. Where the fence may be early, both.
struct marker_impl {
  UINT64 value = 0;
  Microsoft::WRL::ComPtr<ID3D11Query> query;
};
}  // namespace

static ID3D11Fence* marker_fence(otoha_device_impl* dv) {
  assert(dv->mutex.held());
  if(! dv->fence_checked) {
    dv->fence_checked = true;
    Microsoft::WRL::ComPtr<ID3D11Device5> dev5;
    if(FAILED(dv->dev.As(&dev5)) || FAILED(dv->ctx.As(&dv->ctx4)) || FAILED(dev5->CreateFence(0, D3D11_FENCE_FLAG_NONE, IID_PPV_ARGS(&dv->fence))))
      dv->fence.Reset();
    // On WARP with the GPU timeout, a fence is reached although a kernel ahead of it has been
    // compiled or run for some seconds and goes on, to end well, and those after that fence at once
    // until it has. Event queries and Map wait for the end.
    DXGI_ADAPTER_DESC d{};
    dv->fence_may_be_early = adapter_of(dv->dev.Get(), &d) != nullptr && is_warp(d) &&
                             (dv->dev->GetCreationFlags() & flags_of(D3D11_CREATE_DEVICE_DISABLE_GPU_TIMEOUT)) == 0;
  }
  return dv->fence.Get();
}

static bool set_marker(otoha_device_impl* dv, marker_impl& m) {
  assert(dv->mutex.held());
  ID3D11Fence* f = marker_fence(dv);
  const D3D11_QUERY_DESC qd{.Query = D3D11_QUERY_EVENT, .MiscFlags = 0};
  if(f != nullptr && dv->fence_may_be_early && SUCCEEDED(dv->dev->CreateQuery(&qd, &m.query)))
    dv->ctx->End(m.query.Get());
  if(f != nullptr && SUCCEEDED(dv->ctx4->Signal(f, dv->fence_value + 1))) {
    m.value = ++dv->fence_value;
  }
  else if(m.query == nullptr) { // an event query, also where the fence could not be signaled (it would never be reached)
    if(FAILED(dv->dev->CreateQuery(&qd, &m.query)))
      return false;
    dv->ctx->End(m.query.Get());
  }
  dv->ctx->Flush();
  return true;
}

static void wait_fence(const otoha_device_impl* dv, UINT64 value) {
  // Spins for a millisecond, then sleeps on an event: waking from an event takes longer than seeing
  // the value change.
  const auto spin_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(1);
  while(dv->fence->GetCompletedValue() < value) {
    if(std::chrono::steady_clock::now() < spin_until)
      continue;
    HANDLE e = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    const bool armed = e != nullptr && SUCCEEDED(dv->fence->SetEventOnCompletion(value, e));
    if(armed)
      WaitForSingleObject(e, INFINITE);
    if(e != nullptr)
      CloseHandle(e);
    if(armed)
      return;
    SwitchToThread();
  }
}

static void wait_marker(otoha_device_impl* dv, const marker_impl& m) {
  if(m.value != 0)
    wait_fence(dv, m.value);
  if(m.query == nullptr)
    return;
  const auto sleep_from = std::chrono::steady_clock::now() + std::chrono::milliseconds(20);
  for(;;) {
    {
      const std::scoped_lock lock(dv->mutex);
      BOOL done = FALSE;
      if(dv->ctx->GetData(m.query.Get(), &done, sizeof(done), 0) != S_FALSE)
        return;
    }
    // After a fence that was right, the query is done at once; after an early one, the wait is long.
    if(m.value != 0 && std::chrono::steady_clock::now() > sleep_from)
      Sleep(1);
    else
      SwitchToThread();
  }
}

static void wait_idle(otoha_device_impl* dv) {
  marker_impl m;
  bool set = false;
  {
    const std::scoped_lock lock(dv->mutex);
    set = set_marker(dv, m);
  }
  if(set)
    wait_marker(dv, m);
}

extern "C" {

void* otoha_av_marker(otoha_av av) noexcept {
  if(av->device->dev == nullptr)
    return nullptr;
  std::unique_ptr<marker_impl> m(new(std::nothrow) marker_impl);
  if(! m) {
    wait_idle(av->device.get());
    return nullptr;
  }
  const std::scoped_lock lock(av->device->mutex);
  return set_marker(av->device.get(), *m) ? m.release() : nullptr;
}

void otoha_marker_wait(otoha_av av, void* marker) noexcept {
  if(marker == nullptr)
    return;
  const std::unique_ptr<marker_impl> m(static_cast<marker_impl*>(marker));
  wait_marker(av->device.get(), *m);
}

otoha_view otoha_view_create(void* host, size_t bytes, otoha_error* err) noexcept {
  return guarded(err, static_cast<otoha_view>(nullptr), [&] {
    auto v = std::make_unique<otoha_view_impl>();
    v->host = host;
    v->bytes = bytes;
    v->host_valid = range_set::whole(bytes);
    update_ready(v.get());
    return v.release();
  });
}

otoha_view otoha_view_create_owned(size_t bytes, void** host, otoha_error* err) noexcept {
  return guarded(err, static_cast<otoha_view>(nullptr), [&]() -> otoha_view {
    auto v = std::make_unique<otoha_view_impl>();
    // NOLINTNEXTLINE(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory): storage frees it
    v->storage.reset(static_cast<unsigned char*>(std::calloc(bytes ? bytes : 4, 1)));
    if(! v->storage) { // the memory of the array, not an object of the runtime's own: out_of_memory
      set_error(err, E_OUTOFMEMORY, "allocating %zu bytes of host memory failed", bytes);
      return nullptr;
    }
    v->host = v->storage.get();
    v->bytes = bytes;
    v->owned = true;
    v->host_valid = range_set::whole(bytes);
    update_ready(v.get());
    *host = v->host;
    return v.release();
  });
}

otoha_view otoha_view_create_array(otoha_av av, size_t bytes, int cpu_access, void** host, otoha_error* err) noexcept {
  if((static_cast<unsigned>(cpu_access) & static_cast<unsigned>(access_read_write)) == 0 || av->device->dev == nullptr) {
    otoha_view v = otoha_view_create_owned(bytes, host, err);
    if(v != nullptr)
      otoha_view_set_av(v, av);
    return v;
  }
  return guarded(err, static_cast<otoha_view>(nullptr), [&]() -> otoha_view {
    if((device_caps(av) & otoha_cap::shared_memory) == otoha_cap::none) {
      set_error(err, E_NOTIMPL, "array: CPU access needs an accelerator that supports cpu_shared_memory");
      return nullptr;
    }
    if(bytes > max_buffer_bytes) {
      set_error(err, E_OUTOFMEMORY, "an array of %zu bytes does not fit a buffer of an accelerator (at most 2 GiB)", bytes);
      return nullptr;
    }
    auto v = std::make_unique<otoha_view_impl>();
    v->bytes = bytes;
    v->owned = true;
    otoha_device_impl* dv = av->device.get();
    // A default buffer that the CPU maps, as MSVC's C++ AMP makes them; read and write access for
    // any access_type, which only limits what the host does through the array.
    otoha_view_impl::copy c;
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = buffer_width(v.get());
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.BindFlags = flags_of(D3D11_BIND_UNORDERED_ACCESS, D3D11_BIND_SHADER_RESOURCE);
    bd.CPUAccessFlags = flags_of(D3D11_CPU_ACCESS_READ, D3D11_CPU_ACCESS_WRITE);
    bd.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
    const std::scoped_lock lock(dv->mutex);
    D3D11_MAPPED_SUBRESOURCE m{};
    for(auto p = dv->in_place_pool.rbegin(); p != dv->in_place_pool.rend(); ++p)
      if(p->width == bd.ByteWidth) {
        c.buf = std::move(p->buf);
        c.uav = std::move(p->uav);
        c.srv = std::move(p->srv);
        m.pData = p->mapped;
        dv->in_place_pool_bytes -= p->width;
        dv->in_place_pool.erase(std::next(p).base());
        break;
      }
    HRESULT hr = S_OK;
    if(! c.buf) {
      hr = dv->dev->CreateBuffer(&bd, nullptr, &c.buf);
      if(FAILED(hr)) {
        fail(err, hr, dv, "CreateBuffer(CPU access)");
        return nullptr;
      }
      const CD3D11_UNORDERED_ACCESS_VIEW_DESC ud(c.buf.Get(), DXGI_FORMAT_R32_TYPELESS, 0, bd.ByteWidth / 4, D3D11_BUFFER_UAV_FLAG_RAW);
      hr = dv->dev->CreateUnorderedAccessView(c.buf.Get(), &ud, &c.uav);
    }
    if(SUCCEEDED(hr) && ! m.pData)
      hr = dv->ctx->Map(c.buf.Get(), 0, D3D11_MAP_READ_WRITE, 0, &m);
    if(FAILED(hr)) {
      fail(err, hr, dv, "mapping an array with CPU access");
      return nullptr;
    }
    std::memset(m.pData, 0, bd.ByteWidth); // as the host memory of the other arrays
    c.valid = range_set::whole(bytes);
    c.in_place = true;
    v->host_valid = range_set::whole(bytes);
    v->host = m.pData;
    v->in_place = true;
    v->mapped = true;
    v->array = true;
    otoha_av_retain(av);
    v->home = av;
    v->copies.emplace(av->device, std::move(c));
    update_ready(v.get());
    *host = v->host;
    return v.release();
  });
}

size_t otoha_view_bytes(otoha_view v) noexcept {
  return v->bytes;
}
int otoha_view_owned(otoha_view v) noexcept {
  return static_cast<int>(v->owned);
}

void otoha_view_retain(otoha_view v) noexcept {
  if(v != nullptr)
    ++v->refs;
}

static void release_view(otoha_view v, bool array) noexcept {
  if(array) {
    const std::scoped_lock lock(v->mutex);
    v->array = false;
  }
  if(v->has_exported) {
    // Before the reference goes: after it, another thread may delete v.
    try {
      commit(v, range_set(), nullptr);
      const locked_step step(home_device(v), {v});
      see_application(v);
      unmap_exported(v);
      // The caches are those of the array_views: a later one sees what the application has in the
      // buffer by then.
      if(v->refs <= (v->array ? 2 : 1))
        drop_caches(v, range_set::whole(v->bytes));
    }
    // NOLINTNEXTLINE(bugprone-empty-catch): a release reports nothing
    catch(...) {
    }
  }
  drop_view(v);
}

static bool writable_by_device(otoha_view v, const std::shared_ptr<otoha_device_impl>& dv) {
  const auto at = v->copies.find(dv);
  if(at == v->copies.end() || at->second.buf == nullptr)
    return true;
  D3D11_BUFFER_DESC bd{};
  at->second.buf->GetDesc(&bd);
  return bd.Usage == D3D11_USAGE_DEFAULT;
}

static bool ranges_inside(const otoha_copy_run* runs, size_t count, size_t otoha_copy_run::* at, size_t bytes) {
  return std::all_of(runs, runs + count, [&](const otoha_copy_run& r) { return r.*at <= bytes && r.bytes <= bytes - r.*at; });
}

void otoha_view_release(otoha_view v) noexcept {
  if(v != nullptr)
    release_view(v, false);
}
void otoha_view_release_array(otoha_view v) noexcept {
  if(v != nullptr)
    release_view(v, true);
}

int otoha_view_host_access(otoha_view v, const otoha_copy_run* runs, size_t count, otoha_host_flag flags, otoha_view_state* state, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(runs && ! ranges_inside(runs, count, &otoha_copy_run::dst, v->bytes)) {
      set_error(err, E_INVALIDARG, "a view lies outside its data source");
      return 1;
    }
    const range_set part = part_of(v, runs, count);
    const bool write = (flags & otoha_host_flag::write) != otoha_host_flag::none;
    const bool sync = (flags & otoha_host_flag::sync) != otoha_host_flag::none;
    for(;;) {
      // A write first puts the data in the array's own buffer (fill_home).
      locked_step step(at_home(v) || (write && home_buffer(v)) ? home_device(v) : nullptr, {v});
      if(at_home(v) && step.device() != home_device(v))
        continue; // the application took the buffer meanwhile
      if((flags & otoha_host_flag::array) != otoha_host_flag::none && v->has_exported) {
        set_error(
            err,
            E_FAIL,
            "the array's buffer is the application's (get_buffer, make_array): the host reads it with copy, or "
            "through an array_view");
        return 1;
      }
      if(FAILED(see_application(v, err)))
        return 1;
      settle(v, part);
      if(v->in_place && FAILED(map_in_place(v, err)))
        return 1;
      if(! v->host_valid.covers(part)) {
        step.release();
        if(FAILED(host_current(v, part, err)))
          return 1;
        continue;
      }
      if(sync && v->has_exported) {
        const range_set elsewhere = range_set::whole(v->bytes) - valid_on(v, home_device(v)) - v->host_valid - nowhere(v);
        if(! elsewhere.empty()) {
          step.release();
          if(FAILED(host_current(v, elsewhere, err)))
            return 1;
          continue;
        }
        if(FAILED(put_host_in_buffer(v, part, err)))
          return 1;
      }
      if(write) {
        fill_home(v, part);
        written(v, nullptr, part);
      }
      if(sync)
        unmap_exported(v);
      if(! part.empty())
        v->last_access = {.begin = part.ranges().front().begin, .end = part.ranges().back().end};
      update_ready(v);
      if(state)
        *state = state_of(v, part);
      step.release(true);
      return 0;
    }
  });
}

int otoha_view_commit(otoha_view v, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(FAILED(commit(v, range_set(), err)))
      return 1;
    if(at_home(v)) {
      const locked_step step(home_device(v), {v});
      unmap_exported(v);
    }
    return 0;
  });
}

// The storage of an array_view without a data source that is used on av uses the default cpu access
// type of av's accelerator from then on.
void note_cpu_access(otoha_view v, const otoha_av_impl* av) {
  if(av->device->dev != nullptr && v->owned && v->home == nullptr) {
    const std::scoped_lock lock(g_accels_mutex);
    av->accel->cpu_access_used = true;
  }
}

// Caller holds no mutex.
HRESULT sync_device(otoha_view v, const std::shared_ptr<otoha_device_impl>& device, const range_set& part, bool write, otoha_error* err) {
  otoha_device_impl* home = home_device(v);
  // Nothing is written yet: where the application holds the buffer, it keeps the data (a kernel
  // that writes the copy on device writes it back, otoha_launch).
  const bool writes = write && ! (v->has_exported && device.get() != home);
  if(writes && device.get() != home)
    fill_home_steps(v, part);
  for(;;) {
    if(at_home(v) && device.get() != home) {
      const locked_step step(home, {v});
      if(FAILED(see_application(v, err)))
        return E_FAIL;
    }
    locked_step step(device, {v});
    if(at_home(v) && device.get() == home && FAILED(see_application(v, err)))
      return E_FAIL;
    const range_set need = part - valid_on(v, device.get()) - nowhere(v);
    if(! v->host_valid.covers(need) || (v->in_place && device.get() != home && ! need.empty() && ! v->mapped)) {
      step.release();
      const HRESULT hr = host_current(v, need, err);
      if(FAILED(hr))
        return hr;
      continue;
    }
    const HRESULT hr = push(v, device, part, err);
    if(FAILED(hr))
      return hr;
    if(writes)
      written(v, device.get(), part);
    return S_OK;
  }
}

int otoha_view_synchronize(otoha_view v, const otoha_copy_run* runs, size_t count, int write, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(runs && ! ranges_inside(runs, count, &otoha_copy_run::dst, v->bytes)) {
      set_error(err, E_INVALIDARG, "a view lies outside its data source");
      return 1;
    }
    if(const std::shared_ptr<otoha_device_impl> home = home_buffer(v))
      return FAILED(sync_device(v, home, part_of(v, runs, count), write != 0, err)) ? 1 : 0;
    return otoha_view_host_access(v, runs, count, otoha_host_flag::sync | (write ? otoha_host_flag::write : otoha_host_flag::none), nullptr, err);
  });
}

int otoha_view_sync_to(otoha_view v, otoha_av av, const otoha_copy_run* runs, size_t count, int write, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! av->device->dev)
      return otoha_view_host_access(v, runs, count, otoha_host_flag::sync | (write ? otoha_host_flag::write : otoha_host_flag::none), nullptr, err);
    if(runs && ! ranges_inside(runs, count, &otoha_copy_run::dst, v->bytes)) {
      set_error(err, E_INVALIDARG, "a view lies outside its data source");
      return 1;
    }
    note_cpu_access(v, av);
    return FAILED(sync_device(v, av->device, part_of(v, runs, count), write != 0, err)) ? 1 : 0;
  });
}

int otoha_view_refresh(otoha_view v, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(runs && ! ranges_inside(runs, count, &otoha_copy_run::dst, v->bytes)) {
      set_error(err, E_INVALIDARG, "refresh: a range lies outside the data source");
      return 1;
    }
    const range_set part = part_of(v, runs, count);
    if(v->owned && ! v->home) // an array_view without a data source: its copies are all there is
      return 0;
    const locked_step step(at_home(v) || home_buffer(v) ? home_device(v) : nullptr, {v});
    if(FAILED(see_application(v, err)))
      return 1;
    if(const std::shared_ptr<otoha_device_impl> home = home_buffer(v)) {
      if(v->has_exported)
        drop_caches(v, part);
      const range_set back = (part - valid_on(v, home.get())) & v->home_filled;
      if(! back.empty())
        written(v, home.get(), back);
      return 0;
    }
    if(v->in_place) {
      if(FAILED(map_in_place(v, err)))
        return 1;
      if(v->has_exported)
        drop_caches(v, part);
    }
    written(v, nullptr, part);
    return 0;
  });
}

void otoha_view_set_av(otoha_view v, otoha_av av) noexcept {
  const std::scoped_lock lock(v->mutex);
  otoha_av_retain(av);
  otoha_av_release(v->home);
  v->home = av;
  v->array = true;
  v->host_home = home_buffer(v) ? 0 : 1;
  update_ready(v);
}

otoha_av otoha_view_get_av(otoha_view v) noexcept {
  const std::scoped_lock lock(v->mutex);
  otoha_av_retain(v->home);
  return v->home;
}

void* otoha_view_get_buffer(otoha_view v, otoha_error* err) noexcept {
  return guarded(err, static_cast<void*>(nullptr), [&]() -> void* {
    const otoha_av_impl* av = v->home;
    if(! av) {
      set_error(err, E_INVALIDARG, "get_buffer: not an array");
      return nullptr;
    }
    const range_set all = range_set::whole(v->bytes);
    for(;;) {
      if(FAILED(sync_device(v, av->device, all, false, err)))
        return nullptr;
      const locked_step step(av->device, {v});
      if(FAILED(see_application(v, err)))
        return nullptr;
      if(! valid_on(v, av->device.get()).covers(all - nowhere(v)))
        continue; // another thread wrote it elsewhere meanwhile
      // The application may write the buffer through Direct3D from now on.
      written(v, av->device.get(), all);
      mark_exported(v, av->device);
      Microsoft::WRL::ComPtr<ID3D11Buffer> buf = v->copies[av->device].buf;
      return static_cast<IUnknown*>(buf.Detach());
    }
  });
}

int otoha_view_write(otoha_view v, const void* from, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! ranges_inside(runs, count, &otoha_copy_run::dst, v->bytes)) {
      set_error(err, E_INVALIDARG, "copy: a range lies outside its data source");
      return 1;
    }
    const range_set part = range_set::of(runs, count, &otoha_copy_run::dst);
    for(;;) {
      std::shared_ptr<otoha_device_impl> at = home_buffer(v);
      if(! at && ! v->home) {
        // The array_view of host memory that a kernel wrote last loses coherence with it in a copy
        // anyway: written where the part is current, without reading back the rest.
        const std::scoped_lock lock(v->mutex);
        if(! v->host_valid.covers(part) && ! part.is_whole(v->bytes))
          for(const auto& [dv, c] : v->copies)
            if(c.valid.covers(part))
              at = dv;
      }
      if(at) {
        if(at_home(v) && at.get() != home_device(v)) {
          const locked_step step(home_device(v), {v});
          if(FAILED(see_application(v, err)))
            return 1;
        }
        const locked_step step(at, {v});
        if(FAILED(see_application(v, err)))
          return 1;
        return FAILED(write_device(v, at, from, runs, count, err)) ? 1 : 0;
      }
      const locked_step step(at_home(v) ? home_device(v) : nullptr, {v});
      if(at_home(v) && step.device() != home_device(v))
        continue;
      if(FAILED(see_application(v, err)))
        return 1;
      if(v->in_place && FAILED(map_in_place(v, err)))
        return 1;
      for(size_t i = 0; i < count; ++i)
        std::memmove(static_cast<unsigned char*>(v->host) + runs[i].dst, static_cast<const unsigned char*>(from) + runs[i].src, runs[i].bytes);
      written(v, nullptr, part);
      unmap_exported(v);
      return 0;
    }
  });
}

int otoha_view_read(otoha_view v, void* to, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! ranges_inside(runs, count, &otoha_copy_run::src, v->bytes)) {
      set_error(err, E_INVALIDARG, "copy: a range lies outside its data source");
      return 1;
    }
    const range_set part = range_set::of(runs, count, &otoha_copy_run::src);
    for(;;) {
      locked_step step(at_home(v) ? home_device(v) : nullptr, {v});
      if(at_home(v) && step.device() != home_device(v))
        continue;
      if(FAILED(see_application(v, err)))
        return 1;
      settle(v, part);
      // The application may write its buffer at any time: each copy reads it. Otherwise the second
      // read of what was written last makes the host copy current, which serves the following ones.
      std::shared_ptr<otoha_device_impl> from;
      if(! v->in_place) {
        const std::shared_ptr<otoha_device_impl> home = home_buffer(v);
        if(home && v->has_exported && valid_on(v, home.get()).covers(part))
          from = home;
        else if(! v->host_valid.covers(part) && ! v->read_directly)
          for(const auto& [dv, c] : v->copies)
            if(c.valid.covers(part) && (! from || dv == home))
              from = dv;
      }
      if(from) {
        const bool application = v->has_exported && from == home_buffer(v);
        if(! application)
          v->read_directly = true;
        if(from.get() != step.device()) {
          step.release();
          const locked_step there(from, {v});
          if(! valid_on(v, from.get()).covers(part))
            continue;
          return FAILED(read_copy(from.get(), v->copies[from], runs, count, to, err)) ? 1 : 0;
        }
        return FAILED(read_copy(from.get(), v->copies[from], runs, count, to, err)) ? 1 : 0;
      }
      if(v->in_place && FAILED(map_in_place(v, err)))
        return 1;
      if(! v->host_valid.covers(part)) {
        step.release();
        if(FAILED(host_current(v, part, err)))
          return 1;
        continue;
      }
      for(size_t i = 0; i < count; ++i)
        std::memmove(static_cast<unsigned char*>(to) + runs[i].dst, static_cast<const unsigned char*>(v->host) + runs[i].src, runs[i].bytes);
      unmap_exported(v);
      return 0;
    }
  });
}

int otoha_view_copy(otoha_view src, otoha_view dst, const otoha_copy_run* runs, size_t count, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! ranges_inside(runs, count, &otoha_copy_run::src, src->bytes) || ! ranges_inside(runs, count, &otoha_copy_run::dst, dst->bytes)) {
      set_error(err, E_INVALIDARG, "copy: a range lies outside its data source");
      return 1;
    }
    const range_set in = range_set::of(runs, count, &otoha_copy_run::src);
    const range_set out = range_set::of(runs, count, &otoha_copy_run::dst);
    const span s = span_of(runs, count, &otoha_copy_run::dst);
    const bool whole = src != dst && s.whole(dst->bytes);
    for(;;) {
      std::shared_ptr<otoha_device_impl> from;
      std::shared_ptr<otoha_device_impl> at;
      {
        const locked_step plan(nullptr, {src, dst});
        // Where the data goes: into the array, where it lives. Into an array_view of host memory, or
        // without a data source, where that is current or the source is (such a view may lose coherence
        // with its data source in a copy).
        const bool array = dst->home != nullptr;
        at = home_buffer(dst);
        // A buffer the application may have written is read itself.
        const auto covering = [](otoha_view v, const range_set& part) {
          std::shared_ptr<otoha_device_impl> found;
          for(const auto& [dv, c] : v->copies)
            if(c.valid.covers(part) && (! found || dv == home_buffer(v)))
              found = dv;
          return found;
        };
        if(src->has_exported && ! src->in_place && valid_on(src, home_device(src)).covers(in))
          from = src->home->device;
        else if(at && valid_on(src, at.get()).covers(in) && ! (src->in_place && src->mapped))
          from = at;
        else if(! src->host_valid.covers(in))
          from = covering(src, in);
        if(src->in_place && from == src->home->device && src->mapped)
          from = nullptr;
        if(dst->in_place && from == dst->home->device)
          at = from;
        if(! array && dst->bytes <= max_buffer_bytes) {
          at = from;
          if(! at && ! whole && ! dst->host_valid.covers(out))
            at = covering(dst, out);
        }
      }

      if(from && from == at) {
        const locked_step step(at, {src, dst});
        if(FAILED(see_application(src, err)) || FAILED(see_application(dst, err)))
          return 1;
        if(! valid_on(src, at.get()).covers(in))
          continue;
        if(writable_by_device(dst, at)) {
          if(FAILED(check_device(dst, at.get(), err)))
            return 1;
          if(src->in_place && src->home->device == at)
            unmap_in_place(src);
          if(dst->in_place && dst->home->device == at)
            unmap_in_place(dst);
          otoha_view_impl::copy& to = dst->copies[at];
          if(! to.buf && FAILED(make_buffer(at.get(), buffer_width(dst), to, err, mappable_copy(dst, at))))
            return 1;
          ID3D11Buffer* own = src->copies[at].buf.Get();
          if(src == dst) {
            // A range may read what an earlier one wrote: all are read first.
            otoha_view_impl::copy temp;
            if(FAILED(make_buffer(at.get(), static_cast<UINT>((s.total + 3) & ~static_cast<size_t>(3)), temp, err)))
              return 1;
            for(int pass = 0; pass < 2; ++pass)
              for(size_t i = 0, packed = 0; i < count; packed += runs[i++].bytes) {
                const size_t from_at = pass == 0 ? runs[i].src : packed;
                const size_t to_at = pass == 0 ? packed : runs[i].dst;
                const D3D11_BOX box{
                    .left = static_cast<UINT>(from_at),
                    .top = 0,
                    .front = 0,
                    .right = static_cast<UINT>(from_at + runs[i].bytes),
                    .bottom = 1,
                    .back = 1,
                };
                at->ctx->CopySubresourceRegion(pass == 0 ? temp.buf.Get() : own, 0, static_cast<UINT>(to_at), 0, 0, pass == 0 ? own : temp.buf.Get(), 0, &box);
              }
            otoha_view_impl::pool_buffer(at.get(), temp);
          }
          else {
            for(size_t i = 0; i < count; ++i) {
              const D3D11_BOX box{
                  .left = static_cast<UINT>(runs[i].src),
                  .top = 0,
                  .front = 0,
                  .right = static_cast<UINT>(runs[i].src + runs[i].bytes),
                  .bottom = 1,
                  .back = 1,
              };
              at->ctx->CopySubresourceRegion(to.buf.Get(), 0, static_cast<UINT>(runs[i].dst), 0, 0, own, 0, &box);
            }
          }
          if(at->immediate_views)
            at->ctx->Flush();
          written(dst, at.get(), out);
          return 0;
        }
      }

      std::vector<unsigned char> packed(s.total);
      std::vector<otoha_copy_run> into(runs, runs + count);
      std::vector<otoha_copy_run> outof(runs, runs + count);
      for(size_t i = 0, n = 0; i < count; n += runs[i++].bytes)
        into[i].dst = outof[i].src = n;
      if(from) {
        const locked_step step(from, {src});
        if(FAILED(see_application(src, err)))
          return 1;
        if(! valid_on(src, from.get()).covers(in))
          continue;
        if(FAILED(read_copy(from.get(), src->copies[from], into.data(), count, packed.data(), err)))
          return 1;
      }
      else {
        if(FAILED(host_current(src, in, err)))
          return 1;
        const locked_step step(at_home(src) ? home_device(src) : nullptr, {src});
        if(FAILED(see_application(src, err)))
          return 1;
        settle(src, in);
        if(src->in_place && FAILED(map_in_place(src, err)))
          return 1;
        if(! src->host_valid.covers(in))
          continue;
        for(const otoha_copy_run& r : into)
          std::memcpy(packed.data() + r.dst, static_cast<const unsigned char*>(src->host) + r.src, r.bytes);
      }
      if(at) {
        const locked_step step(at, {dst});
        if(FAILED(see_application(dst, err)))
          return 1;
        return FAILED(write_device(dst, at, packed.data(), outof.data(), count, err)) ? 1 : 0;
      }
      const locked_step step(at_home(dst) ? home_device(dst) : nullptr, {dst});
      if(FAILED(see_application(dst, err)))
        return 1;
      if(dst->in_place && FAILED(map_in_place(dst, err)))
        return 1;
      for(const otoha_copy_run& r : outof)
        std::memcpy(static_cast<unsigned char*>(dst->host) + r.dst, packed.data() + r.src, r.bytes);
      written(dst, nullptr, out);
      unmap_exported(dst);
      return 0;
    }
  });
}

int otoha_view_from_buffer(otoha_av av, void* iunknown, size_t bytes, void** host, otoha_view* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buf;
    HRESULT hr = iunknown ? static_cast<IUnknown*>(iunknown)->QueryInterface(IID_PPV_ARGS(&buf)) : E_POINTER;
    if(FAILED(hr)) {
      set_error(err, hr, "make_array: not an ID3D11Buffer");
      return 1;
    }
    Microsoft::WRL::ComPtr<ID3D11Device> dev;
    buf->GetDevice(&dev);
    if(dev.Get() != av->device->dev.Get()) {
      set_error(err, E_INVALIDARG, "make_array: the buffer belongs to another device");
      return 1;
    }
    D3D11_BUFFER_DESC bd{};
    buf->GetDesc(&bd);
    if(bd.Usage == D3D11_USAGE_STAGING || ! (bd.BindFlags & flags_of(D3D11_BIND_UNORDERED_ACCESS, D3D11_BIND_SHADER_RESOURCE)) ||
       ! (bd.MiscFlags & flags_of(D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS))) {
      set_error(
          err,
          E_INVALIDARG,
          "make_array: the buffer needs D3D11_BIND_SHADER_RESOURCE or D3D11_BIND_UNORDERED_ACCESS and "
          "D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS, and must not be a staging one");
      return 1;
    }
    if(bd.ByteWidth < bytes) {
      set_error(err, E_INVALIDARG, "make_array: the buffer is smaller than the extent");
      return 1;
    }
    const CD3D11_UNORDERED_ACCESS_VIEW_DESC ud(buf.Get(), DXGI_FORMAT_R32_TYPELESS, 0, bd.ByteWidth / 4, D3D11_BUFFER_UAV_FLAG_RAW);
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> uav;
    hr = bd.BindFlags & flags_of(D3D11_BIND_UNORDERED_ACCESS) ? av->device->dev->CreateUnorderedAccessView(buf.Get(), &ud, &uav) : S_OK;
    if(FAILED(hr)) {
      set_error(err, hr, "make_array: CreateUnorderedAccessView failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, av->device->dev.Get());
      return 1;
    }
    otoha_view v = otoha_view_create_owned(bytes, host, err);
    if(! v)
      return 1;
    otoha_av_retain(av);
    v->home = av;
    v->array = true;
    v->host_home = 0;
    const std::scoped_lock lock(v->mutex);
    otoha_view_impl::copy& c = v->copies[av->device];
    c.buf = std::move(buf);
    c.uav = std::move(uav);
    c.valid = range_set::whole(bytes);
    v->home_filled = range_set::whole(bytes);
    v->host_valid.clear();
    mark_exported(v, av->device);
    update_ready(v);
    *out = v;
    return 0;
  });
}

void otoha_view_discard(otoha_view v, const otoha_copy_run* runs, size_t count) noexcept {
  if(runs != nullptr && ! ranges_inside(runs, count, &otoha_copy_run::dst, v->bytes))
    return;
  try {
    const range_set part = part_of(v, runs, count);
    const locked_step step(nullptr, {v});
    // The one copy of an array the CPU accesses in place stays.
    const otoha_device_impl* one = v->in_place ? v->home->device.get() : nullptr;
    if(! v->in_place)
      v->host_valid.remove(part);
    for(auto& [dv, c] : v->copies)
      if(dv.get() != one)
        c.valid.remove(part);
  }
  // NOLINTNEXTLINE(bugprone-empty-catch): nothing is discarded
  catch(const std::bad_alloc&) {
  }
}

void otoha_bind_buffer(void* ctx, otoha_view v, const otoha_copy_run* runs, size_t count, otoha_bind_kind kind) noexcept {
  otoha_bind_ctx_impl::bind b;
  b.view = v;
  b.array = kind == otoha_bind_kind::array;
  auto* binds = static_cast<otoha_bind_ctx_impl*>(ctx);
  try {
    if(v != nullptr)
      b.part = part_of(v, runs, count);
  }
  catch(const std::bad_alloc&) {
    binds->out_of_memory = true;
    return;
  }
  binds->add(b);
}

void otoha_bind_sampler(void* ctx, const otoha_sampler_desc* desc) noexcept {
  otoha_bind_ctx_impl::bind b;
  b.sampler = true;
  b.desc = *desc;
  static_cast<otoha_bind_ctx_impl*>(ctx)->add(b);
}

void otoha_bind_texture(void* ctx, otoha_texture t, unsigned most_detailed_mip, unsigned mip_levels) noexcept {
  otoha_bind_ctx_impl::bind b;
  b.tex = t;
  b.mip = most_detailed_mip;
  b.levels = mip_levels;
  static_cast<otoha_bind_ctx_impl*>(ctx)->add(b);
}

int otoha_av_from_device(void* iunknown, int immediate, otoha_av* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! iunknown) {
      set_error(err, E_INVALIDARG, "create_accelerator_view: NULL device");
      return 1;
    }
    Microsoft::WRL::ComPtr<ID3D11Device> dev;
    const HRESULT hr = static_cast<IUnknown*>(iunknown)->QueryInterface(IID_PPV_ARGS(&dev));
    if(FAILED(hr)) {
      set_error(err, hr, "create_accelerator_view: not an ID3D11Device");
      return 1;
    }
    if(dev->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_0) {
      set_error(err, E_INVALIDARG, "create_accelerator_view: feature level 11_0 or higher is required");
      return 1;
    }
    if(dev->GetCreationFlags() & flags_of(D3D11_CREATE_DEVICE_SINGLETHREADED)) {
      set_error(err, E_INVALIDARG, "create_accelerator_view: devices created with D3D11_CREATE_DEVICE_SINGLETHREADED are not supported");
      return 1;
    }
    otoha_accel_impl* accel = accel_of_device(dev.Get());
    if(! accel) {
      set_error(err, E_INVALIDARG, "create_accelerator_view: the adapter of the device cannot be found");
      return 1;
    }
    *out = std::make_unique<otoha_av_impl>(device_of(dev.Get(), accel), accel, immediate != 0).release();
    return 0;
  });
}

void otoha_av_retain(otoha_av av) noexcept {
  if(av != nullptr)
    ++av->refs;
}

void otoha_av_release(otoha_av av) noexcept {
  if(av != nullptr && --av->refs == 0)
    delete av; // NOLINT(cppcoreguidelines-owning-memory): the last reference
}

void* otoha_av_get_device(otoha_av av) noexcept {
  if(av->device->dev == nullptr)
    return nullptr;
  av->device->dev->AddRef();
  return static_cast<IUnknown*>(av->device->dev.Get());
}

otoha_cap otoha_av_caps(otoha_av av) noexcept {
  return device_caps(av);
}

void otoha_av_lock(otoha_av av) noexcept {
  av->device->mutex.lock();
  commit_exported(av->device.get(), true);
}
int otoha_av_try_lock(otoha_av av) noexcept {
  otoha_device_impl* dv = av->device.get();
  if(! dv->mutex.try_lock())
    return 0;
  if(! commit_exported(dv, false)) {
    dv->mutex.unlock();
    return 0;
  }
  return 1;
}
void otoha_av_unlock(otoha_av av) noexcept {
  std::atomic_ref<std::uint64_t>(av->device->d3d_epoch).fetch_add(1, std::memory_order_release);
  av->device->mutex.unlock();
}

int otoha_texture_create(
    otoha_av av,
    unsigned dim,
    const unsigned extent[3],
    unsigned format,
    unsigned resource_format,
    unsigned mip_levels,
    const void* init,
    otoha_texture* out,
    otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! av->device->dev) {
      set_error(err, E_NOTIMPL, "textures cannot be created on the cpu accelerator");
      return 1;
    }
    const std::scoped_lock lock(av->device->mutex);
    const auto f = static_cast<DXGI_FORMAT>(format);
    UINT support = 0;
    av->device->dev->CheckFormatSupport(f, &support);
    UINT bind = D3D11_BIND_SHADER_RESOURCE;
    if(support & flags_of(D3D11_FORMAT_SUPPORT_TYPED_UNORDERED_ACCESS_VIEW))
      bind |= flags_of(D3D11_BIND_UNORDERED_ACCESS);
    if(dim != 3 && (support & flags_of(D3D11_FORMAT_SUPPORT_RENDER_TARGET)))
      bind |= flags_of(D3D11_BIND_RENDER_TARGET);
    auto t = std::make_unique<otoha_texture_impl>();
    t->av = av;
    otoha_av_retain(av);
    t->dim = dim;
    for(int i = 0; i < 3; ++i)
      t->extent[i] = extent[i];
    t->view_format = f;
    // TYPELESS, as MSVC makes them: the application can view what get_texture gives it in any
    // format of the group (an SRGB one). It has to name the format: a view without a description
    // would take the resource's.
    const DXGI_FORMAT group = resource_format ? static_cast<DXGI_FORMAT>(resource_format) : copy_group(f);
    HRESULT hr = S_OK;
    if(dim == 1) {
      D3D11_TEXTURE1D_DESC d{
          .Width = extent[0],
          .MipLevels = mip_levels,
          .ArraySize = 1,
          .Format = group,
          .Usage = D3D11_USAGE_DEFAULT,
          .BindFlags = bind,
          .CPUAccessFlags = 0,
          .MiscFlags = 0,
      };
      Microsoft::WRL::ComPtr<ID3D11Texture1D> r;
      hr = av->device->dev->CreateTexture1D(&d, nullptr, &r);
      if(SUCCEEDED(hr)) {
        r->GetDesc(&d);
        t->mips = d.MipLevels;
        t->res = r;
      }
    }
    else if(dim == 2) {
      D3D11_TEXTURE2D_DESC d{
          .Width = extent[0],
          .Height = extent[1],
          .MipLevels = mip_levels,
          .ArraySize = 1,
          .Format = group,
          .SampleDesc = {.Count = 1, .Quality = 0},
          .Usage = D3D11_USAGE_DEFAULT,
          .BindFlags = bind,
          .CPUAccessFlags = 0,
          .MiscFlags = 0,
      };
      Microsoft::WRL::ComPtr<ID3D11Texture2D> r;
      hr = av->device->dev->CreateTexture2D(&d, nullptr, &r);
      if(SUCCEEDED(hr)) {
        r->GetDesc(&d);
        t->mips = d.MipLevels;
        t->res = r;
      }
    }
    else {
      D3D11_TEXTURE3D_DESC d{
          .Width = extent[0],
          .Height = extent[1],
          .Depth = extent[2],
          .MipLevels = mip_levels,
          .Format = group,
          .Usage = D3D11_USAGE_DEFAULT,
          .BindFlags = bind,
          .CPUAccessFlags = 0,
          .MiscFlags = 0,
      };
      Microsoft::WRL::ComPtr<ID3D11Texture3D> r;
      hr = av->device->dev->CreateTexture3D(&d, nullptr, &r);
      if(SUCCEEDED(hr)) {
        r->GetDesc(&d);
        t->mips = d.MipLevels;
        t->res = r;
      }
    }
    if(FAILED(hr)) {
      set_error(err, hr, "creating the texture failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, av->device->dev.Get());
      return 1;
    }
    if(init) {
      const packed_size p = format_layout(f).packed(extent);
      av->device->ctx->UpdateSubresource(t->res.Get(), 0, nullptr, init, static_cast<UINT>(p.row), static_cast<UINT>(p.row * p.rows));
    }
    *out = t.release();
    return 0;
  });
}

int otoha_texture_from_d3d(
    otoha_av av,
    void* iunknown,
    unsigned view_format,
    otoha_element element,
    otoha_texture* out,
    unsigned* dim,
    unsigned extent[3],
    unsigned* mip_levels,
    unsigned* texel_size,
    otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! iunknown) {
      set_error(err, E_INVALIDARG, "make_texture: NULL texture");
      return 1;
    }
    auto* unk = static_cast<IUnknown*>(iunknown);
    auto t = std::make_unique<otoha_texture_impl>();
    t->av = av;
    otoha_av_retain(av);
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    UINT cpu_access = 0;
    Microsoft::WRL::ComPtr<ID3D11Texture1D> t1;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> t2;
    Microsoft::WRL::ComPtr<ID3D11Texture3D> t3;
    if(SUCCEEDED(unk->QueryInterface(IID_PPV_ARGS(&t1)))) {
      D3D11_TEXTURE1D_DESC d;
      t1->GetDesc(&d);
      if(d.ArraySize != 1) {
        set_error(err, E_INVALIDARG, "make_texture: texture arrays and multisampled textures are not supported");
        return 1;
      }
      t->dim = 1;
      t->extent[0] = d.Width;
      t->mips = d.MipLevels;
      t->usage = d.Usage;
      cpu_access = d.CPUAccessFlags;
      format = d.Format;
      t->res = t1;
    }
    else if(SUCCEEDED(unk->QueryInterface(IID_PPV_ARGS(&t2)))) {
      D3D11_TEXTURE2D_DESC d;
      t2->GetDesc(&d);
      if(d.ArraySize != 1 || d.SampleDesc.Count != 1) {
        set_error(err, E_INVALIDARG, "make_texture: texture arrays and multisampled textures are not supported");
        return 1;
      }
      t->dim = 2;
      t->extent[0] = d.Width;
      t->extent[1] = d.Height;
      t->mips = d.MipLevels;
      t->usage = d.Usage;
      cpu_access = d.CPUAccessFlags;
      format = d.Format;
      t->res = t2;
    }
    else if(SUCCEEDED(unk->QueryInterface(IID_PPV_ARGS(&t3)))) {
      D3D11_TEXTURE3D_DESC d;
      t3->GetDesc(&d);
      t->dim = 3;
      t->extent[0] = d.Width;
      t->extent[1] = d.Height;
      t->extent[2] = d.Depth;
      t->mips = d.MipLevels;
      t->usage = d.Usage;
      cpu_access = d.CPUAccessFlags;
      format = d.Format;
      t->res = t3;
    }
    else {
      set_error(err, E_INVALIDARG, "make_texture: not an ID3D11Texture1D/2D/3D");
      return 1;
    }
    Microsoft::WRL::ComPtr<ID3D11Device> owner;
    t->res->GetDevice(&owner);
    if(owner.Get() != av->device->dev.Get()) {
      set_error(err, E_INVALIDARG, "make_texture: the texture belongs to a different device than the accelerator_view");
      return 1;
    }
    t->view_format = view_format ? static_cast<DXGI_FORMAT>(view_format) : format;
    if(! view_format) {
      // MSVC's C++ AMP views a TYPELESS texture in the format of its group whose components are
      // of the element type (the specification names the texture's own format only).
      DXGI_FORMAT typed = DXGI_FORMAT_UNKNOWN;
      if(typeless_view_format(format, element, &typed)) {
        if(typed == DXGI_FORMAT_UNKNOWN) {
          set_error(err, E_INVALIDARG, "make_texture: the TYPELESS format %u of the texture has no format of the element type", static_cast<unsigned>(format));
          return 1;
        }
        t->view_format = typed;
      }
    }
    // The size of a texel is that of the view format: it has to be the texture's.
    if(copy_group(t->view_format) != copy_group(format)) {
      set_error(
          err,
          E_INVALIDARG,
          "make_texture: view format %u is not of the format family of the texture (DXGI format %u)",
          static_cast<unsigned>(t->view_format),
          static_cast<unsigned>(format));
      return 1;
    }
    const block_layout layout = format_layout(t->view_format);
    if(! layout.bytes) {
      set_error(err, E_INVALIDARG, "make_texture: unsupported view format %u", static_cast<unsigned>(t->view_format));
      return 1;
    }
    t->staging = t->usage == D3D11_USAGE_STAGING && t->mips == 1 && layout.host_copies() && cpu_access == flags_of(D3D11_CPU_ACCESS_READ, D3D11_CPU_ACCESS_WRITE);
    *dim = t->dim;
    for(int i = 0; i < 3; ++i)
      extent[i] = t->extent[i];
    *mip_levels = t->mips;
    *texel_size = layout.texel();
    *out = t.release();
    return 0;
  });
}

int otoha_texture_create_staging(otoha_av av, unsigned dim, const unsigned extent[3], unsigned format, const void* init, otoha_texture* out, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! av->device->dev) {
      set_error(err, E_NOTIMPL, "textures cannot be created on the cpu accelerator");
      return 1;
    }
    const std::scoped_lock lock(av->device->mutex);
    auto t = std::make_unique<otoha_texture_impl>();
    t->av = av;
    otoha_av_retain(av);
    t->staging = true;
    t->dim = dim;
    for(int i = 0; i < 3; ++i)
      t->extent[i] = extent[i];
    t->view_format = static_cast<DXGI_FORMAT>(format);
    const DXGI_FORMAT group = copy_group(t->view_format);
    const packed_size p = format_layout(t->view_format).packed(extent);
    const D3D11_SUBRESOURCE_DATA sd{.pSysMem = init, .SysMemPitch = static_cast<UINT>(p.row), .SysMemSlicePitch = static_cast<UINT>(p.row * p.rows)};
    const D3D11_SUBRESOURCE_DATA* initial = init ? &sd : nullptr;
    const UINT access = flags_of(D3D11_CPU_ACCESS_READ, D3D11_CPU_ACCESS_WRITE);
    HRESULT hr = S_OK;
    if(dim == 1) {
      const D3D11_TEXTURE1D_DESC d{
          .Width = extent[0],
          .MipLevels = 1,
          .ArraySize = 1,
          .Format = group,
          .Usage = D3D11_USAGE_STAGING,
          .BindFlags = 0,
          .CPUAccessFlags = access,
          .MiscFlags = 0,
      };
      Microsoft::WRL::ComPtr<ID3D11Texture1D> r;
      hr = av->device->dev->CreateTexture1D(&d, initial, &r);
      t->res = r;
    }
    else if(dim == 2) {
      const D3D11_TEXTURE2D_DESC d{
          .Width = extent[0],
          .Height = extent[1],
          .MipLevels = 1,
          .ArraySize = 1,
          .Format = group,
          .SampleDesc = {.Count = 1, .Quality = 0},
          .Usage = D3D11_USAGE_STAGING,
          .BindFlags = 0,
          .CPUAccessFlags = access,
          .MiscFlags = 0,
      };
      Microsoft::WRL::ComPtr<ID3D11Texture2D> r;
      hr = av->device->dev->CreateTexture2D(&d, initial, &r);
      t->res = r;
    }
    else {
      const D3D11_TEXTURE3D_DESC d{
          .Width = extent[0],
          .Height = extent[1],
          .Depth = extent[2],
          .MipLevels = 1,
          .Format = group,
          .Usage = D3D11_USAGE_STAGING,
          .BindFlags = 0,
          .CPUAccessFlags = access,
          .MiscFlags = 0,
      };
      Microsoft::WRL::ComPtr<ID3D11Texture3D> r;
      hr = av->device->dev->CreateTexture3D(&d, initial, &r);
      t->res = r;
    }
    if(FAILED(hr)) {
      set_error(err, hr, "creating a staging texture failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, av->device->dev.Get());
    }
    if(FAILED(hr) || ! map_staging(t.get(), err)) {
      return 1;
    }
    *out = t.release();
    return 0;
  });
}

int otoha_texture_is_staging(otoha_texture t) noexcept {
  return static_cast<int>(t->staging);
}

void* otoha_texture_data(otoha_texture t) noexcept {
  if(! t->staging)
    return nullptr;
  const std::scoped_lock lock(t->av->device->mutex);
  return map_staging(t, nullptr);
}

void otoha_texture_pitch(otoha_texture t, unsigned* row, unsigned* depth) noexcept {
  *row = *depth = 0;
  if(! t->staging)
    return;
  const std::scoped_lock lock(t->av->device->mutex);
  if(map_staging(t, nullptr) != nullptr) {
    *row = t->row_pitch;
    *depth = t->depth_pitch;
  }
}

void otoha_texture_retain(otoha_texture t) noexcept {
  if(t != nullptr)
    ++t->refs;
}

void otoha_texture_release(otoha_texture t) noexcept {
  if(t == nullptr || --t->refs != 0)
    return;
  {
    const std::scoped_lock lock(t->av->device->mutex);
    unmap_staging(t);
    t->srvs.clear();
    t->uavs.clear();
    t->res.Reset();
  }
  // The accelerator_view may go away with it.
  delete t; // NOLINT(cppcoreguidelines-owning-memory): the last reference
}

void* otoha_texture_get_d3d(otoha_texture t) noexcept {
  if(t->res == nullptr)
    return nullptr;
  if(t->staging) {
    const std::scoped_lock lock(t->av->device->mutex);
    unmap_staging(t);
  }
  t->res->AddRef();
  return static_cast<IUnknown*>(t->res.Get());
}

// NOLINTBEGIN(*-avoid-c-arrays): as the functions of the interface have them
static bool check_region(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], otoha_error* err) {
  if(mip >= t->mips) {
    set_error(err, E_INVALIDARG, "texture copy: mip level %u out of range (%u levels)", mip, t->mips);
    return false;
  }
  for(int d = 0; d < 3; ++d) {
    const unsigned size = std::max(1u, t->extent[d] >> mip);
    if(ext[d] == 0 || offset[d] > size || ext[d] > size - offset[d]) {
      set_error(err, E_INVALIDARG, "texture copy: region out of range");
      return false;
    }
  }
  return true;
}

static bool check_host_copy(otoha_texture t, otoha_error* err) {
  if(format_layout(t->view_format).host_copies())
    return true;
  set_error(err, E_NOTIMPL, "texture copy: texels of DXGI format %u are not copied to or from host memory", static_cast<unsigned>(t->view_format));
  return false;
}

static bool whole_level(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3]) {
  for(int d = 0; d < 3; ++d)
    if(offset[d] != 0 || ext[d] != std::max(1u, t->extent[d] >> mip))
      return false;
  return true;
}

// The last blocks of a level whose sides are not whole blocks reach beyond it: such a level is
// copied whole, without a box.
static bool check_blocks(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], otoha_error* err) {
  const block_layout f = format_layout(t->view_format);
  if(whole_level(t, mip, offset, ext) || (! f.depth && ((offset[0] | ext[0]) & (f.width - 1)) == 0 && ((offset[1] | ext[1]) & (f.height - 1)) == 0))
    return true;
  set_error(
      err, E_INVALIDARG, "texture copy: texels of DXGI format %u are copied by whole %s", static_cast<unsigned>(t->view_format), f.depth ? "mip levels" : "blocks");
  return false;
}

static size_t host_box_bytes(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], otoha_error* err) {
  if(! check_host_copy(t, err) || ! check_region(t, mip, offset, ext, err) || ! check_blocks(t, mip, offset, ext, err))
    return 0;
  return format_layout(t->view_format).packed(ext).bytes();
}

static D3D11_BOX region_box(const unsigned offset[3], const unsigned ext[3]) {
  return D3D11_BOX{.left = offset[0], .top = offset[1], .front = offset[2], .right = offset[0] + ext[0], .bottom = offset[1] + ext[1], .back = offset[2] + ext[2]};
}

static bool staging_box(otoha_texture t, const unsigned offset[3], const unsigned ext[3], unsigned char* packed, bool to_packed, otoha_error* err) {
  assert(t->av->device->mutex.held());
  unsigned char* texels = map_staging(t, err);
  if(texels == nullptr)
    return false;
  const block_layout f = format_layout(t->view_format);
  const packed_size b = f.packed(ext);
  for(size_t z = 0; z < b.slices; ++z)
    for(size_t y = 0; y < b.rows; ++y) {
      unsigned char* p = packed + (((z * b.rows) + y) * b.row);
      unsigned char* q =
          texels + ((offset[2] + z) * t->depth_pitch) + (((offset[1] / f.height) + y) * t->row_pitch) + (static_cast<size_t>(offset[0] / f.width) * f.bytes);
      if(to_packed)
        std::memcpy(p, q, b.row);
      else
        std::memcpy(q, p, b.row);
    }
  return true;
}

// Mapping a DYNAMIC texture discards its texels, so those beside the box are read first; a STAGING
// one, which may lack CPU write access, takes a copy of a staging texture of the runtime.
static bool write_mapped(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], const unsigned char* packed, otoha_error* err) {
  assert(t->av->device->mutex.held());
  const auto failed = [&](HRESULT hr) {
    set_error(err, hr, "writing a Direct3D texture of the application failed (0x%08x)", static_cast<unsigned>(hr));
    add_removed_reason(err, t->av->device->dev.Get());
    return false;
  };
  ID3D11DeviceContext* ctx = t->av->device->ctx.Get();
  const block_layout f = format_layout(t->view_format);
  const auto fill = [&](const D3D11_MAPPED_SUBRESOURCE& m, const unsigned e[3], const unsigned char* from) {
    const packed_size b = f.packed(e);
    for(size_t z = 0; z < b.slices; ++z)
      for(size_t y = 0; y < b.rows; ++y)
        std::memcpy(static_cast<unsigned char*>(m.pData) + (z * m.DepthPitch) + (y * m.RowPitch), from + (((z * b.rows) + y) * b.row), b.row);
  };
  D3D11_MAPPED_SUBRESOURCE m{};
  if(t->usage == D3D11_USAGE_STAGING) {
    Microsoft::WRL::ComPtr<ID3D11Resource> staging;
    HRESULT hr = texture_staging(t, ext, staging);
    if(SUCCEEDED(hr))
      hr = ctx->Map(staging.Get(), 0, D3D11_MAP_WRITE, 0, &m);
    if(FAILED(hr))
      return failed(hr);
    fill(m, ext, packed);
    ctx->Unmap(staging.Get(), 0);
    ctx->CopySubresourceRegion(t->res.Get(), mip, offset[0], offset[1], offset[2], staging.Get(), 0, nullptr);
    return true;
  }
  std::array<unsigned, 3> size{};
  for(int d = 0; d < 3; ++d)
    size[d] = std::max(1u, t->extent[d] >> mip);
  std::vector<unsigned char> all;
  if(! std::equal(size.begin(), size.end(), ext)) {
    const std::array<unsigned, 3> origin{};
    const packed_size level = f.packed(size.data());
    const packed_size b = f.packed(ext);
    all.resize(level.bytes());
    if(otoha_texture_read_region(t, mip, origin.data(), size.data(), all.data(), all.size(), err) != 0)
      return false;
    for(size_t z = 0; z < b.slices; ++z)
      for(size_t y = 0; y < b.rows; ++y)
        std::memcpy(
            all.data() + ((((offset[2] + z) * level.rows) + (offset[1] / f.height) + y) * level.row) + (static_cast<size_t>(offset[0] / f.width) * f.bytes),
            packed + (((z * b.rows) + y) * b.row),
            b.row);
    packed = all.data();
  }
  const HRESULT hr = ctx->Map(t->res.Get(), mip, D3D11_MAP_WRITE_DISCARD, 0, &m);
  if(FAILED(hr))
    return failed(hr);
  fill(m, size.data(), packed);
  ctx->Unmap(t->res.Get(), mip);
  return true;
}

// NOLINTEND(*-avoid-c-arrays)

unsigned otoha_texture_texel_size(otoha_texture t) noexcept {
  return format_layout(t->view_format).texel();
}
unsigned otoha_texture_format(otoha_texture t) noexcept {
  return t->view_format;
}
unsigned otoha_texture_resource_format(otoha_texture t) noexcept {
  DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN;
  if(Microsoft::WRL::ComPtr<ID3D11Texture1D> t1; SUCCEEDED(t->res.As(&t1))) {
    D3D11_TEXTURE1D_DESC d;
    t1->GetDesc(&d);
    f = d.Format;
  }
  else if(Microsoft::WRL::ComPtr<ID3D11Texture2D> t2; SUCCEEDED(t->res.As(&t2))) {
    D3D11_TEXTURE2D_DESC d;
    t2->GetDesc(&d);
    f = d.Format;
  }
  else if(Microsoft::WRL::ComPtr<ID3D11Texture3D> t3; SUCCEEDED(t->res.As(&t3))) {
    D3D11_TEXTURE3D_DESC d;
    t3->GetDesc(&d);
    f = d.Format;
  }
  return f;
}
std::uint64_t otoha_texture_bytes(otoha_texture t, unsigned mip, unsigned levels) noexcept {
  const block_layout f = format_layout(t->view_format);
  std::uint64_t bytes = 0;
  for(unsigned l = mip; l < mip + levels; ++l) {
    const unsigned size[3] = {std::max(1u, t->extent[0] >> l), std::max(1u, t->extent[1] >> l), std::max(1u, t->extent[2] >> l)};
    bytes += f.packed(size).bytes();
  }
  return bytes;
}
int otoha_texture_box_bytes(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], std::uint64_t* bytes, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    *bytes = host_box_bytes(t, mip, offset, ext, err);
    return *bytes ? 0 : 1;
  });
}
int otoha_texture_check_copy(otoha_texture src, otoha_texture dst, otoha_error* err) noexcept {
  if(dst->usage == D3D11_USAGE_IMMUTABLE) {
    set_error(err, E_INVALIDARG, "texture copy: the destination is an immutable Direct3D texture");
    return 1;
  }
  if(src != nullptr && (src->dim != dst->dim || copy_group(src->view_format) != copy_group(dst->view_format))) {
    set_error(
        err,
        E_INVALIDARG,
        "texture copy: textures differ in rank or texel format (DXGI formats %u and %u)",
        static_cast<unsigned>(src->view_format),
        static_cast<unsigned>(dst->view_format));
    return 1;
  }
  return 0;
}
otoha_av otoha_texture_get_av(otoha_texture t) noexcept {
  otoha_av_retain(t->av);
  return t->av;
}
unsigned otoha_texture_mip_levels(otoha_texture t) noexcept {
  return t->mips;
}

int otoha_texture_read_region(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], void* dst, size_t size, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    const size_t need = host_box_bytes(t, mip, offset, ext, err);
    if(! need)
      return 1;
    if(size < need) {
      set_error(err, E_INVALIDARG, "texture copy: destination too small (%zu < %zu bytes)", size, need);
      return 1;
    }
    const std::scoped_lock lock(t->av->device->mutex);
    if(t->staging)
      return staging_box(t, offset, ext, static_cast<unsigned char*>(dst), true, err) ? 0 : 1;
    Microsoft::WRL::ComPtr<ID3D11Resource> staging;
    HRESULT hr = texture_staging(t, ext, staging);
    if(FAILED(hr)) {
      set_error(err, hr, "creating a staging texture failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, t->av->device->dev.Get());
      return 1;
    }
    const D3D11_BOX box = region_box(offset, ext);
    t->av->device->ctx->CopySubresourceRegion(staging.Get(), 0, 0, 0, 0, t->res.Get(), mip, whole_level(t, mip, offset, ext) ? nullptr : &box);
    D3D11_MAPPED_SUBRESOURCE m{};
    hr = t->av->device->ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &m);
    if(FAILED(hr)) {
      set_error(err, hr, "mapping a staging texture failed (0x%08x)", static_cast<unsigned>(hr));
      add_removed_reason(err, t->av->device->dev.Get());
      return 1;
    }
    auto* out = static_cast<unsigned char*>(dst);
    const packed_size b = format_layout(t->view_format).packed(ext);
    for(size_t z = 0; z < b.slices; ++z)
      for(size_t y = 0; y < b.rows; ++y)
        std::memcpy(out + (((z * b.rows) + y) * b.row), static_cast<const unsigned char*>(m.pData) + (z * m.DepthPitch) + (y * m.RowPitch), b.row);
    t->av->device->ctx->Unmap(staging.Get(), 0);
    return 0;
  });
}

int otoha_texture_write_region(otoha_texture t, unsigned mip, const unsigned offset[3], const unsigned ext[3], const void* src, size_t size, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    const size_t need = host_box_bytes(t, mip, offset, ext, err);
    if(! need || otoha_texture_check_copy(nullptr, t, err))
      return 1;
    if(size < need) {
      set_error(err, E_INVALIDARG, "texture copy: source too small (%zu < %zu bytes)", size, need);
      return 1;
    }
    const std::scoped_lock lock(t->av->device->mutex);
    if(t->staging)
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): only read there
      return staging_box(t, offset, ext, static_cast<unsigned char*>(const_cast<void*>(src)), false, err) ? 0 : 1;
    if(t->usage == D3D11_USAGE_DYNAMIC || t->usage == D3D11_USAGE_STAGING) {
      if(! write_mapped(t, mip, offset, ext, static_cast<const unsigned char*>(src), err))
        return 1;
    }
    else {
      const D3D11_BOX box = region_box(offset, ext);
      const packed_size b = format_layout(t->view_format).packed(ext);
      t->av->device->ctx->UpdateSubresource(
          t->res.Get(), mip, whole_level(t, mip, offset, ext) ? nullptr : &box, src, static_cast<UINT>(b.row), static_cast<UINT>(b.row * b.rows));
    }
    if(t->av->immediate)
      t->av->device->ctx->Flush();
    return 0;
  });
}

int otoha_texture_copy_region(
    otoha_texture src,
    unsigned src_mip,
    const unsigned src_offset[3],
    otoha_texture dst,
    unsigned dst_mip,
    const unsigned dst_offset[3],
    const unsigned ext[3],
    otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! check_region(src, src_mip, src_offset, ext, err) || ! check_region(dst, dst_mip, dst_offset, ext, err) || otoha_texture_check_copy(src, dst, err))
      return 1;
    const bool same = src->res && src->res == dst->res && src_mip == dst_mip;
    if(same) {
      bool overlap = true;
      for(int d = 0; d < 3; ++d)
        overlap = overlap && src_offset[d] < dst_offset[d] + ext[d] && dst_offset[d] < src_offset[d] + ext[d];
      if(overlap) {
        set_error(err, E_INVALIDARG, "texture copy: the source and the destination overlap in one mip level");
        return 1;
      }
    }
    if(same || src->av->device != dst->av->device || dst->usage == D3D11_USAGE_DYNAMIC) {
      std::vector<unsigned char> tmp(format_layout(src->view_format).packed(ext).bytes());
      if(otoha_texture_read_region(src, src_mip, src_offset, ext, tmp.data(), tmp.size(), err))
        return 1;
      return otoha_texture_write_region(dst, dst_mip, dst_offset, ext, tmp.data(), tmp.size(), err);
    }
    if(! check_blocks(src, src_mip, src_offset, ext, err) || ! check_blocks(dst, dst_mip, dst_offset, ext, err))
      return 1;
    const bool whole = whole_level(src, src_mip, src_offset, ext) && whole_level(dst, dst_mip, dst_offset, ext);
    const std::scoped_lock lock(src->av->device->mutex);
    unmap_staging(src);
    unmap_staging(dst);
    const D3D11_BOX box = region_box(src_offset, ext);
    src->av->device->ctx->CopySubresourceRegion(dst->res.Get(), dst_mip, dst_offset[0], dst_offset[1], dst_offset[2], src->res.Get(), src_mip, whole ? nullptr : &box);
    if(src->av->immediate || dst->av->immediate)
      src->av->device->ctx->Flush();
    return 0;
  });
}
}

static HRESULT raw_srv(const otoha_device_impl* dv, ID3D11Buffer* buf, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& out) {
  D3D11_BUFFER_DESC bd{};
  buf->GetDesc(&bd);
  const CD3D11_SHADER_RESOURCE_VIEW_DESC sd(buf, DXGI_FORMAT_R32_TYPELESS, 0, bd.ByteWidth / 4, D3D11_BUFFEREX_SRV_FLAG_RAW);
  return dv->dev->CreateShaderResourceView(buf, &sd, &out);
}

// c is current on dv.
static ID3D11ShaderResourceView* buffer_srv(otoha_device_impl* dv, otoha_view_impl::copy& c, otoha_error* err) {
  assert(dv->mutex.held());
  D3D11_BUFFER_DESC bd{};
  c.buf->GetDesc(&bd);
  if((bd.BindFlags & flags_of(D3D11_BIND_SHADER_RESOURCE)) != 0) {
    const HRESULT hr = c.srv != nullptr ? S_OK : raw_srv(dv, c.buf.Get(), c.srv);
    if(FAILED(hr)) {
      fail(err, hr, dv, "CreateShaderResourceView(raw buffer)");
      return nullptr;
    }
    return c.srv.Get();
  }
  if(c.snapshot == nullptr) {
    D3D11_BUFFER_DESC sd{};
    sd.ByteWidth = bd.ByteWidth;
    sd.Usage = D3D11_USAGE_DEFAULT;
    sd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    sd.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
    HRESULT hr = dv->dev->CreateBuffer(&sd, nullptr, &c.snapshot);
    if(SUCCEEDED(hr))
      hr = raw_srv(dv, c.snapshot.Get(), c.snapshot_srv);
    if(FAILED(hr)) {
      c.snapshot.Reset();
      fail(err, hr, dv, "creating a buffer snapshot");
      return nullptr;
    }
  }
  dv->ctx->CopyResource(c.snapshot.Get(), c.buf.Get());
  return c.snapshot_srv.Get();
}

// 4 × llvm::dxbc::MessageBufferDwords (nanoha's llvm/include/llvm/DXBC/DXBC.h), which
// kernels assume.
constexpr UINT message_bytes = 1u << 20u;

static ID3D11UnorderedAccessView* message_buffer(otoha_device_impl* dv, otoha_error* err) {
  assert(dv->mutex.held());
  if(dv->messages == nullptr) {
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = message_bytes;
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
    bd.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
    HRESULT hr = dv->dev->CreateBuffer(&bd, nullptr, &dv->messages);
    if(SUCCEEDED(hr)) {
      const CD3D11_UNORDERED_ACCESS_VIEW_DESC ud(dv->messages.Get(), DXGI_FORMAT_R32_TYPELESS, 0, message_bytes / 4, D3D11_BUFFER_UAV_FLAG_RAW);
      hr = dv->dev->CreateUnorderedAccessView(dv->messages.Get(), &ud, &dv->messages_uav);
    }
    bd.Usage = D3D11_USAGE_STAGING;
    bd.BindFlags = 0;
    bd.MiscFlags = 0;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if(SUCCEEDED(hr))
      hr = dv->dev->CreateBuffer(&bd, nullptr, &dv->messages_staging);
    if(FAILED(hr)) {
      dv->messages.Reset();
      fail(err, hr, dv, "creating the message buffer");
      return nullptr;
    }
  }
  const std::array<uint32_t, 2> header{};
  const D3D11_BOX box{.left = 0, .top = 0, .front = 0, .right = sizeof(header), .bottom = 1, .back = 1};
  dv->ctx->UpdateSubresource(dv->messages.Get(), 0, &box, header.data(), 0, 0);
  return dv->messages_uav.Get();
}

// Strings and pointers cannot come from a kernel; such conversions stay as they are.
static std::string format_message(const kernel_desc::message& m, const uint32_t* words) {
  size_t arg = 0;
  auto integer = [](double d) -> std::int64_t {
    if(! (d == d))
      return 0;
    if(d >= 9223372036854775807.0)
      return LLONG_MAX;
    if(d <= -9223372036854775808.0)
      return LLONG_MIN;
    return static_cast<std::int64_t>(d);
  };
  const auto next = [&](double& d, std::int64_t& i) {
    if(arg >= m.args.size())
      return false;
    const char t = m.args[arg++];
    if(t == 'd') {
      std::memcpy(&d, words, 8);
      words += 2;
      i = integer(d);
    }
    else if(t == 'f') {
      float f = 0;
      std::memcpy(&f, words++, 4);
      d = f;
      i = integer(f);
    }
    else {
      int32_t v = 0;
      std::memcpy(&v, words++, 4);
      d = v;
      i = v;
    }
    return true;
  };
  const std::string& f = m.format;
  std::string out;
  const auto put = [&](const std::string& spec, auto value) {
    const int length = std::snprintf(nullptr, 0, spec.c_str(), value);
    if(length <= 0)
      return;
    const auto n = static_cast<size_t>(length);
    const size_t at = out.size();
    out.resize(at + n + 1);
    std::ignore = std::snprintf(&out[at], n + 1, spec.c_str(), value);
    out.resize(at + n);
  };
  for(size_t i = 0; i < f.size(); ++i) {
    if(f[i] != '%') {
      out += f[i];
      continue;
    }
    if(i + 1 < f.size() && f[i + 1] == '%') {
      out += '%';
      ++i;
      continue;
    }
    std::string spec = "%";
    size_t j = i + 1;
    double d = 0;
    std::int64_t n = 0;
    while(j < f.size() && std::strchr("-+ #0", f[j]) != nullptr)
      spec += f[j++];
    for(int part = 0; part < 2; ++part) {
      if(part == 1) {
        if(j >= f.size() || f[j] != '.')
          break;
        spec += f[j++];
      }
      if(j < f.size() && f[j] == '*') {
        ++j;
        // As printf takes them (an int): a negative width left-justifies, a negative precision is
        // none. -INT_MAX: the width of INT_MIN is not an int.
        const std::int64_t star = (std::max)(-static_cast<std::int64_t>(INT_MAX), (std::min)(static_cast<std::int64_t>(INT_MAX), next(d, n) ? n : 0));
        if(part == 1 && star < 0)
          spec.pop_back();
        else
          spec += std::to_string(star);
      }
      else {
        while(j < f.size() && f[j] >= '0' && f[j] <= '9')
          spec += f[j++];
      }
    }
    while(j < f.size() && std::strchr("hlLjzt", f[j]) != nullptr) // the arguments have their own sizes
      ++j;
    if(j >= f.size()) {
      out += f.substr(i);
      break;
    }
    const char c = f[j];
    if(std::strchr("di", c) != nullptr && next(d, n))
      put(spec + 'd', static_cast<int>(n));
    else if(std::strchr("uoxXc", c) != nullptr && next(d, n))
      put(spec + c, static_cast<unsigned>(n));
    else if(std::strchr("fFeEgGaA", c) != nullptr && next(d, n))
      put(spec + c, d);
    else
      out += f.substr(i, j - i + 1);
    i = j;
  }
  return out;
}

static bool report_messages(otoha_device_impl* dv, const kernel_desc& k, otoha_error* err) {
  assert(dv->mutex.held());
  const auto map = [&](size_t bytes) -> const uint32_t* {
    const D3D11_BOX box{.left = 0, .top = 0, .front = 0, .right = static_cast<UINT>(bytes), .bottom = 1, .back = 1};
    dv->ctx->CopySubresourceRegion(dv->messages_staging.Get(), 0, 0, 0, 0, dv->messages.Get(), 0, &box);
    D3D11_MAPPED_SUBRESOURCE m{};
    const HRESULT hr = dv->ctx->Map(dv->messages_staging.Get(), 0, D3D11_MAP_READ, 0, &m);
    if(FAILED(hr)) {
      fail(err, hr, dv, "reading the kernel messages");
      return nullptr;
    }
    return static_cast<const uint32_t*>(m.pData);
  };
  // The number of dwords of the records, the flags (1: a thread called direct3d_errorf, 2:
  // direct3d_abort), then the records.
  constexpr size_t header_dwords = 2;
  const uint32_t* w = map(4 * header_dwords);
  if(w == nullptr)
    return false;
  const uint32_t used = w[0];
  const uint32_t flags = w[1];
  dv->ctx->Unmap(dv->messages_staging.Get(), 0);
  if(used == 0)
    return true;
  const size_t capacity = (message_bytes / 4) - header_dwords;
  const size_t end = header_dwords + (std::min<size_t>)(used, capacity);
  w = map(4 * end);
  if(w == nullptr)
    return false;
  struct unmap_guard {
    explicit unmap_guard(otoha_device_impl* d) : dv(d) {}
    unmap_guard(const unmap_guard&) = delete;
    unmap_guard& operator=(const unmap_guard&) = delete;
    ~unmap_guard() { dv->ctx->Unmap(dv->messages_staging.Get(), 0); }
    otoha_device_impl* dv;
  };
  const unmap_guard unmap(dv);
  bool lost = used > capacity;
  std::string error;
  bool have_error = false;
  for(size_t pos = header_dwords; pos < end;) {
    if(w[pos] >= k.messages.size())
      break;
    const kernel_desc::message& msg = k.messages[w[pos]];
    size_t size = 1;
    for(const char t : msg.args)
      size += t == 'd' ? 2 : 1;
    if(pos + size > end) {
      lost = true;
      break;
    }
    const std::string text = msg.kind == 2 ? "direct3d_abort: a kernel thread aborted\n" : format_message(msg, w + pos + 1);
    OutputDebugStringA(text.c_str());
    if(msg.kind != 0 && ! have_error) {
      error = text;
      have_error = true;
    }
    pos += size;
  }
  if(lost)
    OutputDebugStringA("otoha: kernel messages were lost (the message buffer is full)\n");
  if(! have_error && flags != 0) {
    error = (flags & 2u) != 0 ? "direct3d_abort: a kernel thread aborted" : "direct3d_errorf was called (its text is lost, as the message buffer is full)";
    have_error = true;
  }
  if(! have_error)
    return true;
  while(! error.empty() && error.back() == '\n')
    error.pop_back();
  set_error(err, E_FAIL, "%s", error.c_str());
  return false;
}

extern "C" {

int otoha_launch(
    otoha_av av, const otoha_kernel_record* record, const void* closure, const unsigned groups[3], const void* params, unsigned params_size, otoha_error* err) noexcept {
  return guarded(err, 1, [&]() -> int {
    if(! record) {
      set_error(err, E_INVALIDARG, "invalid kernel launch");
      return 1;
    }

    size_t cb0_size = record->closure_size;
    for(unsigned i = 0; i < record->fixup_count; ++i)
      if((record->fixups[i].flags & otoha_fixup_flag::by_reference) != otoha_fixup_flag::none)
        cb0_size = std::max<size_t>(cb0_size, record->fixups[i].copy_offset + record->fixups[i].copy_size);
    std::vector<unsigned char> cb0(cb0_size ? cb0_size : 4, 0);
    std::memcpy(cb0.data(), closure, record->closure_size);

    otoha_bind_ctx_impl binds;
    for(unsigned i = 0; i < record->fixup_count; ++i) {
      const otoha_fixup& f = record->fixups[i];
      const void* obj = static_cast<const char*>(closure) + f.closure_offset;
      if((f.flags & otoha_fixup_flag::by_reference) != otoha_fixup_flag::none) {
        std::memcpy(static_cast<void*>(&obj), obj, sizeof(obj));
        std::memcpy(cb0.data() + f.copy_offset, obj, f.copy_size);
      }
      f.host_bind(obj, &binds);
    }
    if(binds.out_of_memory) {
      set_heap_error(err);
      return 1;
    }

    std::vector<otoha_view> views;
    for(const auto& b : binds.binds)
      if(b.view)
        views.push_back(b.view);
    std::ranges::sort(views);
    views.erase(std::ranges::unique(views).begin(), views.end());

    otoha_av_impl* placed = nullptr;
    for(const auto& b : binds.binds) {
      if(b.array && ! b.view) {
        set_error(err, E_INVALIDARG, "a kernel captures an array that was moved from");
        return 1;
      }
      otoha_av_impl* where = b.array ? b.view->home : nullptr;
      if(b.tex)
        where = b.tex->av;
      if(! where)
        continue;
      if((av && where != av) || (placed && where != placed)) {
        set_error(err, E_INVALIDARG, "the arrays and textures a kernel captures must be on its accelerator_view");
        return 1;
      }
      placed = where;
    }
    if(! av)
      av = placed;
    std::unique_ptr<otoha_av_impl, decltype(&otoha_av_release)> default_ref(nullptr, &otoha_av_release);
    if(! av) {
      if(otoha_default_view(&av, err))
        return 1;
      default_ref.reset(av);
    }
    if(! av->device->dev) {
      set_error(err, E_NOTIMPL, "kernels cannot run on the cpu accelerator");
      return 1;
    }

    otoha_device_impl::image* image = nullptr;
    {
      std::array<uint32_t, 4> hash{};
      if(record->image_size >= 32)
        std::memcpy(hash.data(), static_cast<const unsigned char*>(record->image) + 16, sizeof(hash));
      const std::scoped_lock lock(av->device->mutex);
      auto it = av->device->images.find({record->image, hash});
      if(it == av->device->images.end()) {
        std::vector<kernel_desc> kernels;
        if(const char* why = parse_image(record->image, record->image_size, kernels)) {
          set_error(err, E_FAIL, "%s", why);
          return 1;
        }
        it = av->device->images.emplace(std::make_pair(record->image, hash), otoha_device_impl::image{.kernels = std::move(kernels), .shaders = {}}).first;
      }
      if(record->kernel_index >= it->second.kernels.size()) {
        set_error(err, E_FAIL, "kernel index out of range");
        return 1;
      }
      image = &it->second; // the map entry is never erased
    }
    const kernel_desc* desc = &image->kernels[record->kernel_index];
    const kernel_desc& k = *desc;
    if(k.closure_size != record->closure_size || k.fixups.size() != record->fixup_count) {
      set_error(err, E_FAIL, "kernel object layout differs between the host and device passes (%s)", k.name.c_str());
      return 1;
    }
    for(unsigned i = 0; i < record->fixup_count; ++i) {
      const otoha_fixup& f = record->fixups[i];
      if(f.closure_offset != k.fixups[i].closure_offset || f.flags != k.fixups[i].flags || f.copy_offset != k.fixups[i].copy_offset) {
        set_error(err, E_FAIL, "resource layout differs between the host and device passes (%s)", k.name.c_str());
        return 1;
      }
    }

    struct use {
      otoha_view v;
      range_set part, writes;
    };
    std::vector<use> uses;
    for(const auto& r : k.resources) {
      if(r.kind != resource_kind::raw_buffer && r.kind != resource_kind::raw_buffer_srv)
        continue;
      if(r.logical >= binds.binds.size() || ! binds.binds[r.logical].view) {
        set_error(err, E_FAIL, "kernel resource %u: expected a buffer", r.logical);
        return 1;
      }
      const auto& b = binds.binds[r.logical];
      auto u = std::ranges::find_if(uses, [&](const use& x) { return x.v == b.view; });
      if(u == uses.end())
        u = uses.insert(uses.end(), use{.v = b.view, .part = {}, .writes = {}});
      u->part.add(b.part);
      if(r.kind == resource_kind::raw_buffer && (r.flags & 2u))
        u->writes.add(b.part);
    }
    const std::shared_ptr<otoha_device_impl>& device = av->device;
    for(const use& u : uses)
      note_cpu_access(u.v, av);

    // The data moves to av one device at a time, before its mutex is taken. The step that launches
    // the kernel takes the device and the data sources, and finds nothing left to move unless
    // another thread changed them meanwhile.
    std::optional<locked_step> step;
    for(bool first = true;; first = false) {
      if(! first)
        for(const use& u : uses) {
          otoha_device_impl* home = home_device(u.v);
          if(at_home(u.v) && home != device.get()) {
            const locked_step merge(home, {u.v});
            if(FAILED(see_application(u.v, err)))
              return 1;
          }
          if(! u.writes.empty() && home != device.get())
            fill_home_steps(u.v, u.writes);
          range_set need;
          {
            const std::scoped_lock lock(u.v->mutex);
            need = u.part - valid_on(u.v, device.get()) - nowhere(u.v);
          }
          if(FAILED(host_current(u.v, need, err)))
            return 1;
        }
      step.emplace(device.get(), views);
      bool current = true;
      for(const use& u : uses) {
        otoha_device_impl* home = home_device(u.v);
        if(home == device.get()) {
          if(FAILED(see_application(u.v, err)))
            return 1;
        }
        else if(u.v->has_exported && u.v->seen_epoch != epoch_of(home) && first) {
          current = false;
        }
        if(! u.writes.empty() && home_buffer(u.v) && home != device.get() && ! u.v->home_filled.covers(u.writes - nowhere(u.v)) && first)
          current = false;
        const range_set need = u.part - valid_on(u.v, device.get()) - nowhere(u.v);
        const bool mapped = ! u.v->in_place || u.v->home->device == device || u.v->mapped || need.empty();
        current = current && u.v->host_valid.covers(need) && mapped;
      }
      if(current)
        break;
      step.reset();
    }
    for(const use& u : uses) {
      if(FAILED(push(u.v, device, u.part, err)))
        return 1;
      if(! u.writes.empty() && ! u.v->copies[device].uav) {
        set_error(err, E_INVALIDARG, "a kernel writes an array made of a buffer without D3D11_BIND_UNORDERED_ACCESS (make_array)");
        return 1;
      }
    }

    // A buffer the kernel only reads through a u# but that has no unordered access view (make_array
    // of a buffer without D3D11_BIND_UNORDERED_ACCESS) is read through a t# after the kernel's.
    constexpr uint32_t uav_operand = 30;
    constexpr uint32_t srv_operand = 7;
    std::vector<reg_rename> renames;
    const auto to_srv = [&](const kernel_desc::resource& r) {
      return r.kind == resource_kind::raw_buffer && ! (r.flags & 2u) && r.logical < binds.binds.size() && binds.binds[r.logical].view &&
             ! binds.binds[r.logical].view->copies[av->device].uav;
    };
    unsigned next_srv = 0;
    for(const auto& r : k.resources)
      if(r.kind == resource_kind::texture_srv || r.kind == resource_kind::raw_buffer_srv)
        next_srv = std::max(next_srv, r.reg + 1);
    for(const auto& r : k.resources)
      if(to_srv(r))
        renames.emplace_back(uav_operand, r.reg, srv_operand, next_srv++);
    // The bindings of one buffer (two sections of one array_view, or two arrays that make_array
    // made of it), or of one mip of a texture, that the kernel writes share the first one's u#
    // register, and the kernel reads a buffer it also writes through that u# too, not a t#: DXVK
    // loses every write to a buffer bound to two UAV slots.
    for(size_t i = 0; i < k.resources.size(); ++i) {
      const auto& r = k.resources[i];
      if((r.kind != resource_kind::raw_buffer && r.kind != resource_kind::texture_uav && r.kind != resource_kind::raw_buffer_srv) ||
         r.logical >= binds.binds.size() || to_srv(r))
        continue;
      const auto& b = binds.binds[r.logical];
      for(size_t j = 0; j < (r.kind == resource_kind::raw_buffer_srv ? k.resources.size() : i); ++j) {
        const auto& e = k.resources[j];
        if(e.logical >= binds.binds.size() || to_srv(e))
          continue;
        const auto& c = binds.binds[e.logical];
        if(r.kind == resource_kind::texture_uav && e.kind == resource_kind::texture_uav && b.tex && c.tex && c.tex->res == b.tex->res && c.mip == b.mip &&
           c.tex->view_format != b.tex->view_format) {
          set_error(err, E_INVALIDARG, "a kernel writes a texture through two views of different formats");
          return 1;
        }
        if(r.kind == resource_kind::texture_uav ?
               e.kind == resource_kind::texture_uav && b.tex && c.tex && c.tex->res == b.tex->res && c.mip == b.mip :
               e.kind == resource_kind::raw_buffer && c.view && b.view && c.view->copies[av->device].buf == b.view->copies[av->device].buf) {
          renames.emplace_back(r.kind == resource_kind::raw_buffer_srv ? srv_operand : uav_operand, r.reg, uav_operand, e.reg);
          break;
        }
      }
    }
    const auto renamed = [&](uint32_t type, unsigned reg) {
      return std::ranges::any_of(renames, [&](const reg_rename& x) { return std::get<0>(x) == type && std::get<1>(x) == reg; });
    };

    auto& shader = image->shaders[{record->kernel_index, renames}];
    if(! shader) {
      const otoha_cap caps = device_caps(av);
      const kernel_desc::variant* var = nullptr;
      for(const auto& v : k.variants)
        if((variant_flags(av) & v.mask) == v.value) {
          var = &v;
          break;
        }
      if(! var) {
        set_error(err, E_FAIL, "%s has no variant for the accelerator", k.name.c_str());
        return 1;
      }
      const uint64_t needs = shader_requirements(var->dxbc, var->dxbc_size);
      if(((needs & 0x1u) && (caps & otoha_cap::limited_double) == otoha_cap::none) || ((needs & 0x20u) && (caps & otoha_cap::full_double) == otoha_cap::none)) {
        set_error(err, E_NOTIMPL, "%s uses %s double precision, which the accelerator does not support", k.name.c_str(), (needs & 0x20u) ? "full" : "limited");
        return 1;
      }
      if((needs & 0x8u) && av->device->dev->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_1) { // D3D_SHADER_REQUIRES_64_UAVS
        const bool messages = std::ranges::any_of(k.resources, [](const auto& r) { return r.kind == resource_kind::messages; });
        set_error(
            err,
            E_NOTIMPL,
            "%s writes more than 8 arrays, array_views and textures%s, which takes feature level 11_1",
            k.name.c_str(),
            messages ? " counting the buffer of direct3d_printf, direct3d_errorf and direct3d_abort" : "");
        return 1;
      }
      std::vector<unsigned char> patched;
      if(! renames.empty()) {
        patched = rename_registers(var->dxbc, var->dxbc_size, renames);
        if(patched.empty()) {
          set_error(err, E_FAIL, "%s: cannot rename the registers of its bindings", k.name.c_str());
          return 1;
        }
      }
      const HRESULT hr = patched.empty() ? av->device->dev->CreateComputeShader(var->dxbc, var->dxbc_size, nullptr, &shader) :
                                           av->device->dev->CreateComputeShader(patched.data(), patched.size(), nullptr, &shader);
      if(FAILED(hr)) {
        set_error(err, hr, "CreateComputeShader failed for %s (0x%08x)", k.name.c_str(), static_cast<unsigned>(hr));
        add_removed_reason(err, av->device->dev.Get());
        return 1;
      }
    }

    std::vector<ID3D11UnorderedAccessView*> uavs;
    std::vector<ID3D11ShaderResourceView*> srvs;
    std::vector<ID3D11SamplerState*> samplers;
    struct levels {
      ID3D11Resource* res;
      unsigned first, end;
    };
    std::vector<levels> read_levels;
    std::vector<levels> written_levels;
    bool messages = false;
    for(const auto& r : k.resources) {
      if(r.kind == resource_kind::sampler || r.kind == resource_kind::static_sampler) {
        if(r.kind == resource_kind::sampler && (r.logical >= binds.binds.size() || ! binds.binds[r.logical].sampler)) {
          set_error(err, E_FAIL, "kernel resource %u: expected a sampler", r.logical);
          return 1;
        }
        ID3D11SamplerState* s = sampler_state(
            av->device.get(), r.kind == resource_kind::sampler ? binds.binds[r.logical].desc : static_sampler(r.logical & 0xffffu, r.logical >> 16u), err);
        if(! s)
          return 1;
        if(samplers.size() <= r.reg)
          samplers.resize(static_cast<size_t>(r.reg) + 1, nullptr);
        samplers[r.reg] = s;
        continue;
      }
      if(r.kind == resource_kind::messages) {
        ID3D11UnorderedAccessView* v = message_buffer(av->device.get(), err);
        if(! v)
          return 1;
        if(uavs.size() <= r.reg)
          uavs.resize(static_cast<size_t>(r.reg) + 1, nullptr);
        uavs[r.reg] = v;
        messages = true;
        continue;
      }
      if(r.logical >= binds.binds.size()) {
        set_error(err, E_FAIL, "kernel resource %u has no binding", r.logical);
        return 1;
      }
      const auto& b = binds.binds[r.logical];
      if(r.kind == resource_kind::texture_uav && (r.flags & 1u) && b.tex && ! is_r32(b.tex->view_format)) {
        set_error(err, E_NOTIMPL, "a kernel reads and writes a texture whose format is not 32-bit single-channel");
        return 1;
      }
      const auto srv = std::ranges::find_if(renames, [&](const reg_rename& x) {
        return r.kind == resource_kind::raw_buffer && std::get<0>(x) == uav_operand && std::get<1>(x) == r.reg && std::get<2>(x) == srv_operand;
      });
      if(srv != renames.end()) {
        ID3D11ShaderResourceView* v = buffer_srv(av->device.get(), b.view->copies[av->device], err);
        if(! v)
          return 1;
        if(srvs.size() <= std::get<3>(*srv))
          srvs.resize(static_cast<size_t>(std::get<3>(*srv)) + 1, nullptr);
        srvs[std::get<3>(*srv)] = v;
        continue;
      }
      if((r.kind == resource_kind::raw_buffer || r.kind == resource_kind::texture_uav || r.kind == resource_kind::raw_buffer_srv) &&
         renamed(r.kind == resource_kind::raw_buffer_srv ? srv_operand : uav_operand, r.reg))
        continue;
      if(r.kind == resource_kind::raw_buffer) {
        if(uavs.size() <= r.reg)
          uavs.resize(static_cast<size_t>(r.reg) + 1, nullptr);
        uavs[r.reg] = b.view->copies[av->device].uav.Get();
        continue;
      }
      if(r.kind == resource_kind::raw_buffer_srv) {
        ID3D11ShaderResourceView* v = buffer_srv(av->device.get(), b.view->copies[av->device], err);
        if(! v)
          return 1;
        if(srvs.size() <= r.reg)
          srvs.resize(static_cast<size_t>(r.reg) + 1, nullptr);
        srvs[r.reg] = v;
        continue;
      }
      if(! b.tex) {
        set_error(err, E_FAIL, "kernel resource %u: expected a texture", r.logical);
        return 1;
      }
      if(b.tex->staging || b.tex->usage == D3D11_USAGE_STAGING) {
        set_error(err, E_INVALIDARG, "a staging texture cannot be used in a kernel");
        return 1;
      }
      if(r.kind == resource_kind::texture_srv) {
        ID3D11ShaderResourceView* v = texture_srv(b.tex, b.mip, b.levels, err);
        if(! v)
          return 1;
        if(srvs.size() <= r.reg)
          srvs.resize(static_cast<size_t>(r.reg) + 1, nullptr);
        srvs[r.reg] = v;
        read_levels.push_back({.res = b.tex->res.Get(), .first = b.mip, .end = b.levels ? b.mip + b.levels : b.tex->mips});
      }
      else {
        ID3D11UnorderedAccessView* v = texture_uav(b.tex, b.mip, err);
        if(! v)
          return 1;
        if(uavs.size() <= r.reg)
          uavs.resize(static_cast<size_t>(r.reg) + 1, nullptr);
        uavs[r.reg] = v;
        written_levels.push_back({.res = b.tex->res.Get(), .first = b.mip, .end = b.mip + 1});
      }
    }
    // Direct3D unbinds a shader resource view with a level that is bound for writing.
    for(const levels& rd : read_levels)
      for(const levels& wr : written_levels)
        if(rd.res == wr.res && wr.first < rd.end && rd.first < wr.end) {
          set_error(err, E_INVALIDARG, "a kernel reads a mip level of a texture through one view and writes it through another");
          return 1;
        }

    if(k.cb_bytes[0] && FAILED(update_cbuffer(av->device.get(), 0, cb0.data(), static_cast<unsigned>(cb0.size()), err)))
      return 1;
    if(k.cb_bytes[1] && FAILED(update_cbuffer(av->device.get(), 1, params, params_size, err)))
      return 1;

    const std::array cbs = {av->device->cb[0].Get(), av->device->cb[1].Get()};
    av->device->ctx->CSSetShader(shader.Get(), nullptr, 0);
    av->device->ctx->CSSetConstantBuffers(0, 2, cbs.data());
    if(! uavs.empty())
      av->device->ctx->CSSetUnorderedAccessViews(0, static_cast<UINT>(uavs.size()), uavs.data(), nullptr);
    if(! srvs.empty())
      av->device->ctx->CSSetShaderResources(0, static_cast<UINT>(srvs.size()), srvs.data());
    if(! samplers.empty())
      av->device->ctx->CSSetSamplers(0, static_cast<UINT>(samplers.size()), samplers.data());
    av->device->ctx->Dispatch(groups[0], groups[1], groups[2]);

    std::vector<ID3D11UnorderedAccessView*> null_uavs(uavs.size(), nullptr);
    if(! null_uavs.empty())
      av->device->ctx->CSSetUnorderedAccessViews(0, static_cast<UINT>(null_uavs.size()), null_uavs.data(), nullptr);
    std::vector<ID3D11ShaderResourceView*> null_srvs(srvs.size(), nullptr);
    if(! null_srvs.empty())
      av->device->ctx->CSSetShaderResources(0, static_cast<UINT>(null_srvs.size()), null_srvs.data());
    if(av->immediate)
      av->device->ctx->Flush();
    const std::array<ID3D11Buffer*, 2> null_cbs{};
    av->device->ctx->CSSetConstantBuffers(0, 2, null_cbs.data());
    av->device->ctx->CSSetShader(nullptr, nullptr, 0);

    for(const use& u : uses)
      if(! u.writes.empty())
        written(u.v, device.get(), u.writes);
    const bool reported = ! messages || report_messages(av->device.get(), k, err);
    step.reset();
    // Where the application holds the buffer of an array that the kernel wrote on another device, the
    // data goes back there now: between operations it is there or in the host copy, which is what
    // the Direct3D access lock puts in the buffer without waiting for another device
    // (commit_exported).
    for(const use& u : uses)
      if(u.v->has_exported && FAILED(commit(u.v, u.part, reported ? err : nullptr)) && reported)
        return 1;
    return reported ? 0 : 1;
  });
}
}
