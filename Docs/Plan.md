# GripTruck Plan

Date: 2026-12-29. Status: steps 1 and 2 of section 7 are done. Section 8 lists the decisions.

GripTruck holds the common tools of the Grip family. It has two parts:

- **Universal code.** One source for every platform and every host.
- **Platform code.** The same functions implemented directly on macOS, Windows, and Linux.

GripTruck knows no plug-in host. A program without any host can use all of it.

This plan compares the code at these commits:

| Library | Commit | Language |
| --- | --- | --- |
| FxGrip | `496b2c9` | Objective-C, with two C++ adapters |
| OfxGrip | `fede742` | C++20 |
| AEGrip | `fdc90a5` | C++20 |

## 1. Summary

- The tools exist already. OfxGrip has 136 units of host-free code, about 49,000 lines, and AEGrip has copies of 113 of them.
- The copies are close. In the 113 shared units about 1,550 of 42,000 lines differ, apart from the library's name. The differences are in few files and most have an obvious answer.
- Four C++ copies of the tools exist: in OfxGrip, in AEGrip, and in FxGrip's adapters for both. A fix has to reach each one.
- The Slang module `GripKernel` was meant to be identical everywhere (D-009). It is not. FxGrip's copy has four functions the others lack.
- The GPU engine is built and runs on five backends. DirectX 12 is missing, and After Effects and Premiere on Windows need a GPU path.
- **Order.** Each host library first becomes as specific to its host as it can. Then the three are compared tool by tool, and only what is worth sharing goes into GripTruck. From there a tool can be specialized again where a host or platform gains from it.
- Until then no tool moves, and the three libraries keep their own code.

## 2. Inventory

### 2.1 What exists

A unit is a header with its source. "Lines" counts OfxGrip's files. "Changed" counts the lines that differ in AEGrip after the library names are made equal.

| Group | Contents | Units | Lines | In AEGrip | Changed |
| --- | --- | --- | --- | --- | --- |
| Base | Types, errors, values, binary codec, digest, UUID, JSON, numbers, property lists, rules, string tables, shared files, timecode, color gamut, 2D transforms | 23 | 6,900 | 22 | 237 |
| Images and values | Images, compression and codecs, curves, gradients, histograms, paths, frame data, watermark, live image | 16 | 5,800 | 15 | 208 |
| Platform | Windows, views, web and movie views, color dialog, fonts, text, folder watching, movie files | 23 | 5,600 | 17 | 120 |
| Overlay and editors | Overlay parts and draw list, editors for curves, gradients, histograms, tracker options, the tile browser | 9 | 6,600 | 8 | 237 |
| GPU engine | Kernel layout, metadata, values, engine, five backends, color pass, pixel and resample stages | 33 | 11,300 | 19 | 355 |
| Space | Motion, particles, fast multipole method, simulation store, scene, CPU, kernel, and SceneKit engines | 16 | 6,300 | 16 | 286 |
| Tracking and inference | Object tracking, the inference interface, its disk cache, the InferKit backend | 6 | 2,200 | 6 | 41 |
| Licensing and channel | Provider interface, built-in providers, StoreKit, FxFactory, the instance channel | 10 | 4,200 | 10 | 62 |
| **Total** | | **136** | **48,900** | **113** | **1,546** |

- **Only in OfxGrip (23 units):** the CUDA, OpenCL, and Vulkan backends, the color dialog, the movie reader, `PixelF`, `TextSearch`, and `TileBrowser`.
- **Only in AEGrip (4 units):** `SharedCache`, `Dialogs`, `AlphaConversion`, `FrameExtras`.
- **Tests:** the tests of these units come along. They run without a host today.

### 2.2 Where the copies differ

Two causes explain the large differences. AEGrip's hosts need things OpenFX does not have, and OfxGrip has gained features since AEGrip's import on 2026-12-27.

The last column says how the two forms could become one, if the comparison of section 6 chooses the tool.

