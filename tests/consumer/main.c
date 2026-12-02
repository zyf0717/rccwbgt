#include "rccwbgt.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static rccwbgt_model model_id(const char *name)
{
    if (strcmp(name, "RCCD167L") == 0) return RCCWBGT_MODEL_RCCD167L;
    if (strcmp(name, "RCCD207") == 0) return RCCWBGT_MODEL_RCCD207;
    if (strcmp(name, "RCC-NWS") == 0) return RCCWBGT_MODEL_RCC_NWS;
    return -1;
}

static int check_stations(FILE *file)
{
    char line[512];
    if (fgets(line, sizeof line, file) == NULL) {
        return EXIT_FAILURE;
    }

    int count = 0;
    while (fgets(line, sizeof line, file)) {
        char name[80], model[16];
        rccwbgt_input_v1 input;
        double expected[4];
        const int fields = sscanf(line, "%79[^,],%15[^,],%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
            name, model, &input.timestamp_utc_s, &input.latitude_deg_north, &input.longitude_deg_east,
            &input.air_temperature_c, &input.relative_humidity_percent, &input.pressure_hpa,
            &input.wind_speed_m_s, &input.solar_w_m2, &expected[0], &expected[1], &expected[2],
            &expected[3]);
        if (fields != 14) {
            fprintf(stderr, "Malformed station fixture at row %d\n", count + 2);
            return EXIT_FAILURE;
        }

        rccwbgt_output_v1 result;
        if (rccwbgt_calculate_v1(model_id(model), &input, &result) != RCCWBGT_OK
            || result.status != RCCWBGT_OK
            || !(fabs(result.psychrometric_wet_bulb_c - expected[0]) < 1e-8)
            || !(fabs(result.natural_wet_bulb_c - expected[1]) < 1e-8)
            || !(fabs(result.globe_temperature_c - expected[2]) < 1e-8)
            || !(fabs(result.wbgt_c - expected[3]) < 1e-8)) {
            fprintf(stderr, "Station reference failed for %s (%s)\n", name, model);
            return EXIT_FAILURE;
        }
        ++count;
    }
    return !ferror(file) && count > 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        return EXIT_FAILURE;
    }
    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    const int status = check_stations(file);
    fclose(file);
    return status;
}
