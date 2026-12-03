#include "model.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const rccwbgt_model models[] = {
    RCCWBGT_MODEL_RCCD167L, RCCWBGT_MODEL_RCCD207, RCCWBGT_MODEL_RCC_NWS
};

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

static void check_appendix_b(const char *path)
{
    FILE *file = fopen(path, "r");
    check(file != NULL, "cannot open Appendix B fixture");
    char line[256];
    check(fgets(line, sizeof line, file) != NULL, "missing Appendix B header");

    unsigned rows = 0;
    double max_error = 0.0;
    while (fgets(line, sizeof line, file)) {
        rccwbgt_input_v1 input = {.wind_speed_m_s = 2.0};
        double expected;
        check(sscanf(line, "%lf,%lf,%lf,%lf", &input.air_temperature_c,
                     &input.relative_humidity_percent, &input.pressure_hpa, &expected) == 4,
              "invalid Appendix B fixture row");
        ++rows;
        for (size_t i = 0; i < sizeof models / sizeof models[0]; ++i) {
            rccwbgt_output_v1 result;
            int status = rccwbgt_calculate_v1(models[i], &input, &result);
            double error = fabs(result.psychrometric_wet_bulb_c - expected);
            if (status != RCCWBGT_OK || !(error <= 1e-8)) {
                fprintf(stderr, "Appendix B row %u, model %d (%.17g C, %.17g %%RH, %.17g hPa): "
                        "status %d, got %.17g C, expected %.17g C\n", rows, (int)models[i],
                        input.air_temperature_c, input.relative_humidity_percent,
                        input.pressure_hpa, status, result.psychrometric_wet_bulb_c, expected);
                exit(EXIT_FAILURE);
            }
            max_error = fmax(max_error, error);
        }
    }
    check(rows == 21571 && !ferror(file), "incomplete Appendix B sweep");
    fclose(file);
    printf("Appendix B: %u cases, maximum absolute error %.3g C\n", rows, max_error);
}

