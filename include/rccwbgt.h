#ifndef RCCWBGT_H
#define RCCWBGT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RCCWBGT_VERSION_MAJOR 0
#define RCCWBGT_VERSION_MINOR 1
#define RCCWBGT_VERSION_PATCH 0
#define RCCWBGT_ABI_VERSION 1

#if defined(_WIN32) && defined(RCCWBGT_BUILD_DLL)
#define RCCWBGT_API __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define RCCWBGT_API __attribute__((visibility("default")))
#else
#define RCCWBGT_API
#endif

enum {
    RCCWBGT_OK = 0,
    RCCWBGT_INVALID_ARGUMENT = 1,
    RCCWBGT_INVALID_INPUT = 2,
    RCCWBGT_NUMERIC_ERROR = 3,
    RCCWBGT_OUTSIDE_MODEL_DOMAIN = 4
};

/* Fixed-width model selector for the v1 ABI. */
typedef int32_t rccwbgt_model;
enum {
    RCCWBGT_MODEL_RCCD167L = 0,
    RCCWBGT_MODEL_RCCD207 = 1,
    RCCWBGT_MODEL_RCC_NWS = 2
};

typedef struct {
    double timestamp_utc_s;
    double latitude_deg_north;
    double longitude_deg_east;
    double air_temperature_c;
    double relative_humidity_percent;
    double pressure_hpa;
    double wind_speed_m_s;
    double solar_w_m2;
} rccwbgt_input_v1;

typedef struct {
    int32_t status;
    double psychrometric_wet_bulb_c;
    double natural_wet_bulb_c;
    double globe_temperature_c;
    double wbgt_c;
} rccwbgt_output_v1;

/* A null pointer or unknown model returns RCCWBGT_INVALID_ARGUMENT.
 * Otherwise the return value and output status report the observation status. */
RCCWBGT_API int32_t rccwbgt_calculate_v1(
    rccwbgt_model model, const rccwbgt_input_v1 *input, rccwbgt_output_v1 *output);

/* Returns call status. Each output carries its own row status. The arrays
 * must each hold count records and must not overlap. A zero count permits
 * null arrays. Every call requires a valid model. */
RCCWBGT_API int32_t rccwbgt_calculate_batch_v1(
    rccwbgt_model model, const rccwbgt_input_v1 *inputs, rccwbgt_output_v1 *outputs, size_t count);

#ifdef __cplusplus
}
#endif

#endif
