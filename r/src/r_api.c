#define R_NO_REMAP
#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>
#include <R_ext/Utils.h>
#include <R_ext/Visibility.h>

#include "rccwbgt.h"

static SEXP rccwbgt_rows(SEXP model_id, SEXP columns)
{
    const rccwbgt_model model = Rf_asInteger(model_id);
    const double *inputs[8];
    for (int i = 0; i < 8; ++i) {
        inputs[i] = REAL(VECTOR_ELT(columns, i));
    }

    const R_xlen_t count = XLENGTH(VECTOR_ELT(columns, 0));
    const char *names[] = {
        "status", "psychrometric_wet_bulb_c", "natural_wet_bulb_c",
        "globe_temperature_c", "wbgt_c"
    };
    SEXP result = PROTECT(Rf_allocVector(VECSXP, 5));
    SEXP column_names = PROTECT(Rf_allocVector(STRSXP, 5));
    for (int i = 0; i < 5; ++i) {
        SET_STRING_ELT(column_names, i, Rf_mkChar(names[i]));
        SET_VECTOR_ELT(result, i, Rf_allocVector(i == 0 ? INTSXP : REALSXP, count));
    }
    Rf_setAttrib(result, R_NamesSymbol, column_names);

    int *status = INTEGER(VECTOR_ELT(result, 0));
    double *psychrometric = REAL(VECTOR_ELT(result, 1));
    double *natural = REAL(VECTOR_ELT(result, 2));
    double *globe = REAL(VECTOR_ELT(result, 3));
    double *wbgt = REAL(VECTOR_ELT(result, 4));
    for (R_xlen_t i = 0; i < count; ++i) {
        if (i % 16384 == 0) {
            R_CheckUserInterrupt();
        }
        const rccwbgt_input_v1 input = {
            inputs[0][i], inputs[1][i], inputs[2][i], inputs[3][i],
            inputs[4][i], inputs[5][i], inputs[6][i], inputs[7][i]
        };
        rccwbgt_output_v1 output;
        rccwbgt_calculate_v1(model, &input, &output);
        status[i] = output.status;
        psychrometric[i] = output.psychrometric_wet_bulb_c;
        natural[i] = output.natural_wet_bulb_c;
        globe[i] = output.globe_temperature_c;
        wbgt[i] = output.wbgt_c;
    }

    UNPROTECT(2);
    return result;
}

void attribute_visible R_init_rccwbgt(DllInfo *dll)
{
    static const R_CallMethodDef methods[] = {
        {"rccwbgt_rows", (DL_FUNC)&rccwbgt_rows, 2},
        {NULL, NULL, 0}
    };
    R_registerRoutines(dll, NULL, methods, NULL, NULL);
    R_useDynamicSymbols(dll, FALSE);
    R_forceSymbols(dll, TRUE);
}
