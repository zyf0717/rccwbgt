#include "rccwbgt.h"

/* One scratch result per WebAssembly instance, copied before returning to JS. */
const double *rccwbgt_wasm_calculate(rccwbgt_model model, double timestamp,
                                     double latitude, double longitude, double air,
                                     double humidity, double pressure, double wind, double solar)
{
    static double values[5];
    const rccwbgt_input_v1 input = {timestamp, latitude, longitude, air, humidity, pressure, wind, solar};
    rccwbgt_output_v1 output;
    rccwbgt_calculate_v1(model, &input, &output);

    values[0] = output.status;
    values[1] = output.psychrometric_wet_bulb_c;
    values[2] = output.natural_wet_bulb_c;
    values[3] = output.globe_temperature_c;
    values[4] = output.wbgt_c;
    return values;
}