| Unit | Difference | Possible common form |
| --- | --- | --- |
| `Types` | AEGrip has a channel order (RGBA, ARGB, BGRA) and a 16-bit depth whose white is 32768 | AEGrip's form. It contains OfxGrip's |
| `Types` | It also holds host ideas: the kind of effect, clip timing, reserved parameter IDs | They stay in the host libraries |
| `Image`, `KernelPixels`, `LiveImage`, `MetalLiveImage` | Reading and writing the channel order | AEGrip's form |
| `KernelEngine` and the backends | AEGrip states the row direction in each dispatch and reorders BGRA frames in the color pass. OfxGrip always counts rows upward | AEGrip's form, with upward rows as the default. OfxGrip declined the row direction because its hosts do not need it. A common library does |
| `Services` | OpenFX action phases in OfxGrip, and services about instances and clips in both | GripTruck takes threading, log, and paths only |
| `Overlay`, `OverlayPath`, `Path` | OfxGrip has ellipses, drawing a new path, named keys, and path coverage | OfxGrip's form |
| `SceneEngine`, `ParticleSystem`, `SceneKitEngine` | OfxGrip has round and soft particles. AEGrip reads the channel order | Both together |
| `SimulationStore` | A step names its simulation. The name is optional in OfxGrip and required in AEGrip | Required. OfxGrip keeps its optional call in its own header |
| `PathText` | OfxGrip reads paths from environment variables and host text | OfxGrip's form |
| `FrameData` | OfxGrip reads versions 1 and 2 and writes the smaller one that fits. AEGrip reads and writes version 2 | OfxGrip's form. It reads everything both have written |
| `InferenceDiskCache` | Another version in each | AEGrip's form. It is a cache, so old files are ignored |

The records of open fixes show the cost of keeping the same code in several places. AEGrip's table marks 38 rows as open for OfxGrip, and OfxGrip's commit `6498029` has since ported fixes from that audit. Nobody can tell from the table which rows are still true.

### 2.3 What FxGrip can share

FxGrip's core is Objective-C, and its public API is Objective-C. It runs in its own process, so it does not need the in-process rules.

| Tool in FxGrip | Shares | Reason |
| --- | --- | --- |
| `GripKernel.slang`, embedded kernels | The file itself | Slang is the same in every library |
| Kernel layout, metadata, pipeline | The format and test vectors | The code is written on Metal and FxPlug types |
| Kernel build script | The script | Each library's script calls `slangc` in the same way |
| Preset files, property lists, JPEG, HEIC, and AVIF payloads | The format and test files | A preset from one library must open in another |
| Lossless image payloads, compression envelope, instance channel | Nothing | FxGrip's forms differ from the C++ ones, and no feature needs them to match |
| Curve tables, timecode, color matrices, URL list | Test vectors | The same input must give the same numbers |
| Gradients, histogram levels | Nothing | FxGrip gets a gradient from its host, and applies levels in its kernels |
| Rules | Nothing | FxGrip has no rule language |
| Fast multipole method, particle random numbers, camera motion | Test vectors | Both are deterministic, and OfxGrip's is a port |
| Values saved in a project (curves, paths, frame data) | Nothing | FxGrip saves them as Cocoa archives, the C++ libraries as their own binary form. A project never crosses between hosts |
| Text, windows, inspector controls, live image views | Nothing | They are Cocoa views inside FxPlug's own process |
| StoreKit and FxFactory providers | The entitlement record's format | FxGrip links the stores directly |
| The two C++ adapters | The code itself | They carry about 40,000 lines each of the siblings' tools, byte for byte |

FxGrip stays the Objective-C library of its host. What it could share is the module, the formats, and the test vectors.

## 3. Border with OpenGrip

The test: a type that has a meaning without a plug-in host, an effect, or a render request belongs to GripTruck.

| GripTruck | OpenGrip | Host libraries |
| --- | --- | --- |
| Error, time, timecode, geometry, color, values, paths, curves, gradients, and their file forms | Effect contract, declaration, parameter model and numbers | Host profiles and quirks |
| Image descriptions, views, and raw GPU handles | Snapshot, state tiers, `prepare` and `render` | Everything that includes a host SDK |
| Kernel contract, engine, backends, Slang build | Capabilities, fallbacks, and the report | Packaging: PiPL, Info.plist, bundles |
| Overlay parts, view contents, editors, text, windows | Which control goes where on which host | Mini hosts |
| Scene, particles, inference, tracking | The feature that attaches an engine to an effect | |
| Licensing seam, providers, watermark | The product's declaration | |
| Reading and writing `.fxpreset` | The meaning of a preset and the unit conversion | |
| Image comparison and golden files | The runner that compares hosts | |
| The reader of a kernel's metadata, which returns neutral records | Making parameters from those records | The same, for their own effects |
| Interfaces for threading, log, and paths | The scripting bridge (D-007) | Services for persistence, feedback, and timing |

