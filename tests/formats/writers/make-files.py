#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright © 2026 Belisoful
"""Writes the stored forms with each host library, and lets every library read the files of the others.

  tests/formats/writers/make-files.py --ofxgrip <checkout> <commit> --aegrip <checkout> <commit>
                                      --fxgrip <folder with FxGrip.framework> <commit>
                                      --json <include folder of nlohmann/json 3.12> [--work <folder>] [--check]

It runs on a Mac, because FxGrip does. It compiles the committed sources of the two C++ libraries and links the
built FxGrip. The files go to tests/formats/files/<library>/, files.json gets their digests and what each
library read, and vectors.json gets the results of the functions that the libraries share. With --check nothing is written, and a difference from the recorded state fails.
"""
import argparse
import concurrent.futures
import hashlib
import io
import json
import pathlib
import subprocess
import sys
import tarfile
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
FILES = HERE.parent / "files"
RECORD = HERE.parent / "files.json"
VECTORS = HERE.parent / "vectors.json"
# The units behind the forms. The linker names a missing one.
UNITS = """Codec ColorGamut CompressedImage Curve CustomInterpolation Digest Error FlatType Fmm fmm/FmmExpansion fmm/FmmKernels fmm/FmmTree FrameData Gradient Histogram Image
ImageCompression ImageIOCodecs InferenceDiskCache JsonValue LicensingProviders LicensingSeam Number ObjectTrackerData ParticleInteraction Path
PathText Plist Scene SharedFile SimulationStore SpaceMath SpaceMotion Timecode Types UrlWhitelist Uuid Value ValueDictionary""".split()
FRAMEWORKS = ["Foundation", "AppKit", "CoreGraphics", "CoreText", "ImageIO", "CoreServices", "AVFoundation", "CoreMedia", "CoreVideo", "Metal", "QuartzCore", "Vision", "Security", "WebKit", "AVKit"]


def run(*command, **options):
    result = subprocess.run([str(part) for part in command], capture_output=True, text=True, check=False, **options)
    if result.returncode != 0:
        sys.exit(f"{' '.join(str(part) for part in command[:6])} ...\n{result.stderr[-4000:]}")
    return result.stdout


def cpp_program(name, checkout, commit, json_include, work):
    """The compiled CppForms for one C++ library."""
    source = work / name
    data = subprocess.run(["git", "-C", checkout, "archive", commit, "include", "src"], capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(data)) as archive:
        archive.extractall(source, filter="data")
    flags = ["-std=c++20", "-O0", "-ffp-contract=off", "-I", source / "include", "-I", source / "src", "-I", json_include]
    program = work / f"{name}.cpp"
    program.write_text((HERE / "CppForms.cpp").read_text(encoding="utf-8").replace("griplib", name), encoding="utf-8")
    for word, header, flag in (("UInt15", "core/Types.hpp", "-DGRIP_HAS_UINT15"), (" thumbnail;", "adapters/fxgrip/Preset.hpp", "-DGRIP_HAS_PRESET_MEDIA")):
        if word in (source / f"include/{name}" / header).read_text(encoding="utf-8"):
            flags.append(flag)
    flags.append(f'-DGRIP_WORK="{work / (name + "-work")}"')
    units = [unit for unit in (source / f"src/core/{unit}.cpp" for unit in UNITS) if unit.exists()]
    units += [source / "src/adapters/fxgrip/Preset.cpp", program]

    def compile_unit(unit):
        target = work / f"{name}-objects" / (unit.stem + ".o")
        target.parent.mkdir(exist_ok=True)
        run("clang++", *flags, "-w", "-c", unit, "-o", target)
        return target

    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        objects = list(pool.map(compile_unit, units))
    binary = work / f"{name}-forms"
    run("clang++", *objects, "-lcompression", *[part for framework in FRAMEWORKS for part in ("-framework", framework)], "-o", binary)
    return binary


