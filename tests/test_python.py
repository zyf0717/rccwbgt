import csv
import math
import unittest
from dataclasses import fields, replace
from pathlib import Path

from rccwbgt import Input, Result, calculate, calculate_batch


class ModelTest(unittest.TestCase):
    def test_installed_library(self):
        with Path(__file__).with_name("station.csv").open(encoding="ascii") as fixture:
            cases = list(csv.DictReader(fixture))
        for model in ("RCCD167L", "RCCD207", "RCC-NWS"):
            with self.subTest(model=model):
                rows = [row for row in cases if row["model"] == model]
                self.assertTrue(rows)
                inputs = [Input(**{field.name: float(row[field.name]) for field in fields(Input)})
                          for row in rows]
                batch = calculate_batch(iter(inputs), model=model)
                self.assertEqual(len(batch), len(rows))
                for row, record, result in zip(rows, inputs, batch):
                    with self.subTest(row=row["id"]):
                        self.assertEqual(result, calculate(record, model=model))
                        self.assertEqual(result.status, 0)
                        for field in fields(Result)[1:]:
                            self.assertAlmostEqual(getattr(result, field.name), float(row[field.name]),
                                                   delta=1e-8)

                invalid = replace(inputs[0], wind_speed_m_s=math.nan)
                results = calculate_batch([inputs[0], invalid, inputs[1]], model=model)
                self.assertEqual(results[0::2], batch[:2])
                self.assertEqual(results[1].status, 2)
                self.assertTrue(all(math.isnan(getattr(results[1], field.name))
                                    for field in fields(Result)[1:]))
                self.assertEqual(calculate_batch([], model=model), [])
                calm = replace(inputs[0], wind_speed_m_s=0)
                self.assertEqual(calculate(calm, model=model).status, 0 if model == "RCC-NWS" else 2)

                if model == "RCCD167L":
                    self.assertEqual(calculate(inputs[0]), batch[0])
                    self.assertEqual(calculate_batch(inputs), batch)
                    with self.assertRaises(ValueError):
                        calculate(inputs[0], model="RCCD")
                    with self.assertRaises(ValueError):
                        calculate_batch([], model="RCCD")


if __name__ == "__main__":
    unittest.main()
