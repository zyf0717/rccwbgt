# RCC models and input contract

Each estimator combines a Dimiceli globe temperature with a natural wet-bulb
temperature as specified in Table 5. All three use the Appendix B
psychrometric wet bulb and the Equation 1 weighting of 0.1 air, 0.2 globe,
and 0.7 natural wet-bulb temperature.
[RCC WP-25-001](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf)

| Model | Globe radiation term | Daytime convection coefficient | Natural wet bulb |
| --- | --- | ---: | --- |
| RCCD167L | Equation 4 in the Equation 3 solution | 0.167 | Equation 9 |
| RCCD207 | Equation 3 | 0.207 | Equation 9 |
| RCC-NWS | Equation 3 | 0.228 | Equation 8 |

RCC-NWS is the NWS estimator evaluated in Table 5, using station inputs and
the same solar partition as the other two models.

| Field | Required observation |
| --- | --- |
| `timestamp_utc_s` | Unix seconds in UTC at the observation instant or averaging midpoint. Fractional seconds are accepted. The solar model accepts 1800-01-01 inclusive through 2200-01-01 exclusive. |
| `latitude_deg_north` | Decimal degrees north, from −90 to 90. |
| `longitude_deg_east` | Decimal degrees east, from −180 to 180. |
| `air_temperature_c` | Dry-bulb air temperature in °C, above the saturation equation's singularity at −237.3 °C. |
| `relative_humidity_percent` | Relative humidity in percent, greater than zero and at most 100. |
| `pressure_hpa` | Positive station pressure in hPa. |
| `wind_speed_m_s` | Wind speed at exposure height in m/s. RCC-NWS accepts zero. RCCD167L and RCCD207 require positive wind. |
| `solar_w_m2` | Nonnegative global horizontal irradiance in W/m². |

Supply all eight fields as finite numbers. The observed air temperature is
also the psychrometric wet bulb at 100% RH. The globe calculation floors
wind at 1 m/s before converting to m/h for Equation 3. The natural wet bulb
uses the supplied wind in m/s.

## Solar and globe calculations

The U.S. Naval Observatory approximation provides geometric solar zenith
and Earth–Sun distance. Liljegren equations 13–14 estimate the direct-horizontal
fraction of global horizontal irradiance using top-of-atmosphere irradiance.
The relative irradiance is capped at 0.85 for the partition and the estimated
fraction at 0.9. Direct beam is zero when zenith is at least 89.5° or
irradiance is zero.
[USNO solar coordinates](https://aa.usno.navy.mil/faq/sun_approx) ·
[Liljegren et al. (2008)](https://doi.org/10.1080/15459620802310770)

The globe models use an emissivity of 0.95, ground albedo of 0.2, and the
Dimiceli constant `5.67e-8` in the published Celsius linearization. The
daytime convection coefficients apply below 87° geometric solar zenith.
At 87° and above, the kernel uses the nighttime coefficient of zero for all
three models.
[RCC WP-25-001, §3.1 and Table 5](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf#page=16) ·
[Dimiceli and Piltz](https://www.weather.gov/media/tsa/pdf/WBGTpaper2.pdf)

### Low irradiance and twilight

At any solar angle, the kernel treats a valid irradiance reading below
0.5 W/m² as zero for the solar partition, globe, and natural wet-bulb
calculations. This follows the RCC campaign's calculation procedure and
preserves the caller's measurement. Exactly 0.5 W/m² counts as measured
radiation.
[RCC WP-23-001, Appendix A, p. A-1](https://www.trmc.osd.mil/wiki/download/attachments/240255069/WP-23-001.pdf?api=v2#page=37)

At zenith ≥87° with irradiance ≥0.5 W/m², `rccwbgt` returns
`RCCWBGT_OUTSIDE_MODEL_DOMAIN` (4) and NaN for all four temperatures.
This is a package safeguard. The 2025 report switches off globe convection
at the day/night boundary. Its globe equation still admits solar heat gain,
so a genuine twilight reading can produce an extreme WBGT. For example,
with 29 °C air and 30 W/m² at the equatorial horizon test site, the
unguarded equations give 276–524 °C WBGT across the three models. Flagging
the row prevents a spurious daily maximum without replacing the measured
radiation with zero. Nighttime readings below 0.5 W/m² produce the usual
zero-irradiance estimate.
[RCC WP-25-001, §3.1, Equations 3–4](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf#page=15)

## ABI and status codes

The C scalar and batch APIs take an `int32_t` model selector first.
Use `RCCWBGT_MODEL_RCCD167L` (0), `RCCWBGT_MODEL_RCCD207` (1), or
`RCCWBGT_MODEL_RCC_NWS` (2). An unknown selector is a call error, including
for an empty batch.

The v1 C input struct contains eight doubles in the order above. The result
contains an `int32_t` status followed by `psychrometric_wet_bulb_c`,
`natural_wet_bulb_c`, `globe_temperature_c`, and `wbgt_c` as doubles with
the platform's native struct alignment.

| Code | Meaning |
| --- | --- |
| 0 | Successful call or observation. |
| 1 | Invalid C call, such as an unknown model or a null pointer for a nonempty batch. |
| 2 | Observation outside the input contract. |
| 3 | A temperature calculation is undefined or nonfinite. |
| 4 | Outside the model domain. Geometric solar zenith is ≥87° and measured irradiance is ≥0.5 W/m². |

The scalar C function returns the row status. The batch C function returns call
status and writes a status for every row in input order. Failed rows have NaN
in all four temperature fields. A zero-length batch with a valid model succeeds with null
pointers. Each call uses caller-owned input and output buffers.

## Numerical validation

The native suite checks the psychrometric wet bulb for all three models
against the published `TwNatlWS` routine on 21,571 distinct combinations
of air temperature, relative humidity, and station pressure. The absolute
tolerance is 1e-8 °C. Inputs cover the lwbgt baseline and a grid extending
from very dry air to saturation.
[Sweep inputs and reproduction instructions](../tests/APPENDIX_B.md) ·
[RCC WP-25-001, Appendix B](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf#page=37)

The fixed-sun test values use the independent 80-digit Decimal reference
calculation from HeatStressPy, with the Equation 3 coefficient set to 0.207
for RCCD207. The UTC station fixtures combine those reference equations
with a separate high-precision solar calculation. A separate set of
geometric zenith checks uses NREL SPA values computed with pvlib. The tests
compare all four temperatures against the fixed-sun and station references
with a tolerance of 1e-8 °C. This tolerance measures agreement between
calculations. The report provides field error statistics.
[HeatStressPy reference generator](https://github.com/zyf0717/HeatStressPy/blob/59d29dc0bb3132f733efc2e0e579e3591e3fa172/validation/generate_rcc_reference.py) ·
[NREL SPA](https://docs.nlr.gov/docs/fy08osti/34302.pdf)
