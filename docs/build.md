# Building from source

Run these commands from the repository root unless specified otherwise.

## Python

```sh
python -m pip install .
```

## R

```sh
python scripts/build_r.py build/r
R CMD INSTALL build/r/rccwbgt_0.2.0.tar.gz
```

## JavaScript and TypeScript

Put Node.js 22+ and Emscripten 4.0.20 on the path, then build the npm tarball.

```sh
cd js
npm pack
```

Install the resulting `rccwbgt-*.tgz` in your project with `npm install`.

## Rust

Use a Rust 2024 toolchain and a C11 compiler for the target platform.
From a consuming Cargo project, add the checkout with
`cargo add rccwbgt --path /path/to/rccwbgt`. Cargo compiles the bundled
kernel and links it statically. [Rust example](rust.md)

Run `cargo test --locked --release` in this repository to check the station
fixtures and the example.

## SwiftPM

Add this checkout via `.package(path: "/path/to/rccwbgt")` and add
`.product(name: "CRCCWBGT", package: "rccwbgt")` to your target dependencies.
Import `CRCCWBGT` to use the native structs, model constants, and functions.
[Swift example](../tests/swift/Tests/ConsumerTests/ConsumerTests.swift)

## Native C

The native test suite uses Python 3.10 or newer to generate its Appendix B
reference cases. Pass `-DBUILD_TESTING=OFF` to build just the libraries.

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
cmake --install build/native --config Release --prefix build/install
```

Include `rccwbgt.h` and link `rccwbgt::static` or `rccwbgt::shared` after
`find_package(rccwbgt 0.2 CONFIG REQUIRED)`. The install also supplies
`pkg-config` metadata. Pass the model as the first argument in C.

```c
#include "rccwbgt.h"

int main(void)
{
    const rccwbgt_input_v1 weather = {1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800};
    rccwbgt_output_v1 result;
    return rccwbgt_calculate_v1(RCCWBGT_MODEL_RCCD167L, &weather, &result) != RCCWBGT_OK;
}
```
