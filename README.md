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

Install the optional NumPy extra from a source checkout with
`python -m pip install '.[numpy]'`. Pass every `Input` field by name as a
real-valued scalar or a broadcastable array.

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

[Source builds](docs/build.md) · [SwiftPM](docs/build.md#swiftpm) ·
[Native C](docs/build.md#native-c) · [Contributing](CONTRIBUTING.md) ·
[Release guide](docs/RELEASING.md)

Licensed under Apache-2.0. [License](LICENSE) · [Citation](CITATION.cff)
