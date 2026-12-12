# Mammut

Mammut does spectral processing of sounds. Instead of the usual short
analysis windows it takes one FFT of the whole sound, so the transforms can
change it in ways that are hard to get any other way.

Signal processing by Øyvind Hammer, user interface by Kjetil Matheussen,
Notam 1995–2007. See `doc/mammuthelp.html` for the manual.

## Layout

| Directory    | Contents                                                        |
|--------------|-----------------------------------------------------------------|
| `core/`      | `mammut_core`: analysis, transforms, load/save, undo. No UI code. |
| `app/`       | The JUCE GUI application.                                       |
| `cli/`       | `mammut-cli`, the transforms from the command line.             |
| `tests/`     | Catch2 tests, including golden-file regression tests.           |
| `resources/` | Background pictures and startup sound used by the GUI.          |

The core's public API lives in `core/include/mammut/`. Start with
`document.h`, `sound_io.h` and `registry.h`. The registry describes every
transform and its parameters, and the GUI and CLI build their controls from it.

## Building

You need CMake 3.25 or later, Ninja, a C++20 compiler and
[vcpkg](https://github.com/microsoft/vcpkg) with `VCPKG_ROOT` set. vcpkg
installs the dependencies (libsndfile, JUCE, Catch2) on the first configure.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Use the `debug` preset for a debug build. Build output goes to
`build/<preset>/`. On macOS the app is
`build/release/app/Mammut_artefacts/Release/Mammut.app`.

CMake options:

- `MAMMUT_BUILD_APP` (default `ON`): build the GUI. Turn it off to build only
  the core, CLI and tests (vcpkg still installs JUCE).
- `MAMMUT_BUILD_TESTS` (default `ON`).

On Linux, JUCE needs the usual X11, ALSA and JACK development packages that
vcpkg's `juce` port asks for.

## Command line

```sh
mammut-cli --list
mammut-cli -t stretch:exponent=0.9 -t gain:multiplier=2 -n in.wav out.wav
mammut-cli -m room.wav:convolve in.wav out.wav
```

## Tests

The golden files in `tests/golden/` hold the spectra that each transform
produced in the original C implementation. The exceptions are the transforms
that use random numbers, which have a new generator. Tests compare against
the golden files with a small tolerance. Set `MAMMUT_GOLDEN_EXACT=1` to require exact equality.
If a transform is changed on purpose, regenerate them with
`MAMMUT_UPDATE_GOLDEN=1 build/debug/tests/mammut_tests` and review the diff.
