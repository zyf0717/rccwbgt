export interface Input {
  timestamp_utc_s: number;
  latitude_deg_north: number;
  longitude_deg_east: number;
  air_temperature_c: number;
  relative_humidity_percent: number;
  pressure_hpa: number;
  wind_speed_m_s: number;
  solar_w_m2: number;
}

export interface Result {
  status: 0 | 2 | 3 | 4;
  psychrometric_wet_bulb_c: number;
  natural_wet_bulb_c: number;
  globe_temperature_c: number;
  wbgt_c: number;
}

export type Model = 'RCCD167L' | 'RCCD207' | 'RCC-NWS';

export interface RCCWBGT {
  calculate(input: Input, model?: Model): Result;
  calculate_batch(inputs: Iterable<Input>, model?: Model): Result[];
}

export function createRCCWBGT(): Promise<RCCWBGT>;
