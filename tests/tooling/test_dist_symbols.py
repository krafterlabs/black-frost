import os
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
PROJECT = f"""cmake_minimum_required(VERSION 3.28)
project(probe LANGUAGES CXX)
include("{ROOT.as_posix()}/cmake/settings.cmake")
add_executable(probe main.cpp)
"""
SOURCE = """__attribute__((noinline)) int ProbeSymbolName(int value) { return value * 3; }
int main(int count, char**) { return ProbeSymbolName(count) == 3 ? 0 : 1; }
"""


class DistProgram(unittest.TestCase):
    def test_a_dist_program_holds_no_function_names(self):
        with tempfile.TemporaryDirectory() as folder:
            source = pathlib.Path(folder)
            (source / "CMakeLists.txt").write_text(PROJECT)
            (source / "main.cpp").write_text(SOURCE)
            compiler = os.environ.get("CXX", "clang++")
            configure = ["cmake", "-G", "Ninja", "-S", folder, "-B", source / "build", "-DBFROST_KIND=dist"]
            build = ["cmake", "--build", source / "build"]

            subprocess.run([*configure, f"-DCMAKE_CXX_COMPILER={compiler}"], check=True, capture_output=True)
            subprocess.run(build, check=True, capture_output=True)
            program = (source / "build" / "bin" / "probe").read_bytes()

            self.assertFalse(b"ProbeSymbolName" in program, "the program holds a function name")


if __name__ == "__main__":
    unittest.main()
