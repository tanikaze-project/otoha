# otoha

otoha is a data-parallel C++ extension runtime for Windows.
It currently supports C++ AMP on Direct3D 11, with the C++ AMP headers for [nanoha](https://github.com/tanikaze-project/nanoha) and the DLL that runs the kernels.

```cpp
#include <amp.h>
#include <amp_math.h>
#include <cstdio>

int main() {
  float x[] = {1, 4, 9, 16};
  concurrency::array_view<float, 1> v(4, x);
  concurrency::parallel_for_each(v.extent, [=](concurrency::index<1> i) restrict(amp) {
    v[i] = concurrency::fast_math::sqrt(v[i]);
  });
  v.synchronize();
  std::printf("%g %g %g %g\n", x[0], x[1], x[2], x[3]); // 1 2 3 4
}
```

With this repository in `otoha`, built as described below:

```bat
nanoha /EHsc /O2 /I otoha\include /I otoha\aoarashi\include main.cpp /link /libpath:otoha\build\src
```

`<amp.h>` links `otoha.lib` by itself.

## Requirements

- OS: Windows 10 or later, x64
- Compiler: [nanoha](https://github.com/tanikaze-project/nanoha)
- Accelerator: Direct3D 11 GPU of feature level 11_0 or higher, or WARP

## Headers

| Header | Contents |
|---|---|
| `<amp.h>` | `array`, `array_view`, `parallel_for_each`, `accelerator` and the interoperation with Direct3D 11 |
| `<amp_graphics.h>` | textures and samplers |
| `<amp_short_vectors.h>` | short vectors such as `float_4` |
| `<amp_math.h>` | `fast_math` and `precise_math` |

## Distributing a program

Ship `otoha0.dll` next to the program.
The DLL itself does not need the Visual C++ Redistributable.

The number in its name is the version of its interface.
A program runs only with the DLL of the version it was built with.

## Environment variables

| Variable | Effect |
|---|---|
| `CPPAMP_DEFAULT_ACCELERATOR` | the `device_path` of the default accelerator, such as `direct3d\warp` |
| `OTOHA_D3D_DEBUG` | `1` turns on the Direct3D debug layer where it is installed |
| `OTOHA_DISABLE_DOUBLE` | `1` makes every accelerator report no support for `double`, to test how a program runs without it |

## Known limitations

- An `array`, or the data of an `array_view` that a kernel uses, can have at most 2 GiB.
  A larger one throws `out_of_memory`.
- C++ AMP objects cannot be passed between code built with otoha and code built with the C++ AMP of Visual Studio.

## Building

[aoarashi](https://github.com/tanikaze-project/aoarashi) is needed as a submodule: run `git submodule update --init` first.
Then run in an x64 developer prompt:

```bat
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

This makes `otoha0.dll` and `otoha.lib` in `build\src`.

## License

MIT (`LICENSE`). `LICENSES/` holds the licenses of the code it took from: musl.
