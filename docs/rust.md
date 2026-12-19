# rccwbgt for Rust

Estimate outdoor wet-bulb globe temperature (WBGT) from weather station
observations using RCCD167L, RCCD207 or RCC-NWS. Cargo builds the bundled
C11 kernel with the target C compiler. No separate library installation
or CMake configuration is required.

For a published release, run `cargo add rccwbgt` in your project. For a
local checkout, use `cargo add rccwbgt --path /path/to/rccwbgt`.

```rust
use rccwbgt::{Input, Model, Status, calculate, calculate_batch};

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
assert!((result.wbgt_c - 28.86390554314143).abs() < 1e-8);

let missing = Input { wind_speed_m_s: f64::NAN, ..weather };
let rows = calculate_batch(Model::Rccd167L, &[weather, missing]);
assert_eq!(rows[0], result);
assert_eq!(rows[1].status, Status::INVALID_INPUT);
assert!(rows[1].wbgt_c.is_nan());
```

Select `Model::Rccd167L`, `Model::Rccd207` or `Model::RccNws` for each call.
The batch function returns one output per input in order. Check each row's
status before using its temperatures. Failed rows contain four NaNs.
[Input units, model assumptions and status codes](https://github.com/zyf0717/rccwbgt/blob/main/docs/model.md)