static void check_components(void)
{
    /* Independent 80-digit Decimal calculations with fixed sun inputs. */
    static const struct {
        rccwbgt_input_v1 input;
        double cosine;
        double fraction;
        double expected[3][4];
    } cases[] = {
        /* temperate_overhead */
        {{0, 0, 0, 32, 40, 900, 2, 800}, 1, 0.7,
         {
             {21.214906808579345, 24.069017103563692, 43.195919145284166, 28.687495801551417},
             {21.214906808579345, 24.069017103563692, 43.371037400840098, 28.722519452662604},
             {21.214906808579345, 23.974503892463869, 42.324071692177681, 28.446967063160244},
         }},
        /* humid_sixty */
        {{0, 0, 0, 34, 82, 1008, 1.2, 720}, 0.5, 0.55,
         {
             {31.195466572142905, 33.228970173190976, 53.127068701048164, 37.285692861443316},
             {31.195466572142905, 33.228970173190976, 54.962829452283492, 37.652845011690381},
             {31.195466572142905, 32.843196571319792, 53.032951523114139, 36.996827904546682},
         }},
        /* saturated_sixty */
        {{0, 0, 0, 20, 100, 950, 3, 500}, 0.5, 0.5,
         {
             {20.000000000000000, 21.270208836681209, 27.812698434241078, 22.451685872525062},
             {20.000000000000000, 21.270208836681209, 28.928544552289376, 22.674855096134722},
             {20.000000000000000, 20.741340000000000, 28.106406205977175, 22.140219241195435},
         }},
        /* night_zero */
        {{0, 0, 0, 27, 75, 1000, 1.5, 0}, -0.5, 0,
         {
             {23.506325555302381, 23.905841103470573, 31.992905598915330, 25.832669892212467},
             {23.506325555302381, 23.905841103470573, 31.909869791580660, 25.816062730745533},
             {23.506325555302381, 24.027878368058111, 31.909869791580660, 25.901488815956810},
         }},
        /* near_calm_overhead */
        {{0, 0, 0, 30, 30, 1010, 0.05, 900}, 1, 0.75,
         {
             {17.894114826987270, 23.091356146721421, 48.270772874050601, 28.818103877515115},
             {17.894114826987270, 23.091356146721421, 47.422167537037824, 28.648382810112559},
             {17.894114826987270, 21.179941229635505, 45.818333894819567, 26.989625639708767},
         }},
        /* cool_sixty */
        {{0, 0, 0, 8, 88, 1030, 7, 120}, 0.5, 0.2,
         {
             {7.0556844927762069, 7.4865942361924551, 9.1517284287222836, 7.8709616510791753},
             {7.0556844927762069, 7.4865942361924551, 9.6384628782221188, 7.9683085409791423},
             {7.0556844927762069, 6.9124246501572759, 9.4875773769481573, 7.5362127304997246},
         }},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        for (size_t j = 0; j < sizeof models / sizeof models[0]; ++j) {
            rccwbgt_output_v1 result;
            rccwbgt_from_solar(models[j], &cases[i].input, cases[i].cosine, cases[i].fraction, &result);
            check_result(result, cases[i].expected[j], "fixed-sun temperature");
        }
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
    rccwbgt_output_v1 night[3];
    for (size_t i = 0; i < sizeof models / sizeof models[0]; ++i) {
        rccwbgt_output_v1 day;
        rccwbgt_from_solar(models[i], &weather, cos(86.999 * degrees), 0, &day);
        rccwbgt_from_solar(models[i], &weather, cos(87.0 * degrees), 0, &night[i]);
        const double expected_night = models[i] == RCCWBGT_MODEL_RCCD167L
            ? 31.992905598915330 : 31.909869791580660;
        near(night[i].globe_temperature_c, expected_night, 1e-8, "87 degrees belongs to night");
        check(day.globe_temperature_c < night[i].globe_temperature_c, "day globe uses convection");

        rccwbgt_input_v1 faster = weather;
        faster.wind_speed_m_s = 1.0;
        rccwbgt_output_v1 floor;
        rccwbgt_from_solar(models[i], &faster, cos(86.999 * degrees), 0, &floor);
        check(day.globe_temperature_c == floor.globe_temperature_c, "globe wind floor");
        check(day.natural_wet_bulb_c > floor.natural_wet_bulb_c, "wet bulb uses actual wind");
    }
    check(night[1].globe_temperature_c == night[2].globe_temperature_c,
          "RCCD207 and RCC-NWS share the nighttime globe calculation");
    check(night[0].natural_wet_bulb_c == night[1].natural_wet_bulb_c,
          "RCCD167L and RCCD207 share RCCNL");
}

static void check_invalid(rccwbgt_output_v1 output, int32_t status)
{
    check(output.status == status, "unexpected status");
    check(isnan(output.psychrometric_wet_bulb_c) && isnan(output.natural_wet_bulb_c)
        && isnan(output.globe_temperature_c) && isnan(output.wbgt_c), "invalid outputs must be NaN");
}

static void check_irradiance(rccwbgt_model model)
{
    rccwbgt_input_v1 weather = {1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 0};
    rccwbgt_output_v1 dark, result;
    check(rccwbgt_calculate_v1(model, &weather, &dark) == RCCWBGT_OK, "zero daytime irradiance");
    weather.solar_w_m2 = nextafter(0.5, 0.0);
    check(rccwbgt_calculate_v1(model, &weather, &result) == RCCWBGT_OK, "low daytime irradiance");
    check(result.globe_temperature_c == dark.globe_temperature_c
        && result.natural_wet_bulb_c == dark.natural_wet_bulb_c, "subthreshold irradiance uses zero");

    const double cutoff = cos(87.0 * 0.017453292519943295);
    weather.solar_w_m2 = 0.5;
    check(rccwbgt_calculate_v1(model, &weather, &result) == RCCWBGT_OK
        && result.wbgt_c > dark.wbgt_c, "daytime retains exactly 0.5 W/m2");
    check(rccwbgt_from_solar(model, &weather, nextafter(cutoff, 1.0), 0, &result) == RCCWBGT_OK,
          "daylight side of zenith cutoff");
    check(rccwbgt_from_solar(model, &weather, cutoff, 0, &result) == RCCWBGT_OUTSIDE_MODEL_DOMAIN,
          "positive irradiance at the nighttime boundary");
    check_invalid(result, RCCWBGT_OUTSIDE_MODEL_DOMAIN);
}

static void check_api(rccwbgt_model model)
{
    const rccwbgt_input_v1 valid = {1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800};
    rccwbgt_input_v1 inputs[] = {valid, valid, valid, valid, valid, valid,
                                valid, valid, valid, valid, valid};
    inputs[1].wind_speed_m_s = 0.0;
    inputs[2].wind_speed_m_s = -1.0;
    inputs[3].air_temperature_c = -237.3;
    inputs[4].pressure_hpa = INFINITY;
    inputs[5].relative_humidity_percent = 0.0;
    inputs[6].solar_w_m2 = -1.0;
    inputs[7].latitude_deg_north = NAN;
    inputs[8].timestamp_utc_s = 7258118400.0;
    inputs[9].solar_w_m2 = DBL_MAX;
    inputs[10].air_temperature_c = 34.0;
    rccwbgt_output_v1 outputs[sizeof inputs / sizeof inputs[0]];
    check(rccwbgt_calculate_batch_v1(model, inputs, outputs, sizeof inputs / sizeof inputs[0])
        == RCCWBGT_OK, "mixed batch call");
    if (model == RCCWBGT_MODEL_RCC_NWS) {
        check(outputs[1].status == RCCWBGT_OK, "RCC-NWS accepts calm wind");
        near(outputs[1].natural_wet_bulb_c, 24.165603892463869, 1e-8, "RCC-NWS calm wet bulb");
    } else {
        check_invalid(outputs[1], RCCWBGT_INVALID_INPUT);
    }
    for (int i = 2; i <= 8; ++i) {
        check_invalid(outputs[i], RCCWBGT_INVALID_INPUT);
    }
    check_invalid(outputs[9], RCCWBGT_NUMERIC_ERROR);
    rccwbgt_output_v1 single;
    check(rccwbgt_calculate_v1(model, &valid, &single) == RCCWBGT_OK, "scalar call");
    const double expected[] = {single.psychrometric_wet_bulb_c, single.natural_wet_bulb_c,
                               single.globe_temperature_c, single.wbgt_c};
    check_result(outputs[0], expected, "batch/scalar parity");
    check(outputs[10].status == RCCWBGT_OK && outputs[10].wbgt_c > single.wbgt_c, "batch order");
    check(rccwbgt_calculate_batch_v1(model, NULL, NULL, 0) == RCCWBGT_OK, "empty batch");
    check(rccwbgt_calculate_batch_v1(model, NULL, NULL, 1) == RCCWBGT_INVALID_ARGUMENT, "bad batch call");
    check(rccwbgt_calculate_v1(model, &valid, NULL) == RCCWBGT_INVALID_ARGUMENT, "missing output");
    check(rccwbgt_calculate_v1(model, NULL, &single) == RCCWBGT_INVALID_ARGUMENT, "missing input");
    check_invalid(single, RCCWBGT_INVALID_ARGUMENT);

    const rccwbgt_model unknown = -1;
    check(rccwbgt_calculate_v1(unknown, &valid, &single) == RCCWBGT_INVALID_ARGUMENT, "unknown model");
    check_invalid(single, RCCWBGT_INVALID_ARGUMENT);
    check(rccwbgt_calculate_batch_v1(unknown, inputs, outputs, 1) == RCCWBGT_INVALID_ARGUMENT,
          "unknown batch model");
    check_result(outputs[0], expected, "invalid call leaves batch output intact");
    check(rccwbgt_calculate_batch_v1(unknown, NULL, NULL, 0) == RCCWBGT_INVALID_ARGUMENT,
          "unknown empty batch model");
}

int main(int argc, char **argv)
{
    if (argc == 2) {
        check_appendix_b(argv[1]);
        return EXIT_SUCCESS;
    }
    check(argc == 1, "expected at most one fixture path");
    check_components();
    check_solar();
    for (size_t i = 0; i < sizeof models / sizeof models[0]; ++i) {
        check_irradiance(models[i]);
        check_api(models[i]);
    }
    return EXIT_SUCCESS;
}
