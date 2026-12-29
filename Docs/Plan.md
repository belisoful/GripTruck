# GripTruck Plan

Date: 2026-12-29. Status: a plan for review. No code exists. Section 8 lists the decisions the developer has to make.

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
- **Recommendation.** Make GripTruck the one source of the tools before any library reaches 1.0. The libraries keep generated copies in 1.x, so each stays self-contained. They link GripTruck directly in 2.x. Finish Slang after the tools have moved.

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

| Unit | Difference | Proposal for GripTruck |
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

The records of open fixes show the cost of copies. AEGrip's table marks 38 rows as open for OfxGrip, and OfxGrip's commit `6498029` has since ported fixes from that audit. Nobody can tell from the table which rows are still true.

### 2.3 What FxGrip can share

FxGrip's core is Objective-C, and its public API is Objective-C. It runs in its own process, so it does not need the in-process rules.

| Tool in FxGrip | Shares | Reason |
| --- | --- | --- |
| `GripKernel.slang`, embedded kernels | The file itself | Slang is the same in every library |
| Kernel layout, metadata, pipeline | The format and test vectors | The code is written on Metal and FxPlug types |
| Kernel build script | The script | Each library's script calls `slangc` in the same way |
| Preset files, property lists, instance channel, compressed image payloads | The format and test files | A file from one library must open in another |
| Curve and gradient tables, histogram levels, timecode, color matrices, rules, URL list | Test vectors | The same input must give the same numbers |
| Fast multipole method, particles, motion | Test vectors | Both are deterministic, and OfxGrip's is a port |
| Values saved in a project (curves, paths, frame data) | Nothing | FxGrip saves them as Cocoa archives, the C++ libraries as their own binary form. A project never crosses between hosts |
| Text, windows, inspector controls, live image views | Nothing | They are Cocoa views inside FxPlug's own process |
| StoreKit and FxFactory providers | The entitlement record's format | FxGrip links the stores directly |
| The two C++ adapters | The code itself | They carry about 40,000 lines each of the siblings' tools, byte for byte |

**Proposal.** FxGrip stays Objective-C and takes the module, the formats, and the test vectors. Its adapters take GripTruck's code through the libraries they copy. A later rewrite of FxGrip's core on C++ is possible and not planned.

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

OpenGrip can start before GripTruck exists. Its first trial uses the tools of the host library it is built on. Its 1.0 needs GripTruck and the 2.x host libraries. The types in its public API follow from step 3 of section 7, so `Types` and `Image` are agreed with OpenGrip before they are fixed.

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

The host library hands GripTruck an identity when it loads: the name for messages, the prefix of environment variables, and the prefix for window classes. The support, cache, and log folders come through the paths interface. OfxGrip and AEGrip pass the values they use now, so no folder moves.

### 4.5 Formats

A format is a promise to saved projects and files. It outlives the code.

- GripTruck gets a list of every stored format with its signature, version, and test files. The tools write fifteen signatures: fourteen begin with `OG`, and one is `GFLT`. They stay as they are.
- A reader accepts every version that a library has ever written.
- Test files come from OfxGrip, AEGrip, and FxGrip. A test fails when a reader stops accepting one.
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

- **The official module** is `GripTruck/kernels/GripKernel.slang`. Its base is FxGrip's version. Every library ships a byte-for-byte copy, and a check compares the hash.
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

Finishing Slang comes after the tools have moved (step 6 below). The engine moves as it is. Then one change to the module, the metadata, or a backend reaches every library at once. Before that, each change would have to be made in four copies.

One small part comes earlier: the text of `GripKernel` becomes identical in all libraries (step 2), so that the copies stop drifting.

## 6. Adoption

### 6.1 Version lines

The plan of October 2026 says that each 1.x is self-contained, that GripTruck is extracted from the three 1.x libraries, and that 2.x adopts it.

I would keep the first and the last part and change the middle one:

| Stage | Source of the tools | In a host library | Public API |
| --- | --- | --- | --- |
| Today | OfxGrip, and changes in each copy | Its own files | — |
| 0.x and 1.x | **GripTruck** | A generated copy under the library's own name and namespace | Unchanged |
| 2.x | GripTruck | Linked. The old names are aliases | Major version |

- **1.x stays self-contained.** A person who downloads OfxGrip 1.0 needs nothing else.
- **The method is proven.** AEGrip already imports 113 units this way, with a script, a pinned commit, and a check that rejects an edited copy. FxGrip's adapters do the same.
- **Why before 1.0.** 1.0 freezes the formats and names. The three implementations exist and nothing is released as 1.0, so this is the cheapest moment to settle them.
- **What it costs.** A tool is changed in GripTruck first and imported afterwards. That is one step more for each fix, and one place instead of four.

2.x brings one more gain: an image is then the same type in every library, and OpenGrip passes it on without a conversion.

### 6.2 Protection

- **Public API.** The import writes the same header paths and namespaces that exist now. In 2.x, `ofxgrip::Image` is an alias of `griptruck::Image`. Code that forward-declares such a class must include the header. That is why it is a major version.
- **Saved projects.** The format tests of section 4.5 and OfxGrip's baseline of saved projects run before and after each import.
- **Rendered pixels.** The conformance suite and OfxGrip's baseline records must not change in a move. A wanted change is a separate commit.
- **C contract and Rust.** Both sit above the tools and do not change.
- **Way back.** Each library pins a GripTruck commit. An import that fails is undone by the old pin.

### 6.3 Order

| Order | Library | Why |
| --- | --- | --- |
| 1 | OfxGrip | It is the origin of the files. It has the broadest tests: three systems in CI, every backend, and saved projects |
| 2 | AEGrip | It already imports by script. Only the source changes, and most of its patches disappear. It waits for its live phase |
| 3 | FxGrip's adapters | They copy OfxGrip and AEGrip, so they follow at their next import without extra work |
| 4 | FxGrip itself | The module, the build script, the formats, and the test vectors |

