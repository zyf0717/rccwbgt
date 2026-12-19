# Changelog

## 0.2.0

- Add a Rust crate with safe scalar and batch functions for all three models.
  Cargo compiles the shared C11 kernel from the bundled sources.
- Add the optional Python NumPy batch API for broadcastable observation
  columns and structured results.

## 0.1.1

- Verify the psychrometric wet-bulb temperature in all three models against
  RCC WP-25-001 Appendix B at 21,571 combinations of air temperature, relative
  humidity, and station pressure, using an absolute tolerance of 1e-8 °C.
- Expand npm and PyPI package keywords and clarify the npm description.
- Clarify the R package description and link the PyPI and npm packages.

## 0.1.0

- Implement RCCD167L, RCCD207, and RCC-NWS from RCC WP-25-001 with a double-precision C kernel.
- Add CMake, Python, R, JavaScript/WASM, and SwiftPM distributions.
- Verify component temperatures and station inputs against independent reference values.
