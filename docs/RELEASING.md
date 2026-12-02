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
require a reviewer only for `pypi`. Leave self-review enabled if the maintainer
who pushes the tag will approve the deployment. Trusted Publishing uses OIDC.

## Release a version

To test the release build on all platforms, run **Release** manually from the
Actions tab. Manual runs build and test the distributions.

After CI passes on the release commit, push the annotated tag matching the
package version.

```sh
git tag -a v0.1.0 -m "rccwbgt v0.1.0"
git push origin v0.1.0
```

The [release workflow](../.github/workflows/release.yml) checks the versions,
runs CI, and builds and tests five platform wheels and the source distribution.
It uploads those files to TestPyPI, compares the published SHA-256 hashes
with the CI artifacts, and installs and tests the downloaded Linux wheel.

Once that check passes, select **Review deployments** in the workflow run and
approve `pypi`. The workflow publishes the same artifacts to PyPI and attaches
the Python and R packages to the GitHub release.

## R-universe

The [registry](https://github.com/zyf0717/zyf0717.r-universe.dev/blob/main/packages.json)
tracks the latest GitHub release using `subdir: "r"` and `branch: "*release"`.
R-universe builds from the release Git tree. After changing the C kernel,
public header, or station fixtures, run `python scripts/build_r.py --sync` and
commit the updated files under `r/`. CI checks that the copies match.
[R-universe build status](https://zyf0717.r-universe.dev/builds)