## 7. Steps

| # | Step | Done when | Needs |
| --- | --- | --- | --- |
| 1 | Skeleton: CMake presets, warnings as errors, sanitizers, layer check, CI for three systems, the rules for contributors, the import script | An empty library builds and tests on all three systems | A yes to start. CI needs the first push |
| 2 | Formats and vectors: the list of formats, test files from each library, one text of `GripKernel` | Each library reads the files of the others where section 2.3 says so | Decision 2. The test files come from the committed code of each library. AEGrip takes the new module after its live phase |
| 3 | Base, images and values, with the merges of section 2.2 | The units' tests pass under each sanitizer, on three systems | Decision 1. OpenGrip agrees to the types |
| 4 | Platform, overlay and editors, tracking, inference, channel, licensing, space | The same, and the class prefix check passes | Step 3 |
| 5 | The GPU engine as it is, with five backends | Every backend gives the results it gives in OfxGrip | Step 3, the Windows machine with the NVIDIA card |
| 5a | OfxGrip imports from GripTruck | Its Full Check passes, and its baseline records do not change | Steps 3 to 5 |
| 5b | AEGrip imports from GripTruck | Its tests pass without a patch for a tool | After its live phase |
| 6 | Finish Slang: one metadata vocabulary, one build script, the conformance suite, CUDA for AEGrip, DirectX 12 | Section 5.2 has no open row | Step 5. DirectX 12 needs a Windows machine |
| 7 | GripTruck 1.0. The host libraries release 1.0 with generated copies | The formats and the public API are frozen | Steps 1 to 6 |
| 8 | 2.x: the host libraries link GripTruck | No generated copy is left | OpenGrip's needs |

Steps 3 to 5 move one group at a time. A group is finished when OfxGrip could import it.

## 8. Decisions for the developer

| # | Question | Recommendation |
| --- | --- | --- |
| 1 | Does GripTruck become the source of the tools before 1.0, with generated copies in 1.x? The plan of October extracts it after 1.x | Yes. Section 6.1 gives the reasons |
| 2 | May work start on steps 1 and 2 now, locally and without a push? | Yes. Section 9 shows that their design is settled |
| 3 | Does FxGrip stay Objective-C and share the module, formats, and test vectors, with no C++ in its core? | Yes. A rewrite brings risk to the most mature library and no new feature |
| 4 | Is DirectX 12 built in GripTruck, after the conformance suite exists, instead of in AEGrip first? | Yes. CUDA comes first, because it exists and serves NVIDIA cards. DirectX 12 then covers the other cards |
| 5 | Are the examples in a repository of their own, `GripTruck-Examples`? | Yes. Locally first. Creating it on GitHub needs a separate yes |

These follow the existing decisions, and I take them as settled unless the developer objects:

- MIT license, C++20, CMake, `griptruck::`, static libraries.
- No C interface and no Rust crate for GripTruck itself. OpenGrip has the C contract.
- The stores live in GripTruck as separate libraries, because three hosts use them.
- OfxGrip's Full Check is the model: debug, address and thread sanitizers, x86_64, coverage, Linux, Windows.

## 9. Certain and open

**Could be built now.** Each part exists in at least two libraries and the copies agree, or a decision already covers it. The first three rows are steps 1 and 2 and need decision 2. The last two rows belong to steps 3 and 4 and also need decision 1.

| Part | Why it is certain |
| --- | --- |
| Skeleton, layer check, import script | OfxGrip and AEGrip use the same forms today |
| List of formats, test files | It records what exists |
| One text of `GripKernel` | FxGrip's copy contains the others, and the outputs were compared |
| Codec, digest, UUID, JSON, numbers, property lists, rules, timecode, color gamut, transforms | At most 4 changed lines per unit, most of them version notes. They need `Types`, whose merge is a plain union |
| Multipole method, fonts, image codecs, the tool window on Windows, SceneKit interaction, Vision tracking | Most of these units are identical. The largest difference is 15 lines |

**Waits for a decision.**

| Part | Decision |
| --- | --- |
| Moving any library to GripTruck | 1 |
| The start | 2 |
| FxGrip's core | 3 |
| DirectX 12 | 4 |

**Waits for something else.**

| Part | Waits for |
| --- | --- |
| Row order, channel order, and alpha of Adobe frames | AEGrip's live tests from 2026-12-30. The engine supports each form, so a wrong guess changes AEGrip and not GripTruck |
| Which tools AEGrip changes during its live phase | The same tests. AEGrip imports after them |
| DirectX 12: the form of the host's frames, and how work joins the host's queue | A Windows machine with After Effects or Premiere |
| CUDA in After Effects and Premiere | The same, with an NVIDIA card |
| ARM on Windows | A machine. The code compiles in AEGrip and has never run |
| Windows and views on Linux | A choice of toolkit, and a Linux host with a display |
| Tracking on Windows and Linux | A model for the inference interface |
| The 2.x aliases | OpenGrip's first adapter, which shows what it needs |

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

Examples that are effects belong to OpenGrip-Examples and to the examples of the host libraries.

## 11. Risks

- **A move changes pixels or a file.** The baseline records, format tests, and the conformance suite run before and after.
- **Three libraries wait for one.** A library can pin an older GripTruck commit and stay there.
- **A tool grows host knowledge again.** The layer check rejects host headers, and a test searches the sources for host names in conditions.
- **AEGrip's live phase is short.** No step asks AEGrip for work before it ends.
- **Disk space on the development Mac.** A full set of OfxGrip's build folders does not fit beside the others. GripTruck keeps one local build folder and leaves the other configurations to CI.
