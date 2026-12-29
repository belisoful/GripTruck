# SPDX-License-Identifier: MIT
# Copyright © 2026 Belisoful
"""Tests kernels/GripKernel.slang: its public names, and with GRIPTRUCK_SLANGC set, that it compiles for every target.

  GRIPTRUCK_SLANGC   The slangc executable. Without it the tests that compile are skipped.
"""
import json
import os
import pathlib
import re
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
MODULE = ROOT / "kernels/GripKernel.slang"
SLANGC = os.environ.get("GRIPTRUCK_SLANGC")
TARGETS = {"metal": [], "cpp": [], "cuda": [], "spirv": [], "hlsl": ["-profile", "sm_6_0"]}
# The contract. A name may join, and none may leave.
NAMES = """kGripTextureMapLimit kGripTileRowsAscend GripTileMap GripTile gripTileSize gripInsideTile gripImagePixel gripImageCoord
gripRect gripEllipse gripCircle gripStraight gripPremultiplied gripSampleCubic gripLevels gripTexCoord""".split()


class KernelModule(unittest.TestCase):
    def test_every_name_of_the_contract_is_public(self):
        text = MODULE.read_text(encoding="utf-8")
        public = set(re.findall(r"^public (?:static const \w+|struct|\w+) (\w+)", text, re.M))
        self.assertEqual(public, set(NAMES))
        used = (ROOT / "tests/kernels/EveryName.slang").read_text(encoding="utf-8")
        self.assertEqual([name for name in NAMES if name not in used and name not in ("GripTileMap",)], [])

    def compile(self, target, folder):
        reflection = pathlib.Path(folder) / f"{target}.json"
        command = [SLANGC, "-I", str(MODULE.parent), str(ROOT / "tests/kernels/EveryName.slang"), "-target", target, *TARGETS[target], "-entry", "fxGripKernel", "-stage", "compute",
                   "-reflection-json", str(reflection), "-o", str(pathlib.Path(folder) / f"kernel.{target}")]
        result = subprocess.run(command, capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("warning", result.stderr)
        return json.loads(reflection.read_text(encoding="utf-8"))

    @unittest.skipUnless(SLANGC, "GRIPTRUCK_SLANGC is not set")
    def test_the_module_compiles_for_every_target_with_the_same_tile(self):
        fields = {"destinationBounds": (0, 16), "pixelScale": (16, 8), "textureCount": (24, 4), "reserved": (28, 4), "textures": (32, 512), "imageBounds": (544, 16)}
        with tempfile.TemporaryDirectory() as folder:
            for target in TARGETS:
                with self.subTest(target=target):
                    tile = next(p for p in self.compile(target, folder)["parameters"] if p["name"] == "tile")
                    layout = tile["type"]["elementVarLayout"]
                    self.assertEqual(layout["binding"]["size"], 560)
                    self.assertEqual({f["name"]: (f["binding"]["offset"], f["binding"]["size"]) for f in layout["type"]["fields"]}, fields)


if __name__ == "__main__":
    unittest.main()
