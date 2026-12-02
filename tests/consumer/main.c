#include "rccwbgt.h"

#include <math.h>

int main(void)
{
    const rccwbgt_input_v1 weather = {1710914400, 12.9716, 77.5946, 32, 40, 900, 2, 800};
    rccwbgt_output_v1 result;
    return rccwbgt_calculate_v1(&weather, &result) != RCCWBGT_OK
        || !(fabs(result.wbgt_c - 28.863905543141431) < 1e-8);
}
