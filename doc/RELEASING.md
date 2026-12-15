# Releasing

This document tells you how UMSKT gets its version, and how to make a release or a nightly release.

## Version

- The version is in `CMakeLists.txt`, in the line `PROJECT(UMSKT VERSION X.Y.Z ...)`. It is the only location of the version.
- The CMake cache variable `UMSKT_VERSION_SUFFIX` adds text after X.Y.Z, for example `-beta`. The default is empty.
- CMake writes the version to the generated header `umskt/version.h`:
  - `UMSKT_VERSION_MAJOR`, `UMSKT_VERSION_MINOR` and `UMSKT_VERSION_PATCH`
  - `UMSKT_VERSION_STRING`, for example `"0.5.0-beta"`
- These locations show the version:
  - The CLI: `umskt --version`
  - The C interface: `UMSKT_GetVersionString()`
  - The pkg-config file: `Version:` in `umskt.pc`

`UMSKT_API_VERSION` and `UMSKT_GetApiVersion()` are different from the release version. They change only when the C interface changes. Refer to [LIBRARY.md](LIBRARY.md).

## Release workflow

The workflow `.github/workflows/release.yml` makes the releases. It calls each build workflow with the version suffix. Each build workflow runs its unit tests or smoke check. Then the `publish` job does these steps:

1. It puts each build artifact in a zip file, `UMSKT-<platform>-<architecture>.zip`.
2. It writes `SHA256SUMS` for the zip files.
3. It makes the GitHub release and attaches the files.

The workflow uses only the GitHub CLI (`gh`) and actions from GitHub.

## Make a release

1. Set the version in `CMakeLists.txt`, for example `PROJECT(UMSKT VERSION 0.5.0 LANGUAGES C CXX)`. Merge the change into the default branch.
2. Make a tag on that commit. The tag must be `v` and the version, with an optional suffix:

   ```sh
   git tag v0.5.0          # a release
   git tag v0.5.0-beta     # a pre-release
   git push origin v0.5.0
   ```

3. The release workflow starts when the tag arrives on GitHub.
   - If the tag does not agree with the version in `CMakeLists.txt`, the workflow stops with an error.
   - A tag with a suffix makes a pre-release. The suffix is also the value of `UMSKT_VERSION_SUFFIX`.
   - GitHub writes the release notes from the merged pull requests.

## Nightly release

- The workflow runs each day at 04:17 UTC on the default branch.
- If the newest commit is not in the `nightly` release, the workflow builds it and replaces the `nightly` release. If the commit is already there, the workflow does nothing.
- The version of a nightly build is `X.Y.Z-nightly.YYYYMMDD+COMMIT`, for example `0.5.0-nightly.20261215+769a3df`.
- The `nightly` tag moves to the newest commit. The nightly release is always a pre-release.
- To make a nightly release now, start the workflow manually: **Actions**, **Release**, **Run workflow**. Select the default branch. If you select a different branch, the nightly release is built from that branch.

## Build with a version suffix

To put a suffix in a local build, set the cache variable:

```sh
cmake -S . -B build -DUMSKT_VERSION_SUFFIX=-dev
cmake --build build
./build/umskt --version
```
