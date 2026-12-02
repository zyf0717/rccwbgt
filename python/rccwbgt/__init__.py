"""RCCD167L outdoor wet bulb globe temperature."""

import ctypes
import sys
from collections.abc import Iterable
from dataclasses import dataclass, fields
from pathlib import Path

__all__ = ["Input", "Result", "calculate", "calculate_batch"]
__version__ = "0.1.0"


@dataclass(frozen=True)
class Input:
    timestamp_utc_s: float
    latitude_deg_north: float
    longitude_deg_east: float
    air_temperature_c: float
    relative_humidity_percent: float
    pressure_hpa: float
    wind_speed_m_s: float
    solar_w_m2: float


@dataclass(frozen=True)
class Result:
    status: int
    psychrometric_wet_bulb_c: float
    natural_wet_bulb_c: float
    globe_temperature_c: float
    wbgt_c: float


class _Input(ctypes.Structure):
    _fields_ = [(field.name, ctypes.c_double) for field in fields(Input)]


class _Output(ctypes.Structure):
    _fields_ = [(field.name, ctypes.c_int32 if field.name == "status" else ctypes.c_double)
                for field in fields(Result)]


_library_name = {
    "win32": "rccwbgt.dll",
    "darwin": "librccwbgt.dylib",
}.get(sys.platform, "librccwbgt.so")
_library = ctypes.CDLL(str(Path(__file__).with_name(_library_name)))
_scalar = _library.rccwbgt_calculate_v1
_scalar.argtypes = [ctypes.POINTER(_Input), ctypes.POINTER(_Output)]
_scalar.restype = ctypes.c_int32
_batch = _library.rccwbgt_calculate_batch_v1
_batch.argtypes = [ctypes.POINTER(_Input), ctypes.POINTER(_Output), ctypes.c_size_t]
_batch.restype = ctypes.c_int32


def _input(record: Input) -> _Input:
    if not isinstance(record, Input):
        raise TypeError("expected an rccwbgt.Input record")
    return _Input(*(getattr(record, name) for name, _ in _Input._fields_))


def _result(record: _Output) -> Result:
    return Result(*(getattr(record, name) for name, _ in _Output._fields_))


def calculate(record: Input) -> Result:
    """Estimate the component temperatures and WBGT for one observation."""
    native = _input(record)
    result = _Output()
    _scalar(ctypes.byref(native), ctypes.byref(result))
    return _result(result)


def calculate_batch(records: Iterable[Input]) -> list[Result]:
    """Estimate temperatures for an iterable of observations in input order."""
    inputs = [_input(record) for record in records]
    count = len(inputs)
    native = (_Input * count)(*inputs)
    results = (_Output * count)()
    if _batch(native, results, count):
        raise RuntimeError("rccwbgt batch call failed")
    return [_result(result) for result in results]