def fxgrip_program(folder, work):
    binary = work / "fxgrip-forms"
    run("clang", "-fobjc-arc", "-F", folder, "-F", "/Library/Developer/SDKs/FxPlug.sdk/Library/Frameworks", HERE / "FxGripForms.m", "-framework", "FxGrip", "-framework", "CoreMedia", "-framework", "Foundation",
        f"-Wl,-rpath,{folder}", "-Wl,-rpath,/Library/Developer/Frameworks", "-o", binary)
    return binary


def vectors(programs):
    """The results of the first library, and for every other one the largest difference, or its own answers."""
    results = {name: dict(line.split("\t", 1) for line in run(program, "vectors", "-").splitlines()) for name, program in programs.items()}
    out = {}
    for name, text in results["ofxgrip"].items():
        entry = {"result": text.split("\t")}
        for library in ("aegrip", "fxgrip"):
            other = results[library].get(name)
            if other is None:
                continue
            try:
                pairs = list(zip(map(float, entry["result"]), map(float, other.split("\t")), strict=True))
                entry[library] = float(f"{max(abs(a - b) for a, b in pairs):.1g}")
            except ValueError:
                entry[library] = "same" if other == text else other.split("\t")
        out[name] = entry
    lost = set(results["aegrip"]) | set(results["fxgrip"])
    if lost - set(out):
        sys.exit(f"inputs that only one library has: {sorted(lost - set(out))}")
    return {"commits": {}, "vectors": out}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("ofxgrip", "aegrip", "fxgrip"):
        parser.add_argument(f"--{name}", nargs=2, required=True)
    parser.add_argument("--json", required=True)
    parser.add_argument("--work")
    parser.add_argument("--check", action="store_true")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=options.work) as folder:
        work = pathlib.Path(folder).resolve()
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            names = ("ofxgrip", "aegrip")
            programs = dict(zip(names, pool.map(lambda name: cpp_program(name, *getattr(options, name), pathlib.Path(options.json).resolve(), work), names)))
        programs["fxgrip"] = fxgrip_program(pathlib.Path(options.fxgrip[0]).resolve(), work)
        record = {"commits": {name: getattr(options, name)[1] for name in programs}, "files": {}}
        written = work / "files"
        for name, program in programs.items():
            (written / name).mkdir(parents=True)
            run(program, "write", written / name)
        for writer in programs:
            for file in sorted((written / writer).iterdir()):
                record["files"][f"{writer}/{file.name}"] = {"sha256": hashlib.sha256(file.read_bytes()).hexdigest(), "read": {}}
            for reader, program in programs.items():
                for line in run(program, "read", written / writer).splitlines():
                    name, found = line.split("\t", 1)
                    record["files"][f"{writer}/{name}"]["read"][reader] = found
        numbers = vectors(programs)
        numbers["commits"] = record["commits"]
        if options.check:
            if (record, numbers) != (json.loads(RECORD.read_text(encoding="utf-8")), json.loads(VECTORS.read_text(encoding="utf-8"))):
                sys.exit("the libraries write or read something else than files.json and vectors.json record")
            print("as recorded")
            return
        for name in programs:
            (FILES / name).mkdir(parents=True, exist_ok=True)
            for file in FILES.joinpath(name).iterdir():
                file.unlink()
            for file in (written / name).iterdir():
                (FILES / name / file.name).write_bytes(file.read_bytes())
        RECORD.write_text(json.dumps(record, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        lines = ",\n".join(f"    {json.dumps(name)}: {json.dumps(entry, ensure_ascii=False)}" for name, entry in numbers["vectors"].items())
        VECTORS.write_text(f'{{\n  "commits": {json.dumps(numbers["commits"])},\n  "vectors": {{\n{lines}\n  }}\n}}\n', encoding="utf-8")
        print(f"{len(record['files'])} files, {len(numbers['vectors'])} vectors")


if __name__ == "__main__":
    main()
