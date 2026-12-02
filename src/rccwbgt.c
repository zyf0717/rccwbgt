#include "model.h"

#include <math.h>

static const double radians_per_degree = 0.017453292519943295;
static const double kelvin_offset = 273.15;

/* USNO approximate solar coordinates. The equation of time converts mean
 * solar time to apparent solar time. East longitude advances local time. */
rccwbgt_solar_position rccwbgt_sun(const rccwbgt_input_v1 *input)
{
    const double utc_days = input->timestamp_utc_s / 86400.0;
    const double days_since_j2000 = (input->timestamp_utc_s - 946728000.0) / 86400.0;
    const double anomaly = (357.529 + 0.98560028 * days_since_j2000) * radians_per_degree;
    const double mean_longitude = (280.459 + 0.98564736 * days_since_j2000) * radians_per_degree;
    const double ecliptic_longitude = mean_longitude
        + (1.915 * sin(anomaly) + 0.020 * sin(2.0 * anomaly)) * radians_per_degree;
    const double obliquity = (23.439 - 0.00000036 * days_since_j2000) * radians_per_degree;
    const double right_ascension = atan2(cos(obliquity) * sin(ecliptic_longitude),
                                         cos(ecliptic_longitude));
    const double declination = asin(sin(obliquity) * sin(ecliptic_longitude));
    const double equation_of_time = remainder(mean_longitude - right_ascension,
                                               360.0 * radians_per_degree);
    const double hour_angle = (360.0 * (utc_days - floor(utc_days) - 0.5)
                               + input->longitude_deg_east) * radians_per_degree
        + equation_of_time;
    const double latitude = input->latitude_deg_north * radians_per_degree;
    const double cosine_zenith = sin(latitude) * sin(declination)
        + cos(latitude) * cos(declination) * cos(hour_angle);

    return (rccwbgt_solar_position){
        fmax(-1.0, fmin(1.0, cosine_zenith)),
        1.00014 - 0.01671 * cos(anomaly) - 0.00014 * cos(2.0 * anomaly)
    };
}

/* Liljegren et al. (2008), equations 13–14 and direct-fraction bounds. */
double rccwbgt_direct_fraction(double solar_w_m2, rccwbgt_solar_position sun)
{
    if (solar_w_m2 == 0.0 || sun.cosine_zenith <= cos(89.5 * radians_per_degree)) {
        return 0.0;
    }
    const double top_of_atmosphere =
        1367.0 * sun.cosine_zenith / (sun.distance_au * sun.distance_au);
    const double clearness = fmin(solar_w_m2 / top_of_atmosphere, 0.85);
    return clearness > 0.0 ? fmin(exp(3.0 - 1.34 * clearness - 1.65 / clearness), 0.9) : 0.0;
}

/* Liquid-water vapor pressure in hPa, RCC WP-25-001 Appendix B. */
static double vapor_pressure(double air_c, double humidity_percent)
{
    return (humidity_percent / 100.0) * 1.004 * 6.1121
        * exp(17.502 * air_c / (air_c + 240.97));
}

/* Appendix B uses a separate saturation formula for the wet-bulb solve. */
static double wet_bulb_saturation(double temperature_c)
{
    return 6.11 * pow(10.0, 7.5 * temperature_c / (temperature_c + 237.3));
}

static double psychrometric_wet_bulb(double air_c, double humidity_percent,
                                     double pressure_hpa, double vapor_hpa)
{
    if (humidity_percent == 100.0) {
        return air_c;
    }

    const double log_vapor = log(vapor_hpa / (1.004 * 6.1121));
    const double dew_c = 240.97 * log_vapor / (17.502 - log_vapor);
    if (!(dew_c > -237.3)) {
        return NAN;
    }

    const double psychrometric_factor = 0.0006355 * pressure_hpa;
    const double saturation_at_dew = wet_bulb_saturation(dew_c);
    double wet_c = air_c;
    if (air_c != dew_c) {
        const double saturation_slope =
            (wet_bulb_saturation(air_c) - saturation_at_dew) / (air_c - dew_c);
        wet_c = (air_c * psychrometric_factor + dew_c * saturation_slope)
            / (psychrometric_factor + saturation_slope);
    }

    /* The NWS algorithm in Appendix B specifies five Newton updates. */
    for (int iteration = 0; iteration < 5; ++iteration) {
        const double wet_k = wet_c + kelvin_offset;
        const double saturation_at_wet = wet_bulb_saturation(wet_c);
        const double residual = psychrometric_factor * (air_c - wet_c)
            - (saturation_at_wet - saturation_at_dew);
        const double derivative = saturation_at_wet * (0.0091 - 6106.4 / (wet_k * wet_k))
            - psychrometric_factor;
        wet_c = (wet_k - residual / derivative) - kelvin_offset;
    }
    return wet_c;
}

