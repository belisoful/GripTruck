# AGENTS.md

## Project

**GripTruck** holds the common tools of the Grip family: FxGrip (FxPlug), OfxGrip (OpenFX), AEGrip (After Effects and
Premiere), and OpenGrip (one API over all of them). The plan is `Docs/Plan.md`.

No tool moves here before the comparison of the plan's section 6. Do not copy a unit from a host library on your own.

## Rules

- No header, type name, or constant of a plug-in host. No host name in a condition. The caller states a capability.
- Every file belongs to one layer of `cmake/GripTruckLayers.cmake`. A header from outside needs an entry there.
- The code runs inside a host's process: static libraries, hidden symbols, everything inside `GRIPTRUCK_NAMESPACE_BEGIN`,
  no Objective-C class under a fixed name, and no exception through a callback of the system or a driver.
- Render paths are safe on several threads, and read no environment variable.
- A stored form never changes without a new version number. `Docs/Formats.md` and `tests/formats/` change with it.
- Code from reference repositories is never copied.

## Style

- C++20, tabs, `// SPDX-License-Identifier: MIT` in the first line.
- Comments and documents are in American English, short, and describe the present state.
- A public symbol has a `/*! ... */` comment. "Introduced in GripTruck x.y.z" stands in the file's comment.

## Full Check

Every check passes before a commit:

1. `debug`: build and `ctest`
2. `asan-ubsan`: build and `ctest`
3. `tsan`: build and `ctest`
4. `x86_64` on a Mac: build and `ctest`
5. `coverage`: build, `ctest`, and `scripts/coverage.sh build/coverage`

```bash
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
```

CI runs the same on macOS, and `debug` on Linux and Windows.
