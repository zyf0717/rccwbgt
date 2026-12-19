# rccwbgt

[![PyPI](https://img.shields.io/pypi/v/rccwbgt.svg)](https://pypi.org/project/rccwbgt/)
[![R-universe](https://zyf0717.r-universe.dev/rccwbgt/badges/version)](https://zyf0717.r-universe.dev/rccwbgt)
[![npm](https://img.shields.io/npm/v/rccwbgt.svg)](https://www.npmjs.com/package/rccwbgt)

`rccwbgt` estimates outdoor wet-bulb globe temperature (WBGT) from weather
station observations using RCCD167L, RCCD207, or RCC-NWS. One C11 kernel with a
versioned ABI serves native C, Python, R, JavaScript through WebAssembly,
Rust, and SwiftPM.

Like [`lwbgt`](https://github.com/zyf0717/lwbgt), `rccwbgt` was built to make
outdoor WBGT calculations reproducible across languages and to reduce the risk
that implementation differences affect downstream analyses and decisions
([Zheng et al., 2026](https://doi.org/10.31223/X50V5X)).

## Validation and performance

All three models match the Appendix B psychrometric wet-bulb reference within
`1e-8 °C` across 21,571 input combinations. Separate station and fixed-sun
tests compare all four output temperatures against independent
calculations. [Numerical validation](docs/model.md#numerical-validation)

The Python NumPy API packs columns for the shared C batch solver and returns
a structured array. [Python NumPy benchmark](docs/benchmarks.md)

## Input assumptions

| Field | Required observation |
| --- | --- |
| `timestamp_utc_s` | UTC Unix seconds at the observation instant or averaging midpoint. |
| `pressure_hpa` | Station pressure in hPa. |
| `wind_speed_m_s` | Wind speed at exposure height in m/s. |
| `solar_w_m2` | Global horizontal irradiance in W/m². |

Python, R, and JavaScript default to `RCCD167L`. Select `RCCD207` or `RCC-NWS`
with the `model` argument in Python and R or the second argument in JavaScript.
In C, Swift, and Rust, pass the model as the first argument.
[Model and input contract](docs/model.md)

## Python

```sh
python -m pip install rccwbgt
```

```python
from rccwbgt import Input, calculate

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
print(result.wbgt_c)
```

`Input` and `Result` are immutable records. `calculate_batch()` accepts an
iterable of `Input` records and returns results in input order.
[Fields, units, and status codes](docs/model.md#abi-and-status-codes)

### NumPy arrays

Install the optional NumPy extra with `pip install 'rccwbgt[numpy]'`.
Pass every `Input` field by name as a real-valued scalar or a broadcastable array.

```python
from dataclasses import asdict

import numpy as np
from rccwbgt.numpy import calculate_batch

columns = asdict(weather)
columns["air_temperature_c"] = np.array([31.0, 32.0, 33.0])
results = calculate_batch(**columns)
print(results["wbgt_c"], results["status"])
```

The structured result has the broadcast shape and the `Result` fields, with
`int32` status and `float64` temperatures. Both batch APIs use the same C solver.
Missing observations can be marked with `NaN` in any input field. Failed rows
carry a nonzero status and `NaN` temperatures.

On the 35,000-row benchmark, the NumPy API delivered 11.1–11.4× the throughput
of building `Input` records from the same columns. Status and all four
temperatures matched bit for bit. [Benchmark details](docs/benchmarks.md)

## R

Install from R-universe.

```r
install.packages("rccwbgt", repos = "https://zyf0717.r-universe.dev")
```

```r
library(rccwbgt)

weather <- rccwbgt_input(
    timestamp_utc_s = 1710914400,
    latitude_deg_north = 12.9716,
    longitude_deg_east = 77.5946,
    air_temperature_c = 32,
    relative_humidity_percent = 40,
    pressure_hpa = 900,
    wind_speed_m_s = 2,
    solar_w_m2 = 800
)

result <- calculate(weather)
stopifnot(result$status == 0L)
print(result$wbgt_c)
```

`rccwbgt_input()` accepts vectors and recycles scalars. `calculate()` accepts
a data frame with the weather columns and returns one result per row.

## JavaScript and TypeScript

Install from npm.

```sh
npm install rccwbgt
```

Run the example as an ES module, such as an `.mjs` file in Node.js.

```js
import { createRCCWBGT } from 'rccwbgt';

const rcc = await createRCCWBGT();
const weather = {
  timestamp_utc_s: 1710914400,
  latitude_deg_north: 12.9716,
  longitude_deg_east: 77.5946,
  air_temperature_c: 32,
  relative_humidity_percent: 40,
  pressure_hpa: 900,
  wind_speed_m_s: 2,
  solar_w_m2: 800,
};
const { status, wbgt_c } = rcc.calculate(weather);
console.log(status, wbgt_c);
```

The ES module embeds WebAssembly and includes TypeScript declarations.
[JavaScript API](js/README.md)

## Rust

Add a local checkout to your Cargo project. A C11 compiler is required to
build the bundled kernel.

```sh
cargo add rccwbgt --path /path/to/rccwbgt
```

```rust
use rccwbgt::{Input, Model, Status, calculate};

let weather = Input {
    timestamp_utc_s: 1710914400.0,
    latitude_deg_north: 12.9716,
    longitude_deg_east: 77.5946,
    air_temperature_c: 32.0,
    relative_humidity_percent: 40.0,
    pressure_hpa: 900.0,
    wind_speed_m_s: 2.0,
    solar_w_m2: 800.0,
};
let result = calculate(Model::Rccd167L, &weather);
assert_eq!(result.status, Status::OK);
println!("{}", result.wbgt_c);
```

`calculate_batch(model, &inputs)` takes a slice of observations and returns
a `Vec<Output>` in input order. [Rust batch example](docs/rust.md)

## SwiftPM

Add the `CRCCWBGT` product to your target in `Package.swift`.

```swift
// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "WeatherService",
    dependencies: [
        .package(url: "https://github.com/zyf0717/rccwbgt.git", from: "0.2.0"),
    ],
    targets: [
        .executableTarget(
            name: "WeatherService",
            dependencies: [.product(name: "CRCCWBGT", package: "rccwbgt")]
        ),
    ]
)
```

Create `Sources/WeatherService/main.swift` and run `swift run WeatherService`.

```swift
import CRCCWBGT

var weather = rccwbgt_input_v1(
    timestamp_utc_s: 1710914400,
    latitude_deg_north: 12.9716,
    longitude_deg_east: 77.5946,
    air_temperature_c: 32,
    relative_humidity_percent: 40,
    pressure_hpa: 900,
    wind_speed_m_s: 2,
    solar_w_m2: 800
)
var result = rccwbgt_output_v1()
let model = rccwbgt_model(RCCWBGT_MODEL_RCCD167L)
let status = rccwbgt_calculate_v1(model, &weather, &result)
precondition(status == Int32(RCCWBGT_OK))
print(result.wbgt_c)
```

`CRCCWBGT` exposes the C structs and functions directly.
[SwiftPM source setup](docs/build.md#swiftpm)

## Native C

Build and install the libraries from the repository root.

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/native --config Release --parallel
cmake --install build/native --config Release --prefix build/install
```

Set `CMAKE_PREFIX_PATH` to the install prefix when configuring your consumer.
Use `find_package(rccwbgt 0.2 CONFIG REQUIRED)` and link your target to
`rccwbgt::static` or `rccwbgt::shared`.

```c
#include <stdio.h>
#include <rccwbgt.h>

int main(void)
{
    const rccwbgt_input_v1 weather = {
        .timestamp_utc_s = 1710914400,
        .latitude_deg_north = 12.9716,
        .longitude_deg_east = 77.5946,
        .air_temperature_c = 32,
        .relative_humidity_percent = 40,
        .pressure_hpa = 900,
        .wind_speed_m_s = 2,
        .solar_w_m2 = 800,
    };
    rccwbgt_output_v1 result;
    if (rccwbgt_calculate_v1(RCCWBGT_MODEL_RCCD167L, &weather, &result) != RCCWBGT_OK) {
        return 1;
    }
    printf("%.2f\n", result.wbgt_c);
    return 0;
}
```

## Documentation

The model reference covers input units, status codes, and numerical validation.
The build guide covers each binding and the native library.
[Model and ABI reference](docs/model.md) · [Source builds](docs/build.md)

[Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) ·
[Releasing](docs/RELEASING.md)

Licensed under Apache-2.0. [License](LICENSE) · [Citation](CITATION.cff)