Dependencies point one way:

```
OpenGrip ──► FxGrip, OfxGrip, AEGrip ──► GripTruck
    └───────────────────────────────────────▲
```

The first eight rows are the table in OpenGrip's plan of the same date. The last two rows were added to both plans the same day, so the border is agreed.

OpenGrip can start before GripTruck exists. Its first trial uses the tools of the host library it is built on. Its 1.0 needs GripTruck. `Types` and `Image` are agreed with OpenGrip before they are fixed.

The table says where a tool belongs once it is shared. It does not say that every tool in the first column moves. Section 6 decides that.

**GripTruck never contains:**

- A header, type name, or constant of FxPlug, OpenFX, After Effects, or Premiere.
- The name of a host in a condition. The caller states the capability instead.
- An effect, a manifest, or a preset model.
- Code copied from the reference repositories (D-001).

## 4. Architecture

### 4.1 Layers

```
  features  editors · scene · tracking · inference · licensing · channel   │ platform
 ──────────────────────────────────────────────────────────────────────────│ code:
  views     windows · view contents · dialogs · live images                │
 ──────────────────────────────────────────────────────────────────────────│ mac
  gpu       engine · color pass · stages · backends                        │ win
 ──────────────────────────────────────────────────────────────────────────│ linux
  values    images · curves · gradients · paths · overlay · text images    │ none
 ──────────────────────────────────────────────────────────────────────────│
  base      types · errors · codec · property lists · JSON · files         │
```

- A layer includes only the layers below it, and a build check enforces it.
- Platform code sits beside the layers, because each layer uses the system for something: images use its codecs, views its windows, features its tracker. A platform file obeys the rule of the layer it serves.
- This split is new. OfxGrip and AEGrip check only that the tools include nothing of a host, and keep all tools in one layer. A few includes need a cut first, such as the live images of the Metal backend, which are views.
- Each layer is a static library of its own. A plug-in that needs curves does not link the scene engine.
- The stores are separate libraries. Only a product that sells through a store links one (D-010).
- The namespace is `griptruck::`, with a versioned inline namespace inside. The language is C++20 and the build is CMake.

### 4.2 Platform code

A function that needs the operating system has one interface in the universal part and one implementation for each platform. A platform without an implementation answers "unsupported". It never fails to load.

| Function | macOS | Windows | Linux |
| --- | --- | --- | --- |
| Folder watching | FSEvents | Change notifications | inotify |
| Font list | CoreText | GDI | fontconfig |
| Text into an image | CoreText | GDI | FreeType |
| Image codecs | ImageIO, Compression | Imaging Component | zlib, liblzma |
| Movie frames | AVFoundation | Media Foundation | **Missing** |
| Windows and views | AppKit | Win32, Direct2D | **Missing** |
| Color dialog | AppKit | Common dialog | **Missing** |
| Text and menu dialogs | AppKit (AEGrip) | Win32 (AEGrip) | **Missing** |
| Object tracking | Vision | **Missing** | **Missing** |
| Full 3D scenes and rigid bodies | SceneKit | Not planned | Not planned |
| Particles and layer plane | Every backend | Every backend | Every backend |

The missing rows are gaps of today. GripTruck starts with what exists and records the gaps. Windows and views on Linux need a decision about the toolkit, and there is no Linux host with a display to test on.

### 4.3 Rules for code inside a host's process

Resolve, After Effects, and Premiere load plug-ins into their own process. Two plug-ins with different GripTruck versions can run side by side.

- Static linking, hidden symbols, and the versioned inline namespace.
- Metal through Apple's metal-cpp. One source file defines its implementation.
- GripTruck's libraries define no Objective-C class. A needed class is compiled into each plug-in under a prefix made for that plug-in. A check rejects a class without the prefix.
- A GPU runtime or system library that may be absent is opened at run time and never linked (D-011).
- No static destructor calls a GPU driver. The plug-in releases device state before it unloads.
- No lock is held across a call to the caller's code.
- Render paths are safe on several threads (D-003). They read no environment variable, show no window, and wait for no network.
- No exception leaves a callback that the operating system or a driver calls.

### 4.4 The library's identity

The tools use the library's name today in environment variables, cache keys, window classes, and messages. Names inside GripTruck must not change what a finished plug-in uses.

