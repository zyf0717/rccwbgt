# Releasing rccwbgt

## Trusted Publishing

Create a GitHub Actions [pending Trusted Publisher on PyPI](https://pypi.org/manage/account/publishing/)
and on [TestPyPI](https://test.pypi.org/manage/account/publishing/) for the first release.

| Field | PyPI | TestPyPI |
| --- | --- | --- |
| PyPI project name | `rccwbgt` | `rccwbgt` |
| GitHub owner | `zyf0717` | `zyf0717` |
| Repository name | `rccwbgt` | `rccwbgt` |
| Workflow name | `release.yml` | `release.yml` |
| Environment name | `pypi` | `testpypi` |

In [GitHub Environments](https://github.com/zyf0717/rccwbgt/settings/environments),
require a reviewer for `pypi` and leave `testpypi` ungated. Leave self-review
enabled if the maintainer who pushes the tag will approve the deployment.
Trusted Publishing uses OIDC.

## Release a new version

To test the release build on all platforms, run **Release** manually from the
Actions tab. Manual runs build and test the distributions.

Set the same version in the native, Python, R, npm, and Cargo package metadata.
Run `cargo check` to refresh `Cargo.lock`, then `python3 scripts/check_versions.py`.
After merging and passing CI, push the single annotated release tag from
`main`. SwiftPM uses this tag as its package version.

```sh
version=$(python3 -c 'import tomllib; print(tomllib.load(open("pyproject.toml", "rb"))["project"]["version"])')
git tag -a "v$version" -m "rccwbgt v$version"
git push origin "v$version"
```

The [release workflow](../.github/workflows/release.yml) checks the versions,
runs CI, and builds and tests five platform wheels and the source distribution.
It uploads those files to TestPyPI, compares the published SHA-256 hashes
with the CI artifacts, and installs and tests the downloaded Linux wheel.

Once that check passes, select **Review deployments** in the workflow run and
approve `pypi`. The workflow publishes the same artifacts to PyPI and attaches
the Python and R packages to the GitHub release.

## crates.io

The same annotated tag starts [crates.io release](../.github/workflows/crates-io-release.yml).
The workflow checks the tag and version, packages the crate, and runs its
tests. Approve `crates-io` under **Review deployments**. The job checks the
archive checksum and publishes with a short-lived crates.io token obtained
through OIDC. It then checks the registry checksum and runs the station
tests in a fresh Cargo project.

The GitHub `crates-io` environment accepts only `v*` tags and requires approval
from `zyf0717`. The crates.io Trusted Publisher for `rccwbgt` uses repository
`zyf0717/rccwbgt`, workflow `crates-io-release.yml`, and environment `crates-io`.

For a manual run, select a release tag containing the workflow. Leave
`publish` unchecked for validation only. Check it to request approval again.
If the version already exists, the job skips publication and verifies the
existing crate.

## npm

The same annotated release tag starts **npm release**. The workflow tests the
tarball in Node and Chromium and saves it with `SHA256SUMS`. When it reaches
**Review deployments**, approve `npm` in GitHub Actions. The job verifies the
tarball's identity and publishes it to npm with provenance. Manual runs
build and test the tarball.

The GitHub `npm` environment requires approval from `zyf0717` and accepts
release tags matching `v*.*.*`. In the npm package's **Trusted publishing**
settings, enter the following GitHub Actions fields.

| Field | Value |
| --- | --- |
| Organization or user | `zyf0717` |
| Repository | `rccwbgt` |
| Workflow filename | `npm-release.yml` |
| Environment | `npm` |
| Allow `npm publish` | Checked |
| Allow `npm dist-tag` | Unchecked |

Save the connection within two days of the first trusted publish. To verify a
published release, install the exact version in a clean consumer and run
`npm audit signatures`.
[npm trusted publishing](https://docs.npmjs.com/trusted-publishers/)

## CRAN

The `r-source` artifact contains the standalone source tarball built with
current R-release on macOS. To build a candidate locally, put current
R-release or R-patched on the path and run

```sh
python3 scripts/build_r.py build/cran
```

Run the following from the directory containing the candidate, with R-devel
on the path. Submit the exact tarball that passed the check. A first
submission normally reports a `New submission` NOTE. Review any other
diagnostics and explain outstanding notes on the submission form.

```sh
R CMD check --as-cran rccwbgt_0.2.0.tar.gz
```

The maintainer uploads the source archive through the CRAN submission form
and confirms the email from CRAN.
[CRAN checklist](https://cran.r-project.org/web/packages/submission_checklist.html) ·
[Submission form](https://CRAN.R-project.org/submit.html)

## R-universe

The [registry](https://github.com/zyf0717/zyf0717.r-universe.dev/blob/main/packages.json)
tracks the latest GitHub release using `subdir: "r"` and `branch: "*release"`.
R-universe builds from the release Git tree. After changing the C kernel,
public header, or station fixtures, run `python scripts/build_r.py --sync` and
commit the updated files under `r/`. CI checks that the copies match.
[R-universe build status](https://zyf0717.r-universe.dev/builds)
