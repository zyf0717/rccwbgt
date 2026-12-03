"""Generate the RCC WP-25-001 Appendix B sweep for CTest (Python 3.10+)."""

import argparse
import csv
import hashlib
import itertools
import math
import random
import struct
from pathlib import Path


def wet_bulb(air, rh, pressure):
    """Evaluate the liquid-water path of TwNatlWS, pp. B-1–B-2, in °C and hPa."""
    air_k = air + 273.15
    exponent = 17.502 * ((air_k - 273.15) / (air_k - 32.18))
    saturated_vapour = 1.004 * (6.1121 * math.exp(exponent))
    log_ratio = math.log((rh / 100 * saturated_vapour) / (6.1121 * 1.004))
    dew = (273.15 + 240.97 * log_ratio / (17.502 - log_ratio)) - 273.15

    def saturation(temp):
        return 6.11 * 10 ** (7.5 * temp / (temp + 237.3))

    factor = 0.0006355 * pressure
    dew_saturation = saturation(dew)
    wet = air
    if air != dew:
        slope = (saturation(air) - dew_saturation) / (air - dew)
        wet = (air * factor + dew * slope) / (factor + slope)
    for _ in range(5):
        wet_k = wet + 273.15
        vapour_at_wet = saturation(wet)
        residual = factor * (air - wet) - (vapour_at_wet - dew_saturation)
        derivative = vapour_at_wet * (0.0091 - 6106.4 / wet_k**2) - factor
        wet = (wet_k - residual / derivative) - 273.15
    return wet


def seeded_inputs(seed, air_min, air_max, rh_min, pressure_min):
    rng = random.Random(seed)
    for _ in range(5000):
        # lwbgt draws 17 fields per observation. Draws 11–13 set pressure, air and RH.
        draws = [rng.random() for _ in range(17)]
        yield (air_min + draws[11] * (air_max - air_min),
               rh_min + draws[12] * (100 - rh_min),
               pressure_min + draws[10] * (1100 - pressure_min))


def lwbgt_inputs():
    """Thermodynamic inputs from the pinned lwbgt baseline (see APPENDIX_B.md)."""
    yield from ((42.543334, 31.5, 1010), (20.215454, 52, 1010),
                (28.4, 55, 1004.2), (2.3, 91, 1018.6),
                (-50, 0.01, 200), (60, 99.99, 200), (0, 100, 200),
                (45, 1, 200), (25, 50, 1010))
    yield from itertools.product((35,), (5, 50, 99), (1010,))
    yield from itertools.product(range(15, 36, 5), (30, 50, 70), (1013,))
    yield from itertools.product((-5, 15, 30, 40), (20, 80), (700, 900, 1013))
    yield from ((25.123456789 + i / 10, 67.987654321, 1013.567890123) for i in range(8))
    yield from itertools.product((-60, -30, -0.01, 0, 0.01, 25, 45, 60),
                                 (0.001, 1, 50, 99, 100), (200, 225, 300, 500, 700, 1013, 1100))
    yield from seeded_inputs(20261001, air_min=-10, air_max=45, rh_min=10, pressure_min=700)
    yield from seeded_inputs(20261002, air_min=-80, air_max=65, rh_min=0.001, pressure_min=200)


def inputs():
    yield from ((40, 10, 1013.25), (40, 10, 700), (-12, 65, 990),
                (30, 99.999, 1000), (30, 100, 1000), (45, 5, 800))
    yield from lwbgt_inputs()
    humidity = (0.001, 0.01, 0.1, 1, 5, 10, 20, 30, 40, 50, 60, 70, 80, 90,
                95, 99, 99.9, 99.999, math.nextafter(100.0, 0.0), 100)
    yield from itertools.product(range(-80, 66, 5), humidity, range(200, 1101, 50))


def generate(destination):
    rows = []
    digest = hashlib.sha256()
    for air, rh, pressure in sorted(set(inputs())):
        wet = wet_bulb(air, rh, pressure)
        # Fingerprint from the published NumPy listing. Quantize only for this hash.
        digest.update(struct.pack(">3di", air, rh, pressure, round(wet * 1_000_000)))
        rows.append((air, rh, pressure, f"{wet:.12f}"))
    if digest.hexdigest() != "e79183605b689c5f7387479cb63eda6de0d16c82403eb04eae204209466f328f":
        raise ValueError("generated sweep differs from the Appendix B reference")

    with destination.open("w", encoding="ascii", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(("air_temperature_c", "relative_humidity_percent", "pressure_hpa",
                         "psychrometric_wet_bulb_c"))
        writer.writerows(rows)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    generate(parser.parse_args().output)
