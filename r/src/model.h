#ifndef RCCWBGT_MODEL_H
#define RCCWBGT_MODEL_H

#include "rccwbgt.h"

typedef struct {
    double cosine_zenith;
    double distance_au;
} rccwbgt_solar_position;

rccwbgt_solar_position rccwbgt_sun(const rccwbgt_input_v1 *input);
double rccwbgt_direct_fraction(double solar_w_m2, rccwbgt_solar_position sun);
int32_t rccwbgt_from_solar(rccwbgt_model model, const rccwbgt_input_v1 *input,
                          double cosine_zenith, double direct_fraction,
                          rccwbgt_output_v1 *output);

#endif
