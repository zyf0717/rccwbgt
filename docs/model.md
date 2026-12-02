# RCCD167L model and input contract

RCCD167L is the outdoor WBGT estimator in Table 5 of RCC WP-25-001. The C
implementation evaluates the NWS psychrometric wet bulb from Appendix B,
the RCCNL natural wet bulb from Equation 9, and the Dim167L globe from
Equations 3–4. Equation 1 then weights air, globe, and natural wet bulb
temperatures by 0.1, 0.2, and 0.7, respectively.
[RCC WP-25-001](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf)

| Field | Required observation |
| --- | --- |
| `timestamp_utc_s` | Unix seconds in UTC at the observation instant or averaging midpoint. Fractional seconds are accepted. The solar model accepts 1800-01-01 inclusive through 2200-01-01 exclusive. |
| `latitude_deg_north` | Decimal degrees north, from −90 to 90. |
| `longitude_deg_east` | Decimal degrees east, from −180 to 180. |
| `air_temperature_c` | Dry-bulb air temperature in °C, above the saturation equation's singularity at −237.3 °C. |
| `relative_humidity_percent` | Relative humidity in percent, greater than zero and at most 100. |
| `pressure_hpa` | Positive station pressure in hPa. |
| `wind_speed_m_s` | Positive wind speed at the exposure height in m/s. |
| `solar_w_m2` | Nonnegative global horizontal irradiance in W/m². |

Supply all eight fields as finite numbers. The observed air temperature is
also the psychrometric wet bulb at 100% RH. The globe calculation floors
wind at 1 m/s before converting to m/h for Equation 3. Equation 9 uses the
supplied wind speed and is undefined in calm conditions.

## Solar and globe calculations

The U.S. Naval Observatory approximation provides geometric solar zenith
and Earth–Sun distance. Liljegren equations 13–14 estimate the direct-horizontal
fraction of global horizontal irradiance using top-of-atmosphere irradiance.
The relative irradiance is capped at 0.85 for the partition and the estimated
fraction at 0.9. Direct beam is zero when zenith is at least 89.5° or
irradiance is zero.
[USNO solar coordinates](https://aa.usno.navy.mil/faq/sun_approx) ·
[Liljegren et al. (2008)](https://doi.org/10.1080/15459620802310770)

Dim167L uses a globe emissivity of 0.95, ground albedo of 0.2, and the
Dimiceli constant `5.67e-8` in the published Celsius linearization. The
convection coefficient is 0.167 below 87° zenith and zero from 87° onward.
The supplied irradiance drives both the globe and natural wet bulb.
With convection set to zero, even modest positive irradiance near the horizon
can yield an unrealistically high globe estimate.
[RCC WP-25-001, §§3.1, 3.2 and 4](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf) ·
[Dimiceli and Piltz](https://www.weather.gov/media/tsa/pdf/WBGTpaper2.pdf)

## ABI and status codes

The v1 C input struct contains eight doubles in the order above. The result
contains an `int32_t` status followed by `psychrometric_wet_bulb_c`,
`natural_wet_bulb_c`, `globe_temperature_c`, and `wbgt_c` as doubles with
the platform's native struct alignment.

| Code | Meaning |
| --- | --- |
| 0 | Successful call or observation. |
| 1 | Invalid C call, such as a null pointer for a nonempty batch. |
| 2 | Observation outside the input contract. |
| 3 | A temperature calculation is undefined or nonfinite. |

The scalar C function returns the row status. The batch C function returns call
status and writes a status for every row in input order. Failed rows have NaN
in all four temperature fields. A zero-length batch succeeds with null
pointers. Each call uses caller-owned input and output buffers.

## Numerical validation

The fixed-sun component values are from the independent 80-digit Decimal
fixtures in HeatStressPy. The UTC station fixtures combine those reference
equations with a separate high-precision solar calculation. A separate set of
geometric zenith checks uses NREL SPA values computed with pvlib. The tests
compare all four temperatures against the fixed-sun and station references
with a tolerance of 1e-8 °C. This tolerance measures agreement between
calculations. The report provides field error statistics.
[HeatStressPy reference generator](https://github.com/zyf0717/HeatStressPy/blob/59d29dc0bb3132f733efc2e0e579e3591e3fa172/validation/generate_rcc_reference.py) ·
[NREL SPA](https://docs.nlr.gov/docs/fy08osti/34302.pdf)
