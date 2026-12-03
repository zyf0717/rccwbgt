# rccwbgt

Estimate outdoor wet bulb globe temperature (WBGT) from station observations
using RCCD167L, RCCD207, or RCC-NWS. One C11 kernel serves Python, R,
JavaScript via WebAssembly, SwiftPM, and native C. The result includes
psychrometric wet bulb, natural wet bulb, and globe temperatures in °C.

Like [`lwbgt`](https://github.com/zyf0717/lwbgt), `rccwbgt` was built to make
outdoor WBGT calculations reproducible across languages and to reduce the risk
that implementation differences affect downstream analyses and decisions
([Zheng et al., 2026](https://doi.org/10.31223/X50V5X)).

## Model and inputs

The examples use the default model, `RCCD167L`. To select `RCCD207` or
`RCC-NWS`, pass `model` by name in Python and R or as the second argument
in JavaScript.

Use UTC Unix seconds at the observation instant or averaging midpoint, station
pressure, exposure-height wind, and global horizontal irradiance. The model
reference documents units, status codes, the solar calculation, and the
twilight behavior. [Model and ABI reference](docs/model.md)

## Python

Install the published package. [PyPI](https://pypi.org/project/rccwbgt/)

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
# Replace "RCCD167L" with "RCCD207" or "RCC-NWS".
result = calculate(weather, model="RCCD167L")
assert result.status == 0
print(result.wbgt_c)  # about 28.86 °C
```

### NumPy arrays

Install the optional NumPy extra with `pip install 'rccwbgt[numpy]'`.
Pass every `Input` field by name as a real-valued scalar or a broadcastable array.

```python
from dataclasses import asdict

import numpy as np
from rccwbgt.numpy import calculate_batch

columns = asdict(weather)
columns["air_temperature_c"] = np.array([31.0, 32.0, 33.0])
results = calculate_batch(**columns, model="RCCD167L")
print(results["wbgt_c"], results["status"])
```

The structured result has the broadcast shape and the `Result` fields, with
`int32` status and `float64` temperatures. Both batch APIs use the same C solver.
Missing observations can be marked with `NaN` in any input field. Failed rows
carry a nonzero status and `NaN` temperatures.

Starting from preloaded NumPy columns, the array API was 11.1–11.4× faster than
building `Input` records and returning `Result` objects. Status and all four
temperatures matched bit for bit. Each model's seven station fixtures were
repeated 5,000 times for 35,000 rows per batch. Times were medians of nine runs
per path, pinned to CPU 0 of an Intel Core i9-13900HK on Linux, using CPython
3.14.7, NumPy 2.5.5, and a GCC 15.2.0 build. [Station fixtures](tests/station.csv)

## R

Install the published package. [R-universe](https://zyf0717.r-universe.dev/rccwbgt)

```r
install.packages("rccwbgt", repos = "https://zyf0717.r-universe.dev")
```

```r
library(rccwbgt)
weather <- rccwbgt_input(1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800)
# Replace "RCCD167L" with "RCCD207" or "RCC-NWS".
result <- calculate(weather, model = "RCCD167L")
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
// Replace 'RCCD167L' with 'RCCD207' or 'RCC-NWS'.
const result = rcc.calculate(weather, 'RCCD167L');
console.log(result.status, result.wbgt_c);
```

The ES module embeds WebAssembly and includes TypeScript declarations.
[JavaScript API](js/README.md)

## SwiftPM

Add the `CRCCWBGT` product to your target in `Package.swift`.

```swift
// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "WeatherService",
    dependencies: [
        .package(url: "https://github.com/zyf0717/rccwbgt.git", from: "0.1.1"),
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
print(result.wbgt_c)  // about 28.86 °C
```

## Native C

Build and install the libraries from the repository root.

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/native --config Release --parallel
cmake --install build/native --config Release --prefix build/install
```

Set `CMAKE_PREFIX_PATH` to the install prefix when configuring your consumer.
Use `find_package(rccwbgt 0.1 CONFIG REQUIRED)` and link your target to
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

[Source builds](docs/build.md) · [Contributing](CONTRIBUTING.md) ·
[Release guide](docs/RELEASING.md)

Licensed under Apache-2.0. [License](LICENSE) · [Citation](CITATION.cff)
