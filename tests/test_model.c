#include "model.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "%s\n", message);
        exit(EXIT_FAILURE);
    }
}

static void near(double actual, double expected, double tolerance, const char *message)
{
    if (!(fabs(actual - expected) < tolerance)) {
        fprintf(stderr, "%s: %.17g, expected %.17g\n", message, actual, expected);
        exit(EXIT_FAILURE);
    }
}

static void check_result(rccwbgt_output_v1 result, const double expected[4], const char *name)
{
    check(result.status == RCCWBGT_OK, name);
    near(result.psychrometric_wet_bulb_c, expected[0], 1e-8, name);
    near(result.natural_wet_bulb_c, expected[1], 1e-8, name);
    near(result.globe_temperature_c, expected[2], 1e-8, name);
    near(result.wbgt_c, expected[3], 1e-8, name);
}

static void check_stations(const char *path)
{
    FILE *file = fopen(path, "r");
    check(file != NULL, "could not open station fixtures");
    char line[512];
    check(fgets(line, sizeof line, file) != NULL, "missing fixture header");

    int count = 0;
    while (fgets(line, sizeof line, file)) {
        char name[80];
        rccwbgt_input_v1 input;
        rccwbgt_output_v1 result;
        double expected[4];
        const int fields = sscanf(line, "%79[^,],%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
            name, &input.timestamp_utc_s, &input.latitude_deg_north, &input.longitude_deg_east,
            &input.air_temperature_c, &input.relative_humidity_percent, &input.pressure_hpa,
            &input.wind_speed_m_s, &input.solar_w_m2, &expected[0], &expected[1], &expected[2],
            &expected[3]);
        check(fields == 13, "malformed station fixture");
        rccwbgt_calculate_v1(&input, &result);
        check_result(result, expected, name);
        ++count;
    }
    check(!ferror(file) && count > 0, "could not read station fixtures");
    fclose(file);
}

static void check_components(void)
{
    /* Independent 80-digit Decimal calculations with fixed sun inputs. */
    static const struct {
        rccwbgt_input_v1 input;
        double cosine;
        double fraction;
        double expected[4];
    } cases[] = {
        {{0, 0, 0, 32, 40, 900, 2, 800}, 1, 0.7,
         {21.214906808579345, 24.069017103563692, 43.195919145284166, 28.687495801551417}},
        {{0, 0, 0, 34, 82, 1008, 1.2, 720}, 0.5, 0.55,
         {31.195466572142905, 33.228970173190976, 53.127068701048164, 37.285692861443316}},
        {{0, 0, 0, 20, 100, 950, 3, 500}, 0.5, 0.5,
         {20, 21.270208836681209, 27.812698434241078, 22.451685872525062}},
        {{0, 0, 0, 27, 75, 1000, 1.5, 0}, -0.5, 0,
         {23.506325555302381, 23.905841103470573, 31.992905598915330, 25.832669892212467}},
        {{0, 0, 0, 30, 30, 1010, 0.05, 900}, 1, 0.75,
         {17.894114826987270, 23.091356146721421, 48.270772874050601, 28.818103877515115}},
        {{0, 0, 0, 8, 88, 1030, 7, 120}, 0.5, 0.2,
         {7.0556844927762069, 7.4865942361924551, 9.1517284287222836, 7.8709616510791753}},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        rccwbgt_output_v1 result;
        rccwbgt_from_solar(&cases[i].input, cases[i].cosine, cases[i].fraction, &result);
        check_result(result, cases[i].expected, "fixed-sun RCCD167L reference");
    }
}

