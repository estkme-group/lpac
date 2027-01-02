# Developer Guide

## Build and test

lpac is written in C99 and uses CMake 3.28 or newer. A C compiler and Git are required. By default, CMake fetches cJSON; to use an installed copy, configure with `-DUSE_SYSTEM_DEPS=ON`.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Tests are enabled by default and require the Criterion test framework. To build without tests, configure with `-DBUILD_TESTING=OFF`.

## Windows cross-compilation

To cross-compile for Windows from Linux, install a MinGW-w64 toolchain and use `cmake/linux-mingw.cmake`. For ARM64:

```bash
cmake -S . -B cmake-build-mingw -DCMAKE_TOOLCHAIN_FILE=cmake/linux-mingw.cmake -DBUILD_TESTING=OFF
cmake --build cmake-build-mingw
```

For other processor, set `CMAKE_SYSTEM_PROCESSOR` to the appropriate value, such as `x86_64` for 64-bit Intel/AMD or `aarch64` for 64-bit ARM.
On Windows, the cURL backend requires `libcurl.dll` at runtime.

## Install

To create a relocatable standalone layout, configure with `-DSTANDALONE_MODE=ON`, then build and install:

```bash
cmake -S . -B build -DSTANDALONE_MODE=ON
cmake --build build
DESTDIR=output cmake --install build
```

The standalone payload is installed directly below `output`, with drivers in `driver/` and Unix shared libraries in `lib/`.

## Code and debugging

Keep changes compatible with C99. See [debug environment variables](ENVVARS.md) for runtime diagnostics.