A host library that uses GripTruck hands it an identity when it loads: the name for messages, the prefix of environment variables, and the prefix for window classes. The support, cache, and log folders come through the paths interface. OfxGrip and AEGrip pass the values they use now, so no folder moves.

### 4.5 Formats

A format is a promise to saved projects and files. It outlives the code.

- `Docs/Formats.md` lists every stored format with its signature, version, and layout. The C++ tools write sixteen signatures: fifteen begin with `OG`, and one is `GFLT`. They stay as they are.
- A reader accepts every version that a library has ever written.
- Test files come from OfxGrip, AEGrip, and FxGrip. A test fails when a new difference between the libraries appears.
- The formats that FxGrip shares are in section 2.3.

## 5. Slang and the GPU engine

### 5.1 What exists

A kernel is written once in Slang against the module `GripKernel`. `slangc` runs when the author builds. The results are checked in, and no plug-in contains Slang.

| Backend | Kernel | FxGrip | OfxGrip | AEGrip | Proven on |
| --- | --- | --- | --- | --- | --- |
| Metal | Slang | Yes | Yes | Yes | Apple GPUs. Live in Final Cut Pro, Motion, Resolve |
| CPU | Slang as C++ | No | Yes | Yes | macOS, Windows, Linux |
| CUDA | Slang, then PTX by `nvcc` 12.8 | — | Yes | No | One NVIDIA RTX 5070 Ti |
| Vulkan | Slang as SPIR-V | — | Yes, for CPU frames | No | MoltenVK, Mesa's software driver, the NVIDIA card |
| OpenCL | Written by hand. Slang emits none | — | Yes | No | The NVIDIA card, pocl on Linux |
| DirectX 12 | — | — | No | No | — |

An effect can also carry a native kernel for one backend. The catalog picks the most specific one: native for the backend, host, and system, then native for the backend, then the Slang build. The effect offers a host only the GPU paths where all of its kernels exist.

### 5.2 What is unfinished

1. **One module.** FxGrip's `GripKernel` has `gripStraight`, `gripPremultiplied`, `gripSampleCubic`, and `gripLevels`. The copies in OfxGrip and AEGrip have none of them. `GripTile` has the same 560 bytes in all three.
   - Checked on 2026-12-29 with Slang 2026.19: OfxGrip's four embedded kernels give the same Metal, C++, and CUDA source with either module. So OfxGrip can take FxGrip's version without a changed kernel.
2. **One metadata block.** FxGrip's reader knows keys that OfxGrip and AEGrip do not act on: `mask`, `sampler`, `textures`, `buffers`, `margin`, `marginPixels`, `grow`, `output`, `current`, `count`, `from`, and `shutter`. It also reads arrays of textures and structured buffers. A kernel that uses them is not universal today.
3. **One build script.** Each library has its own. AEGrip's emits Metal and C++ only in its checked-in kernels.
4. **DirectX 12.** Slang emits HLSL for all four embedded kernels on the Mac, checked on 2026-12-29. The compiled form, DXIL, needs Microsoft's `dxc`, which is not in the Slang archive for macOS. The engine cannot read the HLSL layout yet, and no backend exists.
5. **CUDA in AEGrip.** The backend exists in OfxGrip. AEGrip needs it with its row direction and channel order.
6. **The conformance suite.** OfxGrip compares each GPU backend with the CPU inside its own unit tests. There is no suite that a native kernel or a new backend can join, and no golden images.
7. **Known limits.** CUDA runs one launch at a time per module. The Vulkan headers are not in the repository, so a build without them has no Vulkan backend. Samplers cannot be configured in OfxGrip and AEGrip.

### 5.3 Design

- **The common module** is `GripTruck/kernels/GripKernel.slang`. Its base is FxGrip's version, which contains the others. A library may take it over or keep its own.
- **The contract has a version.** A new function raises the minor number. A change of `GripTile` raises the major number, and every library still renders kernels built before it, as FxGrip and OfxGrip do now with the 544-byte form.
- **Names stay.** The block is still called `FxGripShader`, and the default entry point `fxGripKernel`. Existing kernels depend on both.
- **One metadata vocabulary.** FxGrip's keys are the base, because they are the superset. A reader that meets a key it cannot serve reports an error. Today OfxGrip and AEGrip refuse an unknown key of a frame, list an unknown key of a parameter, and store an unknown top-level key without a report.
- **One build script** for every target, with pinned versions of `slangc`, `nvcc`, and `dxc`. It records them beside the outputs.
- **Backends are open.** A backend implements one interface and registers itself. A third party can add one.
- **OpenCL** stays written by hand. The functions of the module get an OpenCL form, checked by the conformance suite.

