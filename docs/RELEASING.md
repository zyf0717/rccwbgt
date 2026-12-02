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

## npm

The npm package has its own version. After merging the matching
`js/package.json` and `js/package-lock.json` versions to `main`, push an
annotated npm tag from the release commit.

```sh
git tag -a npm-v0.1.1 -m "rccwbgt npm 0.1.1"
git push origin npm-v0.1.1
```

The tag runs **npm release**, which installs the packed tarball in clean Node
and Chromium consumers and saves it with `SHA256SUMS` in the `npm-package`
artifact. Tag pushes and manual runs with **Stage** unchecked validate only.

For the first release, download that artifact, verify it with
`sha256sum -c SHA256SUMS`, and sign in to npm with the maintainer account.
Check `npm whoami` and `npm view rccwbgt` before staging. Use npm 11.15+
with Node 22.14+ to stage the checked archive.

```sh
npm stage publish ./rccwbgt-0.1.1.tgz --access public --tag latest
```

First-time staging creates a public `0.0.0-stage` placeholder. Approve the
tested version in npm's **Staged Packages** with 2FA to publish it. If npm
offers Trusted publishing settings on the placeholder and you want CI
provenance for the first release, configure trust, reject the local stage,
and use the CI staging procedure below for the same version.
[npm staged publishing](https://docs.npmjs.com/staged-publishing/)

For CI staging, set up the GitHub `npm` environment with a deployment tag
rule for `npm-v*`. In the npm package's **Trusted publishing** settings,
select GitHub Actions and enter the following fields.

| Field | Value |
| --- | --- |
| Organization or user | `zyf0717` |
| Repository | `rccwbgt` |
| Workflow filename | `npm-release.yml` |
| Environment | `npm` |
| Allowed action | `npm stage publish` |

Run **npm release** on the npm tag with **Stage** checked. The workflow
checks the tarball's identity and stages it with provenance. Review and
approve the staged version on npm. To verify it after approval, install the
exact version in a clean consumer and run `npm audit signatures`.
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
R CMD check --as-cran rccwbgt_0.1.0.tar.gz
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
