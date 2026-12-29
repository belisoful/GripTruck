# SPDX-License-Identifier: MIT
# Copyright © 2026 Belisoful
"""Checks the stored files, what the libraries read from them, and the results of the functions they share.

The records come from tests/formats/writers/make-files.py. A difference between the libraries is
allowed only where this file names it, so a new one shows up when the records are made again.
"""
import hashlib
import json
import pathlib
import unittest

HERE = pathlib.Path(__file__).resolve().parent
FILES = HERE / "files"
RECORD = json.loads((HERE / "files.json").read_text(encoding="utf-8"))["files"]
VECTORS = json.loads((HERE / "vectors.json").read_text(encoding="utf-8"))["vectors"]
DOCUMENT = (HERE.parents[1] / "Docs/Formats.md").read_text(encoding="utf-8")

# Extension: signature, bytes of the version number, and the versions that a library writes.
SIGNATURES = {
    "ogbt": (b"OGBT", 4, {1}), "ogcs": (b"OGCS", 4, {1}), "ogvd": (b"OGVD", 4, {1}), "oggr": (b"OGGR", 4, {1}), "oghl": (b"OGHL", 4, {1}),
    "ogpd": (b"OGPD", 4, {1}), "ogpi": (b"OGPI", 4, {1}), "ogot": (b"OGOT", 4, {1}), "ogsc": (b"OGSC", 4, {1}), "oguw": (b"OGUW", 4, {1}),
    "ogle": (b"OGLE", 2, {1}), "ogfd": (b"OGFD", 2, {1, 2}), "gflt": (b"GFLT", 2, {1}), "ogic": (b"OGIC", 2, {1, 2}),
    "ogci": (b"OGCI", 1, {1}), "ogz1": (b"OGz1", 1, {1}), "fxgz": (b"FxGz", 1, {1}),
}

LOSSLESS = ("payload.lz4", "payload.lzfse", "payload.lzma", "payload.zlib")
# (file, reader): the start of what the reader answers. Docs/Formats.md has the reason for each.
DIFFERENCES = {
    ("ofxgrip/frames.ogfd", "aegrip"): "refused",
    ("ofxgrip/picture.ogic", "aegrip"): "refused",
    ("aegrip/picture.ogic", "ofxgrip"): "refused",
    ("aegrip/warm.fxpreset", "ofxgrip"): "other values",
    ("aegrip/warm.fxpreset", "fxgrip"): "other values",
    **{(f"{writer}/{name}", "fxgrip"): "refused" for writer in ("ofxgrip", "aegrip") for name in LOSSLESS},
    **{(f"fxgrip/{name}", reader): "refused" for reader in ("ofxgrip", "aegrip") for name in LOSSLESS},
}

# FxGrip computes in 32-bit floats, so a difference is measured against the largest number of the result.
# It also rounds the luminance weights of Rec. 709 to four places, and continues sRGB below 0 as a straight line.
TOLERANCE = 3e-6
NUMBER_DIFFERENCES = {"luminance 709": 5e-5, "sRGB to linear -0.1": 0.003, "linear to sRGB -0.1": 1.0}


class FormatFiles(unittest.TestCase):
    def test_the_record_names_every_file_and_its_digest(self):
        found = {str(path.relative_to(FILES).as_posix()): hashlib.sha256(path.read_bytes()).hexdigest() for path in FILES.glob("*/*") if not path.name.startswith(".")}
        self.assertEqual(found, {name: entry["sha256"] for name, entry in RECORD.items()})

    def test_every_binary_form_starts_with_its_signature_and_a_known_version(self):
        seen = {suffix: set() for suffix in SIGNATURES}
        for name in RECORD:
            suffix = name.rsplit(".", 1)[1]
            if suffix in SIGNATURES:
                signature, width, versions = SIGNATURES[suffix]
                data = (FILES / name).read_bytes()
                with self.subTest(file=name):
                    self.assertEqual(data[:4], signature)
                    version = int.from_bytes(data[4:4 + width], "little")
                    self.assertIn(version, versions)
                    seen[suffix].add(version)
        self.assertEqual(seen, {suffix: versions for suffix, (_, _, versions) in SIGNATURES.items()})

    def test_the_list_of_formats_names_every_signature_and_extension(self):
        for suffix, (signature, _, _) in SIGNATURES.items():
            self.assertIn(f"`{signature.decode()}`", DOCUMENT)
        self.assertIn(".fxpreset", DOCUMENT)

    def test_a_library_reads_its_own_files(self):
        for name, entry in RECORD.items():
            with self.subTest(file=name):
                self.assertIn(entry["read"][name.split("/")[0]], ("close",) if name.endswith(".jpeg") else ("same",))

    def test_the_libraries_read_each_others_files_except_where_named(self):
        different = {}
        for name, entry in RECORD.items():
            for reader, answer in entry["read"].items():
                if answer != "same" and not (answer == "close" and name.endswith(".jpeg")):
                    different[(name, reader)] = answer
        self.assertEqual(set(different), set(DIFFERENCES))
        for key, answer in different.items():
            self.assertTrue(answer.startswith(DIFFERENCES[key]), f"{key}: {answer}")

    def test_both_cpp_libraries_write_the_same_bytes_except_where_named(self):
        other = [name.split("/")[1] for name, entry in RECORD.items() if name.startswith("ofxgrip/") and RECORD.get(name.replace("ofxgrip/", "aegrip/"), entry)["sha256"] != entry["sha256"]]
        self.assertEqual(sorted(other), ["frames.ogfd", "picture.ogic", "warm.fxpreset"])


class SharedFunctions(unittest.TestCase):
    def test_every_group_of_functions_has_results(self):
        for group in ("curve", "periodic curve", "timecode", "luminance", "to XYZ", "from XYZ", "gamut", "sRGB to linear", "linear to sRGB", "url", "random", "spread", "motion", "field multipole", "field direct"):
            found = [entry for name, entry in VECTORS.items() if name.startswith(group + " ")]
            self.assertTrue(found and all("aegrip" in entry and "fxgrip" in entry for entry in found), group)
        # FxGrip gets a gradient from its host, and applies levels in its kernels.
        for group in ("gradient", "levels"):
            self.assertTrue(any(name.startswith(group + " ") for name in VECTORS), group)

    def test_both_cpp_libraries_give_the_same_results(self):
        self.assertEqual([name for name, entry in VECTORS.items() if entry["aegrip"] not in ("same", 0.0)], [])

    def test_fxgrip_gives_the_same_results_except_where_named(self):
        for name, entry in VECTORS.items():
            found = entry.get("fxgrip", "same")
            with self.subTest(vector=name):
                if name in NUMBER_DIFFERENCES:
                    self.assertGreater(found, TOLERANCE)
                    self.assertLessEqual(found, NUMBER_DIFFERENCES[name])
                elif isinstance(found, float):
                    self.assertLessEqual(found, TOLERANCE * max(1.0, *(abs(float(number)) for number in entry["result"])))
                else:
                    self.assertEqual(found, "same")


if __name__ == "__main__":
    unittest.main()
