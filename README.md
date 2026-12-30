# GripTruck

The common tools of the Grip plug-in libraries, in C++20. GripTruck knows no plug-in host.

- **Universal code.** One source for every platform and every host.
- **Platform code.** The same functions implemented directly on macOS, Windows, and Linux.

**Status:** a project with its checks, and no tools yet. [FxGrip](https://github.com/belisoful/FxGrip),
[OfxGrip](https://github.com/belisoful/OfxGrip), and [AEGrip](https://github.com/belisoful/AEGrip) first become as
specific to their hosts as they can. Then the tools worth sharing come here. [Docs/Plan.md](Docs/Plan.md) has the order.

What is here today:

| Path | Contents |
| --- | --- |
| `Docs/Formats.md` | Every binary form and file that the libraries store |
| `tests/formats/` | Files that the libraries wrote, and the check of them |
| `kernels/GripKernel.slang` | The common text of the Slang kernel contract |
| `cmake/GripTruckLayers.cmake` | The layers, and the headers from outside that are allowed |

[GripTruck-Examples](https://github.com/belisoful/GripTruck-Examples) is the place for the examples. It has none yet.

## Build

CMake 3.24, Ninja, Python 3.9, and a C++20 compiler are needed.

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

## License

MIT. See [LICENSE](LICENSE).