### 5.4 The conformance suite

- A case is a kernel, its values, its inputs, and a tolerance. The CPU result is the reference.
- Every backend runs every case in 8, 16, and 32 bits, in both row directions, and in each channel order it supports.
- A backend that is absent on a machine is reported as skipped, never as passed.
- Golden images guard the CPU reference itself.
- A plug-in author can add a native kernel as a case and see whether it matches the Slang build.
- Without a GPU, CI runs the CPU, Vulkan on Mesa, OpenCL on pocl, and later DirectX 12 on Microsoft's software device. CUDA needs the machine with the NVIDIA card.

### 5.5 Place in the order

Finishing Slang in GripTruck comes after the common pieces are in place (step 6 below). A host library can still add a backend or a native kernel for its own host before that. Such work is part of making it specific, and it shows what a common engine has to offer.

One small part comes earlier: the common text of `GripKernel` (step 2). It changes nothing in the libraries.

## 6. From three specific libraries to common tools

### 6.1 The order

The developer decided this on 2026-12-29:

1. FxGrip, OfxGrip, and AEGrip become as specific to their hosts as they can. This shows what each one looks like at its best.
2. The three are compared, tool by tool. A tool may move to GripTruck, or it may not.
3. GripTruck gets the general form of the tools that are worth sharing.
4. A tool is specialized again from the general form where a host or a platform gains from it.

This keeps the plan of October 2026: each 1.x is self-contained, GripTruck is extracted after the 1.x lines, and 2.x can adopt it.

### 6.2 The comparison

Each tool gets one of three results:

| Result | When | Example of today |
| --- | --- | --- |
| **Common** | The specific forms still do the same, and the differences are names or additions | Curves, property lists, the multipole method |
| **Platform** | The code is bound to a system and not to a host | The folder watcher, the font list, the tool window |
| **Stays** | The best form differs by host, or only one host needs it | Possibly the color pass, whose rows and channels differ by host |

- The numbers of section 2 are the starting point. They are measured again when the libraries are finished.
- A difference that makes a library faster or simpler on its host is a reason to leave a tool where it is.
- The format files of step 2 show whether a shared tool still reads what the libraries have written.

### 6.3 Protection when a library adopts a tool

Adoption is a choice for each tool and each library. It belongs to a 2.x line.

- **Public API.** The old name becomes an alias of the GripTruck type. Code that forward-declares such a class must include the header. That is why it is a major version.
- **Saved projects.** The format tests of section 4.5 and OfxGrip's baseline of saved projects run before and after.
- **Rendered pixels.** The baseline records must not change in a move. A wanted change is a separate commit.
- **Way back.** A library pins a GripTruck commit, and the old pin undoes a change.

## 7. Steps

| # | Step | Done when | Needs |
| --- | --- | --- | --- |
| 1 | Skeleton: CMake presets, warnings as errors, sanitizers, layer check, CI for three systems, the rules for contributors | An empty library builds and tests. CI shows it on all three systems | Done. CI passes on macOS, Linux, and Windows |
| 2 | Formats and vectors: the list of formats, test files from each library, the common text of `GripKernel` | The libraries read each other's files where section 2.3 says so | Done. `Docs/Formats.md` has the results |
| 3 | The host libraries become specific to their hosts | Their owners say so for each one | No work in GripTruck. AEGrip's live phase starts on 2026-12-30 |
| 4 | The comparison of section 6.2 | Each tool has a result, and the developer agrees | Step 3 |
| 5 | The common and platform tools in GripTruck, one layer at a time | Their tests pass under each sanitizer, on three systems | Step 4. OpenGrip agrees to the types |
| 6 | Finish Slang: one metadata vocabulary, one build script, the conformance suite, the missing backends | Section 5.2 has no open row | Step 5, and the Windows machine |
| 7 | Adoption in 2.x, for each tool that a library wants | The checks of section 6.3 pass | Step 5 |

## 8. Decisions for the developer