/* RCCNL, RCC WP-25-001 equation 9. Wind is in m/s. */
static double rccnl_wet_bulb(double air_c, double wet_c, double solar_w_m2, double wind_m_s)
{
    const double depression = air_c - wet_c;
    const double forcing = -3e-6 * solar_w_m2 * solar_w_m2
        + 0.0046 * solar_w_m2 + 0.135 * depression;
    return wet_c + forcing / pow(wind_m_s, 0.15) - 0.0443;
}

/* RCC-NWS, RCC WP-25-001 equation 8. Wind is in m/s. */
static double nws_wet_bulb(double air_c, double wet_c, double solar_w_m2, double wind_m_s)
{
    return wet_c + 0.001651 * solar_w_m2 - 0.09555 * wind_m_s
        + 0.13235 * (air_c - wet_c) + 0.20249;
}

/* Dimiceli globe linearization, RCC WP-25-001 equations 3–4 and Table 5. */
static double globe_temperature(rccwbgt_model model, double air_c, double vapor_hpa,
                                double solar_w_m2, double wind_m_s,
                                double cosine_zenith, double direct_fraction, int daytime)
{
    const double sigma = 5.67e-8;
    const double air_emissivity = 0.575 * pow(vapor_hpa, 1.0 / 7.0);
    const double globe_emissivity = 0.95;
    const double surface_albedo = 0.2;
    const double direct_gain = direct_fraction == 0.0
        ? 0.0 : direct_fraction / (4.0 * sigma * cosine_zenith);
    const double diffuse_fraction = 1.0 - direct_fraction;
    const double air_c_fourth = pow(air_c, 4.0);
    double diffuse_gain;
    double longwave;
    double h_day;
    if (model == RCCWBGT_MODEL_RCCD167L) {
        /* Equation 4 replaces the diffuse and longwave terms of equation 3. */
        diffuse_gain = (diffuse_fraction + surface_albedo) / (2.0 * sigma);
        longwave = 0.5 * (1.0 + air_emissivity) * air_c_fourth;
        h_day = 0.167;
    } else {
        diffuse_gain = (1.0 + surface_albedo) * diffuse_fraction / sigma;
        longwave = air_emissivity * air_c_fourth;
        h_day = model == RCCWBGT_MODEL_RCCD207 ? 0.207 : 0.228;
    }
    const double radiative_gain = solar_w_m2 * (direct_gain + diffuse_gain) + longwave;

    double convection = 0.0;
    if (daytime) {
        const double wind_m_h = fmax(1.0, wind_m_s) * 3600.0;
        convection = h_day * pow(wind_m_h, 0.58) / (globe_emissivity * sigma);
    }
    return (radiative_gain + convection * air_c + 7680000.0) / (convection + 256000.0);
}

static int32_t fail(rccwbgt_output_v1 *output, int32_t status)
{
    *output = (rccwbgt_output_v1){status, NAN, NAN, NAN, NAN};
    return status;
}

