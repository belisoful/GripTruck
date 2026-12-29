# SPDX-License-Identifier: MIT
# Copyright © 2026 Belisoful
"""Tests cmake/GripTruckCheckLayers.cmake on small source trees, one for each rule."""
import os
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
CMAKE = os.environ.get("GRIPTRUCK_CMAKE", "cmake")
LISTS = """
set(GRIPTRUCK_LAYER_ORDER base values)
set(GRIPTRUCK_LAYER_base core/Low mac/Low)
set(GRIPTRUCK_LAYER_values core/High)
set(GRIPTRUCK_OUTSIDE_HEADERS "Metal/.*\\\\.hpp" "windows\\\\.h")
"""


class LayerCheck(unittest.TestCase):
    def check(self, **changes):
        files = {
            "cmake/GripTruckLayers.cmake": LISTS,
            "include/griptruck/core/Low.hpp": "#include <vector>\n#include <Metal/Metal.hpp>\n",
            "src/mac/Low.mm": '#include "Low.hpp"\n',
            "src/mac/Low.hpp": "#import <griptruck/core/Low.hpp>\n",
            "src/core/High.cpp": "#include <griptruck/core/Low.hpp>\n#include <windows.h>\n",
        }
        files.update({key.replace("__", "/").replace("_dot_", "."): text for key, text in changes.items()})
        with tempfile.TemporaryDirectory() as folder:
            for path, text in files.items():
                if text is not None:
                    file = pathlib.Path(folder) / path
                    file.parent.mkdir(parents=True, exist_ok=True)
                    file.write_text(text, encoding="utf-8")
            result = subprocess.run([CMAKE, f"-DGRIPTRUCK_ROOT={pathlib.Path(folder).as_posix()}", "-P", str(ROOT / "cmake/GripTruckCheckLayers.cmake")],
                                    capture_output=True, text=True, check=False)
        # CMake wraps and indents a message.
        return result.returncode, " ".join(result.stderr.split())

    def assertProblem(self, expected, **changes):
        code, text = self.check(**changes)
        self.assertNotEqual(code, 0)
        self.assertIn(expected, text)

    def test_a_clean_tree_passes(self):
        self.assertEqual(self.check(), (0, ""))

    def test_the_repository_passes(self):
        result = subprocess.run([CMAKE, f"-DGRIPTRUCK_ROOT={ROOT.as_posix()}", "-P", str(ROOT / "cmake/GripTruckCheckLayers.cmake")], capture_output=True, text=True, check=False)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_an_include_of_a_higher_layer_fails(self):
        self.assertProblem("a layer above", src__core__Low_dot_cpp="#include <griptruck/core/High.hpp>\n")

    def test_an_include_through_a_parent_folder_finds_its_layer(self):
        self.assertEqual(self.check(src__core__High_dot_hpp="", src__mac__Low_dot_hpp="", src__core__High_dot_cpp='#include "../mac/Low.hpp"\n'), (0, ""))
        self.assertProblem("a layer above", src__core__High_dot_hpp="", src__mac__Low_dot_mm='#include "../core/High.hpp"\n')

    def test_a_header_from_outside_that_is_not_listed_fails(self):
        self.assertProblem("ofxCore.h, which", src__core__Low_dot_cpp="#include <ofxCore.h>\n")
        self.assertProblem("Host/Effect.h, which", src__core__Low_dot_cpp='#  include "Host/Effect.h"\n')

    def test_a_file_without_a_layer_fails(self):
        self.assertProblem("src/core/New.cpp belongs to no layer", src__core__New_dot_cpp="")

    def test_an_include_of_a_file_without_a_layer_fails(self):
        self.assertProblem("core/New.hpp, which belongs to no layer", src__core__Low_dot_cpp="#include <griptruck/core/New.hpp>\n")

    def test_a_listed_unit_without_a_file_fails(self):
        self.assertProblem("lists core/High, which has no file", src__core__High_dot_cpp=None)

    def test_the_name_of_a_host_in_a_text_fails(self):
        self.assertProblem("names a plug-in host", src__core__Low_dot_cpp='bool b = id == "com.apple.FinalCut";\n')
        self.assertEqual(self.check(src__core__Low_dot_cpp="// Final Cut Pro reads this.\n")[0], 0)


if __name__ == "__main__":
    unittest.main()
