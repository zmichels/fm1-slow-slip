# Slow Slip · Source and component credits

This unofficial FM-1 preview includes the firmware package, the [application source](source/app/) and its [build script](source/build-device.sh). Keep this document and the [license files](source/licenses/) with the package. The original app, simulator scripts and build script are offered under MPL 2.0. See the [source notice](source/LICENSE) and [full license](source/licenses/LICENSE). The two Python files in tools/ are unmodified fm1-base installer sources under MPL 2.0. Third-party components retain their own terms.

## Firmware components

- [fm1-base](https://github.com/tidelands/fm1-base/tree/97bb325e54d1f5a2187228956a350a2416f1c9f7) provides the platform and tools. Copyright © 2026 the fm1-base contributors, including Charles Vestal. See the [Mozilla Public License 2.0](source/licenses/LICENSE), [framework notice](source/licenses/NOTICE) and [component credits](source/licenses/LICENSING.md).
- [felucca-bsp](https://github.com/hugelton/felucca-bsp/tree/7a9d4da25e966b7635b6282f6da87025a4568e7e) provides the hardware support and update loader. Copyright © 2026 Leo Kuroshita, Hügelton Instruments, and contributors. See the [MPL 2.0](source/licenses/LICENSE) and [BSP notice](source/licenses/BSP-NOTICE) and [BSP credits](source/licenses/BSP-LICENSING.md).
- Slow Slip uses the upstream fm1-base fastmath.h directly.
- Each `.fwsc` incorporates three binary files from the [JieLi AC79 AIoT SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK/tree/d179b4484759423312073f5fbb232501aa491047), `uboot.boot`, `cfg_tool.bin` and `eq_cfg_hw.bin`. The [BSP packaging notes](https://github.com/hugelton/felucca-bsp/blob/7a9d4da25e966b7635b6282f6da87025a4568e7e/LICENSING.md#tools) identify these as Apache-2.0. The [Apache License 2.0](source/licenses/Apache-2.0.txt) accompanies this package.
- The display uses glyphs from [Barlow Semi Condensed](https://github.com/jpt/barlow), copyright 2017 The Barlow Project Authors, under the [SIL Open Font License 1.1](source/licenses/Barlow-OFL.txt).

This preview builds with Bluetooth, Wi-Fi, SD card support and Ableton Link disabled. The upstream licensing guides also document optional features outside these builds.


## Retrieve the exact source and build inputs

The links above point to the platform and BSP source revisions. The following commands fetch those revisions and rebuild the included app. Run them from the extracted preview directory on x86-64 Linux with Bash, Git, cURL, tar, xz, shasum, Python 3.11 or newer and FriBiDi available. The downloads require internet access. These steps build a file without connecting to a synth.

```sh
set -e
export FM1_BASE="$PWD/fm1-base"
git clone https://github.com/tidelands/fm1-base.git "$FM1_BASE"
git -C "$FM1_BASE" checkout --detach 97bb325e54d1f5a2187228956a350a2416f1c9f7
git -C "$FM1_BASE" submodule update --init --recursive
bash "$FM1_BASE/tools/setup_toolchain.sh" --only uv,python,jieli,ac79-sdk
bash source/build-device.sh "$PWD/rebuilt"
```

The pinned [toolchain manifest](https://github.com/tidelands/fm1-base/blob/97bb325e54d1f5a2187228956a350a2416f1c9f7/tools/toolchain.lock) identifies the JieLi Linux compiler bundle `20260730.1` and SDK revision `d179b4484759423312073f5fbb232501aa491047`. The setup script retrieves only the three required SDK files. The build script checks both source revisions and all three SDK file hashes.

## Simulator checks

A C compiler and the host dependencies for fm1-base are required. After setup, use the same shell to run the panel, audio and storage tests. These tests run offline on the host. The flash images and writes are simulated.

```sh
bash source/tests/run.sh
```

The [screen script](source/tests/screen.txt) shows how to reproduce the two images on the front page. To keep the PNGs after a run, use the newly built simulator.

```sh
mkdir -p screenshots
source/app/build/host/slip_host source/tests/screen.txt screenshots
```

## Inside the instrument

- [field.c](source/app/field.c) updates the 120 grains 50 times a second. Each slip sends delayed pulses along up to six links. The transfer direction and the angle of the keyboard's transect can move independently.
- [app.c](source/app/app.c) turns slip location into pitch and pan. At each bass window the busiest of six regions can play a low note if its energy exceeds Mass. The chord follows the field's mean stress and left–right balance. The recorder samples one bar of finger pressure at 96 positions.
- [synth.c](source/app/synth.c) generates the six sound choices, hats, echo and reverb. The model is a musical experiment with dimensionless parameters.

The included application files match the dev 2 build inputs. This build uses a development ID, RHEO as USB manufacturer and a placeholder speech dictionary URL. The platform can report missing catalog fields or generate a separate development manifest under `source/`. Use the [top-level manifest](firmware.json) for public listings.

## Browser instrument

[Play online](https://zmichels.github.io/fm1-slow-slip/) or open [docs/index.html](docs/index.html) locally after extracting the repository’s source archive. The [browser source](browser/) compiles the same [C app](source/app/) for the fm1-base simulator. The sound and display run locally. Press Play to start audio.

The player stores a single USER recipe in browser storage. Clearing the site data or ending a private session can remove it. The browser does not access the FM-1.

The original browser code and build scripts are covered by [MPL 2.0](LICENSE). The simulator and SVG panel are from the pinned fm1-base revision above. The page embeds Barlow Semi Condensed, the framework notice, the software license, the font license and [Emscripten notices](browser/Emscripten-LICENSE.txt).

To rebuild the standalone page from the repository root, use Git, Python 3, uv, curl and a C compiler. Use Apple Silicon macOS with Command Line Tools or Linux with FriBiDi. The setup downloads the pinned dependencies including Emscripten 7.0.5.

```sh
bash browser/setup-web.sh "$HOME/.cache/rheo-web/7.0.5"
source "$HOME/.cache/rheo-web/7.0.5/env.sh"
python3 browser/build.py
```

The output is `docs/index.html`. It contains the panel, font and WebAssembly in one file. Serve `docs/` over HTTPS or open the file locally. AudioWorklet availability and MIDI support vary by browser.
