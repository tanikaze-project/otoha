// The source of the kernels in otoha_kernels.h.
#define GLOBAL __attribute__((address_space(1)))
#define CONSTANT __attribute__((address_space(2)))
GLOBAL void* __nanoha_dxbc_buffer_ptr(unsigned slot) __attribute__((const));
CONSTANT void* __nanoha_dxbc_cbuffer_ptr(unsigned index) __attribute__((const));
unsigned __nanoha_dxbc_thread_id(unsigned dim) __attribute__((const));

void scatter_rows(void) {
  GLOBAL unsigned* buffer = __nanoha_dxbc_buffer_ptr(0);
  GLOBAL const unsigned* packed = __nanoha_dxbc_buffer_ptr(1);
  CONSTANT const unsigned* p = __nanoha_dxbc_cbuffer_ptr(0);
  const unsigned words = p[0], total = p[1], threads = p[2];
  for(unsigned i = __nanoha_dxbc_thread_id(0); i < total; i += threads)
    buffer[packed[total + i / words] + i % words] = packed[i];
}

void gather_rows(void) {
  GLOBAL const unsigned* buffer = __nanoha_dxbc_buffer_ptr(0);
  GLOBAL unsigned* packed = __nanoha_dxbc_buffer_ptr(1);
  CONSTANT const unsigned* p = __nanoha_dxbc_cbuffer_ptr(0);
  const unsigned words = p[0], total = p[1], threads = p[2];
  for(unsigned i = __nanoha_dxbc_thread_id(0); i < total; i += threads)
    packed[i] = buffer[packed[total + i / words] + i % words];
}