static void check_solar(void)
{
    const double degrees = 0.017453292519943295;
    /* Geometric zenith from the NREL SPA ephemeris via pvlib. */
    static const struct {
        rccwbgt_input_v1 input;
        double zenith;
    } cases[] = {
        {{1710914400, 12.9716, 77.5946, 0, 0, 0, 0, 0}, 19.147918790},
        {{1709208000, 0, 0, 0, 0, 0, 0, 0}, 8.271657146},
        {{1718992800, 64.1466, -21.9426, 0, 0, 0, 0, 0}, 59.297467755},
        {{1710914700, 0, 0, 0, 0, 0, 0, 0}, 90.597922272},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        const rccwbgt_solar_position sun = rccwbgt_sun(&cases[i].input);
        near(acos(sun.cosine_zenith) / degrees, cases[i].zenith, 0.03, "solar zenith");
    }

    /* NREL SPA Appendix A.5 worked example, 2003-10-17 19:30:30 UTC. */
    const rccwbgt_input_v1 nrel = {1066419030, 39.742476, -105.1786, 0, 0, 0, 0, 0};
    rccwbgt_solar_position sun = rccwbgt_sun(&nrel);
    near(sun.distance_au, 0.9965422974, 0.0002, "Earth-Sun distance");

    sun = (rccwbgt_solar_position){cos(89.5 * degrees), 1.0};
    check(rccwbgt_direct_fraction(100, sun) == 0.0, "89.5 degrees belongs to diffuse-only");
    sun.cosine_zenith = cos(89.499 * degrees);
    near(rccwbgt_direct_fraction(100, sun), 0.9, 1e-15, "direct fraction capped");
    check(rccwbgt_direct_fraction(0, sun) == 0.0, "zero irradiance has zero direct fraction");

    const rccwbgt_input_v1 weather = {0, 0, 0, 27, 75, 1000, 0.5, 0};
    rccwbgt_output_v1 day;
    rccwbgt_output_v1 night;
    rccwbgt_from_solar(&weather, cos(86.999 * degrees), 0, &day);
    rccwbgt_from_solar(&weather, cos(87.0 * degrees), 0, &night);
    near(night.globe_temperature_c, 31.992905598915330, 1e-8, "87 degrees belongs to night");
    check(day.globe_temperature_c < night.globe_temperature_c, "day globe uses convection");

    rccwbgt_input_v1 faster = weather;
    faster.wind_speed_m_s = 1.0;
    rccwbgt_from_solar(&faster, cos(86.999 * degrees), 0, &night);
    check(day.globe_temperature_c == night.globe_temperature_c, "globe wind floor");
    check(day.natural_wet_bulb_c > night.natural_wet_bulb_c, "RCCNL uses actual wind");
}

static void check_invalid(rccwbgt_output_v1 output, int32_t status)
{
    check(output.status == status, "unexpected status");
    check(isnan(output.psychrometric_wet_bulb_c) && isnan(output.natural_wet_bulb_c)
        && isnan(output.globe_temperature_c) && isnan(output.wbgt_c), "invalid outputs must be NaN");
}

static void check_api(void)
{
    const rccwbgt_input_v1 valid = {1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800};
    rccwbgt_input_v1 inputs[] = {valid, valid, valid, valid, valid, valid, valid, valid, valid, valid};
    inputs[1].wind_speed_m_s = 0.0;
    inputs[2].air_temperature_c = -237.3;
    inputs[3].pressure_hpa = INFINITY;
    inputs[4].relative_humidity_percent = 0.0;
    inputs[5].solar_w_m2 = -1.0;
    inputs[6].latitude_deg_north = NAN;
    inputs[7].timestamp_utc_s = 7258118400.0;
    inputs[8].solar_w_m2 = DBL_MAX;
    inputs[9].air_temperature_c = 34.0;
    rccwbgt_output_v1 outputs[sizeof inputs / sizeof inputs[0]];
    check(rccwbgt_calculate_batch_v1(inputs, outputs, sizeof inputs / sizeof inputs[0])
        == RCCWBGT_OK, "mixed batch call");
    for (int i = 1; i <= 7; ++i) {
        check_invalid(outputs[i], RCCWBGT_INVALID_INPUT);
    }
    check_invalid(outputs[8], RCCWBGT_NUMERIC_ERROR);
    rccwbgt_output_v1 single;
    check(rccwbgt_calculate_v1(&valid, &single) == RCCWBGT_OK, "scalar call");
    const double expected[] = {single.psychrometric_wet_bulb_c, single.natural_wet_bulb_c,
                               single.globe_temperature_c, single.wbgt_c};
    check_result(outputs[0], expected, "batch/scalar parity");
    check(outputs[9].status == RCCWBGT_OK && outputs[9].wbgt_c > single.wbgt_c, "batch order");
    check(rccwbgt_calculate_batch_v1(NULL, NULL, 0) == RCCWBGT_OK, "empty batch");
    check(rccwbgt_calculate_batch_v1(NULL, NULL, 1) == RCCWBGT_INVALID_ARGUMENT, "bad batch call");
    check(rccwbgt_calculate_v1(&valid, NULL) == RCCWBGT_INVALID_ARGUMENT, "missing output");
    check(rccwbgt_calculate_v1(NULL, &single) == RCCWBGT_INVALID_ARGUMENT, "missing input");
    check_invalid(single, RCCWBGT_INVALID_ARGUMENT);
}

int main(int argc, char **argv)
{
    check(argc == 2, "expected a path to station.csv");
    check_components();
    check_solar();
    check_stations(argv[1]);
    check_api();
    return EXIT_SUCCESS;
}
