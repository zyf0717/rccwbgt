# rccwbgt

Estimate outdoor wet bulb globe temperature (WBGT) from station observations
using RCCD167L, RCCD207, or RCC-NWS. One C11 kernel serves C, Python, R,
JavaScript via WebAssembly, and Swift. The result includes psychrometric wet
bulb, natural wet bulb, and globe temperatures in °C.

## Native C

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
cmake --install build/native --config Release --prefix build/install
```

Include `rccwbgt.h` and link `rccwbgt::static` or `rccwbgt::shared` after
`find_package(rccwbgt 0.1 CONFIG REQUIRED)`. The install also supplies
`pkg-config` metadata. Pass the model as the first argument in C.

```c
#include "rccwbgt.h"

int main(void)
{
    const rccwbgt_input_v1 weather = {1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800};
    rccwbgt_output_v1 result;
    return rccwbgt_calculate_v1(RCCWBGT_MODEL_RCCD207, &weather, &result) != RCCWBGT_OK;
}
```

## Python

Install the published package. [PyPI](https://pypi.org/project/rccwbgt/)

```sh
python -m pip install rccwbgt
```

To install from a source checkout, run `python -m pip install .`.

```python
from rccwbgt import Input, calculate, calculate_batch

weather = Input(
    timestamp_utc_s=1710914400,
    latitude_deg_north=12.9716,
    longitude_deg_east=77.5946,
    air_temperature_c=32.0,
    relative_humidity_percent=40.0,
    pressure_hpa=900.0,
    wind_speed_m_s=2.0,
    solar_w_m2=800.0,
)
result = calculate(weather)
assert result.status == 0
print(result.wbgt_c)  # 28.86390554314143
results = calculate_batch([weather, weather], model="RCCD207")
```

## R

Install the latest GitHub release from [R-universe](https://zyf0717.r-universe.dev/rccwbgt).

```r
install.packages("rccwbgt", repos = "https://zyf0717.r-universe.dev")
```

To build from this checkout:

```sh
python scripts/build_r.py build/r
R CMD INSTALL build/r/rccwbgt_0.1.0.tar.gz
```

```r
library(rccwbgt)
weather <- rccwbgt_input(1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800)
result <- calculate(weather, model = "RCC-NWS")
stopifnot(result$status == 0L)
result$wbgt_c
```

`rccwbgt_input()` accepts vectors and recycles scalars. `calculate()` accepts
a data frame with the weather columns and returns one result per row.

## JavaScript and TypeScript

Install the published package. [npm](https://www.npmjs.com/package/rccwbgt)

```sh
npm install rccwbgt
```

The module works in Node.js and browsers through ESM. It embeds the WASM module
and includes TypeScript declarations. [JavaScript example](js/README.md)

To build a tarball from source, put Node.js 22+ and Emscripten 4.0.20 on the
path and run `npm pack` from `js/`.

## SwiftPM

Add this checkout via `.package(path: "/path/to/rccwbgt")` and add
`.product(name: "CRCCWBGT", package: "rccwbgt")` to your target dependencies.
Import `CRCCWBGT` to use the native structs, model constants, and functions.
[Swift example](tests/swift/Tests/ConsumerTests/ConsumerTests.swift)

## Model and inputs

Select one model for a single observation or an entire batch. Python, R, and
JavaScript default to `RCCD167L` and also accept `RCCD207` and `RCC-NWS`.

Use UTC Unix seconds at the observation instant or averaging midpoint, station
pressure, exposure-height wind, and global horizontal irradiance. The model
reference documents units, status codes, the solar calculation, and the
twilight behavior. [Model and ABI reference](docs/model.md)

See [releasing](docs/RELEASING.md) for Trusted Publishing setup and tag releases.

Licensed under Apache-2.0. [License](LICENSE) · [Citation](CITATION.cff)