| # | Question | Answer or recommendation |
| --- | --- | --- |
| 1 | Does GripTruck become the source of the tools before 1.0? | **Decided 2026-12-29: no.** The libraries become specific first (section 6.1) |
| 2 | May work start on steps 1 and 2, locally and without a push? | **Decided 2026-12-29: yes** |
| 3 | Does FxGrip stay Objective-C? | Recommended: yes. It follows from decision 1 |
| 4 | Is DirectX 12 built in AEGrip first, as part of making it specific? | Recommended: yes. Only Adobe's hosts need it. GripTruck can take it over in step 6 |
| 5 | Are the examples in a repository of their own, `GripTruck-Examples`? | **Decided 2026-12-29: yes.** [GripTruck-Examples](https://github.com/belisoful/GripTruck-Examples) exists. Its examples come once step 5 has tools to show |

These follow the existing decisions, and I take them as settled unless the developer objects:

- MIT license, C++20, CMake, `griptruck::`, static libraries.
- No C interface and no Rust crate for GripTruck itself. OpenGrip has the C contract.
- OfxGrip's Full Check is the model: debug, address and thread sanitizers, x86_64, coverage, Linux, Windows.

## 9. Certain and open

**Is built.** It holds for every result of the comparison.

| Part | Why it is certain |
| --- | --- |
| Skeleton, layer check | OfxGrip and AEGrip use the same forms today |
| List of formats, test files | It records what exists |
| The common text of `GripKernel` | FxGrip's copy contains the others, and the outputs were compared |

**Waits for the comparison.** Every tool. The likely candidates are the units whose copies are nearly identical: codec, digest, UUID, JSON, numbers, property lists, rules, timecode, color gamut, transforms, multipole method, fonts, and image codecs.

**Waits for something else.**

| Part | Waits for |
| --- | --- |
| Row order, channel order, and alpha of Adobe frames | AEGrip's live tests from 2026-12-30. The engine supports each form, so a wrong guess changes AEGrip and not GripTruck |
| Which tools AEGrip changes during its live phase | The same tests |
| DirectX 12: the form of the host's frames, and how work joins the host's queue | A Windows machine with After Effects or Premiere |
| CUDA in After Effects and Premiere | The same, with an NVIDIA card |
| ARM on Windows | A machine. The code compiles in AEGrip and has never run |
| Windows and views on Linux | A choice of toolkit, and a Linux host with a display |
| Tracking on Windows and Linux | A model for the inference interface |
| The types that OpenGrip needs | OpenGrip's first adapter |

## 10. Examples

Tools have no host. So each example is a small program that a person can run, or a kernel that runs on every backend. All of them build on macOS, Windows, and Linux where the function exists.

| Example | Shows |
| --- | --- |
| `one-kernel` | One Slang kernel on every backend of the machine. It writes an image for each and a table with the differences and times |
| `native-kernel` | A Slang kernel beside a native Metal, CUDA, or OpenCL one, and the check that they agree |
| `own-backend` | A small backend written outside GripTruck, run through the conformance suite |
| `image-tool` | A command that reads, converts, compresses, and compares images |
| `value-gallery` | Curves, gradients, histograms, and paths drawn as images |
| `editor-window` | Each editor in a window, without a host. macOS and Windows |
| `text-and-fonts` | The font list and text as an image on each system |
| `particles` | A deterministic simulation that gives the same frames on every machine |
| `presets-and-channel` | Reading and writing a preset file, and two programs that talk through the channel |
| `license-check` | The built-in trial and file providers |
| `tiny-plugin` | Two loadable libraries with different GripTruck versions in one process. It shows the in-process rules |

`one-kernel` comes first, because it is also the tool for step 6.

The commit with the first example also brings `.github/workflows/ci.yml`. It follows GripTruck's workflow, checks out GripTruck as the sibling folder, and builds and tests on macOS, Linux, and Windows. Before that there is nothing to build, so a workflow would prove nothing.

Examples that are effects belong to OpenGrip-Examples and to the examples of the host libraries.

## 11. Risks

- **A move changes pixels or a file.** The baseline records, format tests, and the conformance suite run before and after.
- **The libraries drift further apart before the comparison.** That is wanted where a host gains from it. The format files show when a stored form drifts by accident.
- **Three libraries wait for one.** Adoption is a choice, and a library can pin an older GripTruck commit.
- **A tool grows host knowledge again.** The layer check rejects host headers, and a test searches the sources for host names in conditions.
- **AEGrip's live phase is short.** No step asks AEGrip for work before it ends.
- **Disk space on the development Mac.** A full set of OfxGrip's build folders does not fit beside the others. GripTruck keeps one local build folder and leaves the other configurations to CI.
