# Builds and publishing

Generated files are not tracked in Git. `web/output/` and `release/` are ignored
local build directories and temporary outputs on GitHub-hosted runners.
`.github/pages/config.json` is the demo configuration source; `web/sim.json`
contains simulation data. Neither is a configuration export from a live device.

Both workflows use Python 3.13 and the PlatformIO version pinned in
`requirements-build.txt`. PlatformIO downloads are cached; project build outputs
are not reused between workflow runs.

Before EspWebUI bundles the scripts, PlatformIO runs
`scripts/generate_log_translations.py` to generate `web/js/km271_log.generated.js`
from the DE/EN tables in `include/language.h`. The generator also maps registers
with a single status topic in `src/km271.cpp` to their existing labels for
the raw log filter. The generated file is ignored.
Update the header for label changes and the field mapping in the script when
adding a configuration field with translated choices.

## Demo WebUI

`publish_pages.yml` builds the project on pushes to `main`, adds the demo
configuration to `web/output/`, and deploys that directory using the official
GitHub Pages artifact actions. Manual runs are also supported on `main`.

Before the first deployment with this workflow, select **Settings → Pages →
Build and deployment → Source → GitHub Actions** in the repository. The
`github-pages` environment must allow deployment from `main`. The existing Pages
URL is retained. The previous `gh-pages` branch is no longer the publishing
source; no source files are committed by the new workflow.

A local demo directory can be prepared with:

```sh
pio run -e esp32
cp .github/pages/config.json web/output/config.json
```

The demo detection in EspWebUI is based on the GitHub Pages hostname; local
hosting does not enable simulation automatically.

## Local firmware files and OTA

Every normal build also maintains the matching files under `release/`:

```sh
pio run -e esp32
```

Use `release/buderus_km271_ota_update_vX.Y.Z.bin` for a local
WebUI OTA update. The corresponding `buderus_km271_esp32_flash` file is for initial installation.
Choose the filename matching the device and the version in `include/config.h`.
Nothing is uploaded automatically by a build.

The exports are separate build targets depending on the firmware, version header
and boot images. Missing exports are recreated without recompiling unchanged
firmware. Current exports retain their timestamps; building one environment does
not remove files belonging to another environment or an older version.

## Firmware releases

`create_release_assets.yml` checks the tag against `include/config.h` and the
first nonempty line of `changeNew.md`, builds that exact tag, then uploads only
the matching flash and OTA binaries from `release/`. The workflow appends the bilingual GitHub Sponsors section to the
release notes copied from `changeNew.md`. Keep the section out of `changeNew.md`
so it appears only once. A failed version check, build or missing binary prevents release
creation. No devices are flashed.

Push a new `vX.Y.Z` tag to publish a release. For a manual run, provide an existing
version tag in the `tag` input. The tagged commit must already contain this
workflow and its build sources; old tags still contain their historical workflows.
An already published release is not overwritten automatically.

Both workflows delete their generated directories after upload (also on a failed
job). The runner is temporary anyway. Uploaded GitHub Release assets and the
Pages deployment are independent of these directories and remain available.

The release workflow checks the byte size of both exported OTA images against
the 1,966,080-byte slots and warns below 128 KiB of reserve.
The official builds select W5500 for SPI Ethernet. For a custom build using
`ETH_PHY_TYPE` with DM9051 or KSZ8851SNL, remove the corresponding `lib_ignore`
entry in its PlatformIO environment.

## CA bundle for GitHub OTA

ESP-IDF 6.1 builds embed Espressif's common CA bundle from
`include/github_ca_bundle.bin`. The SDK verifies certificates and hostnames
with this bundle. The firmware build uses the checked-in bytes so it can also
build offline with cached dependencies.

To refresh the bundle, use `gen_crt_bundle.py`, `cacrt_all.pem` and
`cmn_crt_authorities.csv` together from the matching
[ESP-IDF bundle source](https://github.com/espressif/esp-idf/tree/v6.1.1/components/mbedtls/esp_crt_bundle).
Run the following command and copy the resulting `x509_crt_bundle` to
`include/github_ca_bundle.bin`.

```sh
python gen_crt_bundle.py --input cacrt_all.pem --filter cmn_crt_authorities.csv
```

When upgrading ESP-IDF, check the bundle format and linker symbols before
extending the version check in `src/github_ca_bundle.S`. Other SDK versions
use their bundled trust store. Verify GitHub release lookup and the actual
asset download on the device after updating the bundle.

## Verification

With actionlint installed:

```sh
actionlint .github/workflows/publish_pages.yml .github/workflows/create_release_assets.yml
python3 -B -m unittest discover -s tests
```

For a clean build, use a fresh clone of the branch and run `pio run -e esp32`.
It must generate five HTML/CSS/JS assets plus `web/output/sim.json`, and both
nonempty versioned binaries under `release/`. Copy the demo configuration as
above before deploying Pages. These local checks do not verify GitHub token
permissions, environment rules or the actual upload/deployment on GitHub.

For the local export regression check, build the project, move its exported
OTA file to a temporary backup, and build again without editing sources. Both
exports must be present and match the build outputs, with no C++ compilation.
A third unchanged build must preserve export timestamps and unrelated files
in the release directory.
