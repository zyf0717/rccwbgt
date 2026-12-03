# Psychrometric wet-bulb sweep

The native `appendix_b` test runs 21,571 distinct inputs through each of the
three RCC models (64,713 scalar calls). Every call must succeed and match the
published `TwNatlWS` psychrometric wet bulb within 1e-8 °C absolute. The
reference calculation depends only on air temperature, relative humidity,
and station pressure. The public API test holds wind at 2 m/s and solar
irradiance at zero. The generator writes the reference temperature to 12 decimal
places. [Sweep generator](generate_appendix_b.py) · [RCC WP-25-001, Appendix B](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf#page=37)

| Input source | Coverage before deduplication |
| --- | --- |
| Original six cases | Pressure pair, subfreezing air, near and exact saturation, and a hot, dry case that detects omission of the fifth iteration |
| Published lwbgt test corpus | All 10,336 distinct in-contract thermodynamic triples from 35,976 rows, including 5,000 seeded nominal and 5,000 seeded stress inputs. Three additional triples have invalid RH or pressure. |
| Regular grid | 30 temperatures from −80 to 65 °C by 5 °C × 19 pressures from 200 to 1,100 hPa by 50 hPa × 20 humidity levels from 0.001 to 100% (11,400 triples). Includes the binary64 value immediately below 100% RH at every temperature and pressure. |

## Run the sweep

CTest uses the Python 3.10+ standard library to generate `appendix_b.csv`
in the CMake build directory. Run these commands from the repository root.

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --config Release
ctest --test-dir build/native -C Release -V -R '^appendix_b$'
```

CTest runs the generator even when selecting only the sweep. To export a
standalone CSV, pass the destination path to `python tests/generate_appendix_b.py`.

## Oracle provenance

The Python generator evaluates the liquid-water equations and five updates
of the report’s `TwNatlWS` routine using scalar math. Its temperature, RH,
and pressure inputs reproduce the projection of the pinned lwbgt case
generator, including both seeded samples.
[Pinned lwbgt generator](https://github.com/zyf0717/lwbgt/blob/45d50162666b6d7ec6d1582c457476350d71162d/tests/generate_cases.py)

The generator verifies a SHA-256 digest obtained from the published listing
run with Python 3.12 and NumPy 2.5.5. In sorted input order, the digest
covers three big-endian binary64 inputs followed by the wet bulb rounded
to the nearest microdegree Celsius as a big-endian signed 32-bit integer.
This rounding accommodates differences between math libraries. The C test
uses the 12-decimal CSV values and the 1e-8 °C tolerance.

For an independent audit, run the first three CSV columns through
`TwNatlWS(air, rh, pressure)[0]` from Appendix B, pp. B-1–B-2.
The source PDF’s SHA-256 is
`dbed201470655b5f8bcd2213d1be979fc03e6a9588b6d921dc409611719890ba`.
[RCC WP-25-001, Appendix B](https://econet.climate.ncsu.edu/wp-content/uploads/2025/07/WP-25-001_FINAL.pdf#page=37)
