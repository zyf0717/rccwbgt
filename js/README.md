# rccwbgt for JavaScript and TypeScript

`rccwbgt` estimates outdoor wet bulb globe temperature with the RCCD167L C
kernel compiled to WebAssembly. It provides ESM exports for Node.js 22+ and
modern browsers, and includes TypeScript declarations.

```js
import { createRCCWBGT } from 'rccwbgt';

const model = await createRCCWBGT();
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
const result = model.calculate(weather);
console.log(result.status, result.wbgt_c);
const results = model.calculate_batch([weather, weather]);
```

Initialize once and reuse the instance for synchronous calculations.
Nonfinite numeric inputs produce a per-row status and NaN temperatures.
[Input contract and model documentation](https://github.com/zyf0717/rccwbgt/blob/main/docs/model.md)
