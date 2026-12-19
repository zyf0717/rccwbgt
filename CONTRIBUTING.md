# Contributing to rccwbgt

Include the package version, interface, platform, and a reproducible input
when reporting a bug. For numerical discrepancies, include the model, units,
timestamp convention, and expected and observed results or row statuses.

Keep pull requests focused and describe the behavior change and how you
verified it. Use Conventional Commits, such as
`fix: handle missing wind observations`.

## Model changes

Cite the relevant report section or equation and document any changes to
input handling or numerical behavior. Add a focused regression case for the
affected model or boundary. The shared station fixtures exercise the same
inputs across the bindings. [Model and input contract](docs/model.md)

The standalone R package contains copies of the shared C sources, headers,
station fixtures, and license. Refresh the copies after changing their
canonical files.

```sh
python3 scripts/build_r.py --sync
```

## Checks

Run the native build and CTest suite for kernel changes. For binding or
packaging changes, build and test the affected package.
[Source build instructions](docs/build.md)

- Install the Python package in a clean environment and run
  `python tests/test_python.py`. Install `.[numpy]` and run
  `python tests/test_numpy.py` to check the NumPy batch API.
- Build the R source tarball and run `R CMD check --no-manual` on it.
- Pack and install the JavaScript tarball in a clean consumer, then run
  `node js/tests/installed.mjs <consumer-directory>` with Chromium installed
  through Playwright. [JavaScript CI steps](.github/workflows/wasm.yml)
- For Rust, run `cargo fmt --check`, `cargo clippy --locked --all-targets -- -D warnings`
  and `cargo test --locked --release`. Check the crate with `cargo package --locked`.
- Run `swift test --package-path tests/swift -c release` for SwiftPM changes.

GitHub Actions checks pull requests and pushes to `main`.
[CI workflow](.github/workflows/ci.yml) · [Release guide](docs/RELEASING.md)
