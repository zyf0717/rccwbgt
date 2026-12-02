import createKernel from './kernel.mjs';

const inputFields = [
  'timestamp_utc_s', 'latitude_deg_north', 'longitude_deg_east', 'air_temperature_c',
  'relative_humidity_percent', 'pressure_hpa', 'wind_speed_m_s', 'solar_w_m2',
];

export async function createRCCWBGT() {
  const kernel = await createKernel();

  function calculate(input) {
    const values = inputFields.map((field) => {
      const value = input?.[field];
      if (typeof value !== 'number') throw new TypeError(field + ' must be a number');
      return value;
    });
    const address = kernel._rccwbgt_wasm_calculate(...values);
    const start = address / Float64Array.BYTES_PER_ELEMENT;
    const [status, psychrometric_wet_bulb_c, natural_wet_bulb_c, globe_temperature_c, wbgt_c] =
      kernel.HEAPF64.subarray(start, start + 5);
    return { status, psychrometric_wet_bulb_c, natural_wet_bulb_c, globe_temperature_c, wbgt_c };
  }

  return {
    calculate,
    calculate_batch(inputs) {
      if (typeof inputs?.[Symbol.iterator] !== 'function') {
        throw new TypeError('inputs must be iterable');
      }
      return Array.from(inputs, calculate);
    },
  };
}