int32_t rccwbgt_from_solar(rccwbgt_model model, const rccwbgt_input_v1 *input,
                          double cosine_zenith, double direct_fraction,
                          rccwbgt_output_v1 *output)
{
    const int daytime = cosine_zenith > cos(87.0 * radians_per_degree);
    /* With zero nighttime convection, positive irradiance can yield extreme globe temperatures. */
    if (!daytime && input->solar_w_m2 > 0.0) {
        return fail(output, RCCWBGT_OUTSIDE_MODEL_DOMAIN);
    }
    const double air_c = input->air_temperature_c;
    const double vapor_hpa = vapor_pressure(air_c, input->relative_humidity_percent);
    const double wet_c = psychrometric_wet_bulb(air_c, input->relative_humidity_percent,
                                               input->pressure_hpa, vapor_hpa);
    const double natural_c = model == RCCWBGT_MODEL_RCC_NWS
        ? nws_wet_bulb(air_c, wet_c, input->solar_w_m2, input->wind_speed_m_s)
        : rccnl_wet_bulb(air_c, wet_c, input->solar_w_m2, input->wind_speed_m_s);
    const double globe_c = globe_temperature(model, air_c, vapor_hpa, input->solar_w_m2,
                                             input->wind_speed_m_s, cosine_zenith, direct_fraction, daytime);
    /* RCC WP-25-001 equation 1 and Table 5. */
    const double wbgt_c = 0.1 * air_c + 0.2 * globe_c + 0.7 * natural_c;
    if (!isfinite(wet_c) || !isfinite(natural_c) || !isfinite(globe_c) || !isfinite(wbgt_c)) {
        return fail(output, RCCWBGT_NUMERIC_ERROR);
    }
    *output = (rccwbgt_output_v1){RCCWBGT_OK, wet_c, natural_c, globe_c, wbgt_c};
    return RCCWBGT_OK;
}

static int valid_model(rccwbgt_model model)
{
    return model == RCCWBGT_MODEL_RCCD167L || model == RCCWBGT_MODEL_RCCD207
        || model == RCCWBGT_MODEL_RCC_NWS;
}

static int valid_input(rccwbgt_model model, const rccwbgt_input_v1 *input)
{
    const double wind_m_s = input->wind_speed_m_s;
    const int valid_wind = isfinite(wind_m_s)
        && (model == RCCWBGT_MODEL_RCC_NWS ? wind_m_s >= 0.0 : wind_m_s > 0.0);
    /* The USNO approximation covers 1800–2199. Range checks also reject NaNs. */
    return input->timestamp_utc_s >= -5364662400.0 && input->timestamp_utc_s < 7258118400.0
        && fabs(input->latitude_deg_north) <= 90.0
        && fabs(input->longitude_deg_east) <= 180.0
        && isfinite(input->air_temperature_c) && input->air_temperature_c > -237.3
        && input->relative_humidity_percent > 0.0 && input->relative_humidity_percent <= 100.0
        && isfinite(input->pressure_hpa) && input->pressure_hpa > 0.0
        && valid_wind
        && isfinite(input->solar_w_m2) && input->solar_w_m2 >= 0.0;
}

static int32_t calculate_row(rccwbgt_model model, rccwbgt_input_v1 input,
                             rccwbgt_output_v1 *output)
{
    if (!valid_input(model, &input)) {
        return fail(output, RCCWBGT_INVALID_INPUT);
    }
    /* RCC WP-23-001 Appendix A applies this threshold only to the calculation. */
    if (input.solar_w_m2 < 0.5) {
        input.solar_w_m2 = 0.0;
    }
    const rccwbgt_solar_position sun = rccwbgt_sun(&input);
    const double direct_fraction = rccwbgt_direct_fraction(input.solar_w_m2, sun);
    return rccwbgt_from_solar(model, &input, sun.cosine_zenith, direct_fraction, output);
}

int32_t rccwbgt_calculate_v1(
    rccwbgt_model model, const rccwbgt_input_v1 *input, rccwbgt_output_v1 *output)
{
    if (output == NULL) {
        return RCCWBGT_INVALID_ARGUMENT;
    }
    if (input == NULL || !valid_model(model)) {
        return fail(output, RCCWBGT_INVALID_ARGUMENT);
    }
    return calculate_row(model, *input, output);
}

int32_t rccwbgt_calculate_batch_v1(
    rccwbgt_model model, const rccwbgt_input_v1 *inputs, rccwbgt_output_v1 *outputs, size_t count)
{
    if (!valid_model(model) || (count > 0 && (inputs == NULL || outputs == NULL))) {
        return RCCWBGT_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < count; ++i) {
        calculate_row(model, inputs[i], &outputs[i]);
    }
    return RCCWBGT_OK;
}
