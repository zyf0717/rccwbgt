#![doc = include_str!("../docs/rust.md")]

use std::mem::MaybeUninit;

/// RCC WP-25-001 outdoor WBGT estimator.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(i32)]
pub enum Model {
    /// RCCD167L, with the Equation 4 globe radiation term.
    Rccd167L = 0,
    /// RCCD207, with the Equation 3 globe radiation term.
    Rccd207 = 1,
    /// RCC-NWS, which also accepts calm wind.
    RccNws = 2,
}

/// One station observation. All eight fields must be finite.
#[derive(Clone, Copy, Debug, PartialEq)]
#[repr(C)]
pub struct Input {
    /// UTC Unix seconds at the observation instant or averaging midpoint, years 1800–2199.
    pub timestamp_utc_s: f64,
    /// Latitude in degrees north, from −90 to 90.
    pub latitude_deg_north: f64,
    /// Longitude in degrees east, from −180 to 180.
    pub longitude_deg_east: f64,
    /// Dry-bulb air temperature in °C, above −237.3.
    pub air_temperature_c: f64,
    /// Relative humidity in percent, greater than zero and at most 100.
    pub relative_humidity_percent: f64,
    /// Positive station pressure in hPa.
    pub pressure_hpa: f64,
    /// Nonnegative wind speed at exposure height in m/s. Only RCC-NWS accepts zero.
    pub wind_speed_m_s: f64,
    /// Nonnegative global horizontal irradiance in W/m².
    pub solar_w_m2: f64,
}

/// Observation status from the v1 C API.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(transparent)]
pub struct Status(i32);

impl Status {
    /// All four temperatures are valid.
    pub const OK: Self = Self(0);
    /// A field is nonfinite or outside its allowed range.
    pub const INVALID_INPUT: Self = Self(2);
    /// A temperature calculation is undefined or nonfinite.
    pub const NUMERIC_ERROR: Self = Self(3);
    /// Solar zenith is at least 87° with irradiance at least 0.5 W/m².
    pub const OUTSIDE_MODEL_DOMAIN: Self = Self(4);

    /// Numeric status code shared with the other bindings.
    pub const fn code(self) -> i32 {
        self.0
    }
}

/// Temperatures in °C. All four fields are NaN when the status is not [`Status::OK`].
#[derive(Clone, Copy, Debug, PartialEq)]
#[repr(C)]
pub struct Output {
    /// Status of this observation, independent of other rows in a batch.
    pub status: Status,
    /// Psychrometric wet-bulb temperature.
    pub psychrometric_wet_bulb_c: f64,
    /// Natural wet-bulb temperature.
    pub natural_wet_bulb_c: f64,
    /// Globe temperature.
    pub globe_temperature_c: f64,
    /// Outdoor wet-bulb globe temperature.
    pub wbgt_c: f64,
}

unsafe extern "C" {
    fn rccwbgt_calculate_v1(model: i32, input: *const Input, output: *mut Output) -> i32;
    fn rccwbgt_calculate_batch_v1(
        model: i32,
        inputs: *const Input,
        outputs: *mut Output,
        count: usize,
    ) -> i32;
}

/// Calculate WBGT and component temperatures for one station observation.
#[must_use]
pub fn calculate(model: Model, input: &Input) -> Output {
    let mut output = MaybeUninit::uninit();
    // SAFETY: The v1 function writes every field for a non-null output, even on row failure.
    unsafe {
        rccwbgt_calculate_v1(model as i32, input, output.as_mut_ptr());
        output.assume_init()
    }
}

/// Calculate a batch in input order. Each row has its own [`Status`].
#[must_use]
pub fn calculate_batch(model: Model, inputs: &[Input]) -> Vec<Output> {
    let mut outputs = Vec::with_capacity(inputs.len());
    // SAFETY: The separate buffers cover the same count. A successful v1 call
    // initializes every output, including failed rows, before we expose the slice.
    unsafe {
        let status = rccwbgt_calculate_batch_v1(
            model as i32,
            inputs.as_ptr(),
            outputs.as_mut_ptr(),
            inputs.len(),
        );
        assert_eq!(status, 0, "rccwbgt batch call failed");
        outputs.set_len(inputs.len());
    }
    outputs
}
