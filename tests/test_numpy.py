import unittest
from dataclasses import asdict, astuple, fields, replace

try:
    import numpy as np
except ModuleNotFoundError as error:
    if error.name != "numpy":
        raise
    raise unittest.SkipTest("NumPy extra is required for these tests") from error

from rccwbgt import Input, Result, calculate, calculate_batch
from rccwbgt.numpy import calculate_batch as calculate_array_batch


class NumPyTest(unittest.TestCase):
    weather = Input(1710914700, 0, 0, 29, 75, 1005, 0.3, 0.49)

    def test_broadcast_batch_matches_record_bits(self):
        temperatures = np.array([29.123456789, 30.987654321])[::-1]
        wind = [0.3, 0.3, np.nan, 0.0]
        solar = [0.49, 30.0, 0.49, 0.49]
        columns = dict(asdict(self.weather), air_temperature_c=temperatures[:, None],
                       wind_speed_m_s=wind, solar_w_m2=solar)
        records = [
            replace(self.weather, air_temperature_c=float(temperature),
                    wind_speed_m_s=speed, solar_w_m2=irradiance)
            for temperature in temperatures
            for speed, irradiance in zip(wind, solar)
        ]
        dtype = [(field.name, np.int32 if field.name == "status" else np.float64)
                 for field in fields(Result)]

        for model in ("RCCD167L", "RCCD207", "RCC-NWS"):
            with self.subTest(model=model):
                result = calculate_array_batch(**columns, model=model)
                expected = np.array([astuple(row) for row in calculate_batch(records, model=model)],
                                    dtype=dtype)
                self.assertEqual(result.shape, (2, 4))
                self.assertEqual(result.dtype.names, expected.dtype.names)
                for name in expected.dtype.names:
                    self.assertEqual(result[name].dtype, expected[name].dtype)
                    self.assertEqual(result[name].tobytes(), expected[name].tobytes(), name)

    def test_scalar_and_empty_batch(self):
        columns = asdict(self.weather)
        result = calculate_array_batch(**columns)
        self.assertEqual(result.shape, ())
        self.assertEqual(result.item(), astuple(calculate(self.weather)))
        self.assertEqual(calculate_array_batch(**dict(columns, solar_w_m2=[])).shape, (0,))

    def test_invalid_batch_arguments(self):
        columns = asdict(self.weather)
        with self.assertRaises(ValueError):
            calculate_array_batch(**columns, model="RCCD")
        with self.assertRaisesRegex(TypeError, "solar_w_m2.*irradiance"):
            missing = dict(columns, irradiance=columns["solar_w_m2"])
            del missing["solar_w_m2"]
            calculate_array_batch(**missing)
        with self.assertRaisesRegex(TypeError, "solar_w_m2 must contain real numbers"):
            calculate_array_batch(**dict(columns, solar_w_m2=[1j]))
        with self.assertRaises(ValueError):
            calculate_array_batch(**dict(columns, wind_speed_m_s=[1, 2], solar_w_m2=[0, 1, 2]))


if __name__ == "__main__":
    unittest.main()
