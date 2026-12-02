import createKernel from './kernel.mjs';

const inputFields = [
  'timestamp_utc_s', 'latitude_deg_north', 'longitude_deg_east', 'air_temperature_c',
  'relative_humidity_percent', 'pressure_hpa', 'wind_speed_m_s', 'solar_w_m2',
];

const models = new Map([['RCCD167L', 0], ['RCCD207', 1], ['RCC-NWS', 2]]);

function modelId(model) {
  const id = models.get(model);
  if (id === undefined) throw new RangeError('model must be RCCD167L, RCCD207, or RCC-NWS');
  return id;
}

export async function createRCCWBGT() {
  const kernel = await createKernel();

  function calculateRow(id, input) {
    const values = inputFields.map((field) => {
      const value = input?.[field];
      if (typeof value !== 'number') throw new TypeError(field + ' must be a number');
      return value;
    });
    const address = kernel._rccwbgt_wasm_calculate(id, ...values);
    const start = address / Float64Array.BYTES_PER_ELEMENT;
    const [status, psychrometric_wet_bulb_c, natural_wet_bulb_c, globe_temperature_c, wbgt_c] =
      kernel.HEAPF64.subarray(start, start + 5);
    return { status, psychrometric_wet_bulb_c, natural_wet_bulb_c, globe_temperature_c, wbgt_c };
  }

  return {
    calculate(input, model = 'RCCD167L') {
      return calculateRow(modelId(model), input);
    },
    calculate_batch(inputs, model = 'RCCD167L') {
      const id = modelId(model);
      if (typeof inputs?.[Symbol.iterator] !== 'function') {
        throw new TypeError('inputs must be iterable');
      }
      return Array.from(inputs, (input) => calculateRow(id, input));
    },
  };
}
