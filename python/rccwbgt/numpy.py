"""Optional NumPy interface to the native batch calculation."""

from __future__ import annotations

import ctypes

import numpy as np
from numpy.typing import ArrayLike, NDArray

from . import Model, _batch, _Input, _model_id, _Output

__all__ = ["calculate_batch"]

_INPUT_DTYPE = np.dtype(_Input)
_OUTPUT_DTYPE = np.dtype(_Output)


def calculate_batch(*, model: Model = "RCCD167L", **columns: ArrayLike) -> NDArray[np.void]:
    """Calculate from real-valued scalar or broadcastable columns named after ``Input``.

    Return a structured array with the broadcast shape and the fields of ``Result``.
    Units, row statuses, and NaN failure values follow the record API.
    """
    model_id = _model_id(model)
    expected = _INPUT_DTYPE.fields.keys()
    if columns.keys() != expected:
        missing = sorted(expected - columns.keys())
        unexpected = sorted(columns.keys() - expected)
        raise TypeError(f"expected rccwbgt.Input fields (missing={missing}, unexpected={unexpected})")

    arrays = {}
    for name, column in columns.items():
        array = np.asarray(column)
        if array.dtype.kind not in "biuf":
            raise TypeError(f"{name} must contain real numbers")
        arrays[name] = array

    shape = np.broadcast_shapes(*(column.shape for column in arrays.values()))
    inputs = np.empty(shape, dtype=_INPUT_DTYPE)
    for name, column in arrays.items():
        inputs[name] = column

    # Initialize the padding between the status and temperature fields.
    outputs = np.zeros(shape, dtype=_OUTPUT_DTYPE)
    if _batch(
        model_id,
        inputs.ctypes.data_as(ctypes.POINTER(_Input)),
        outputs.ctypes.data_as(ctypes.POINTER(_Output)),
        inputs.size,
    ):
        raise RuntimeError("rccwbgt batch call failed")
    return outputs
