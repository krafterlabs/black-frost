import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import rules


class SharedOwnership(unittest.TestCase):
    def test_adapter_code_is_checked(self):
        path = pathlib.Path("source/adapters/raylib/src/planted.cpp")

        found = list(rules.shared_ownership(path, "std::shared_ptr<int> x;\n"))

        self.assertEqual(found, ["shared ownership"])


class GameBuildIsolation(unittest.TestCase):
    def errors(self, path, text):
        return list(rules.game_build_reach(pathlib.Path(path), text))

    def test_engine_cmake_reaching_into_the_game_build_is_refused(self):
        for path, text in (
            ("CMakeLists.txt", "include(cmake/game/CMakeLists.txt)\n"),
            ("cmake/install.cmake", "install(FILES cmake/game/CMakeLists.txt DESTINATION game)\n"),
            ("cmake/engine.cmake", "include(${CMAKE_CURRENT_LIST_DIR}/game/tool.cmake)\n"),
            ("cmake/compiler/clang.cmake", "add_subdirectory(${PROJECT_SOURCE_DIR}/cmake/game)\n"),
        ):
            with self.subTest(path=path):
                errors = self.errors(path, text)

                self.assertEqual(len(errors), 1)

    def test_the_game_build_may_name_itself(self):
        errors = self.errors("cmake/game/tool.cmake", "install(FILES ${BFROST_SOURCE}/cmake/game/CMakeLists.txt)\n")

        self.assertEqual(errors, [])

    def test_engine_cmake_that_only_names_games_is_allowed(self):
        errors = self.errors("cmake/engine.cmake", "# a game links this\ninclude(cmake/modules.cmake)\n")

        self.assertEqual(errors, [])


class Pinned(unittest.TestCase):
    def errors(self, path, text):
        return list(rules.pinned(pathlib.Path(path), text))

    def test_a_build_input_named_by_tag_is_refused(self):
        for path, text in (
            (".github/workflows/a.yml", "      - uses: actions/checkout@v4\n"),
            (".github/workflows/a.yaml", "    uses: owner/repo/.github/workflows/b.yml@main\n"),
            (".devcontainer/Dockerfile", "FROM ubuntu:24.04\n"),
            (".devcontainer/devcontainer.json", '"features": {"ghcr.io/owner/features/node:1": {}}'),
        ):
            with self.subTest(path=path, text=text):
                errors = self.errors(path, text)

                self.assertEqual(len(errors), 1)

    def test_a_build_input_named_by_hash_is_allowed(self):
        digest = "sha256:" + "0" * 64
        for path, text in (
            (".github/workflows/a.yml", f"      - uses: actions/checkout@{'a' * 40} # v4.2.2\n"),
            (".github/workflows/a.yml", "      - uses: ./.github/actions/local\n"),
            (".devcontainer/Dockerfile", f"FROM ubuntu:24.04@{digest}\n"),
            (".devcontainer/devcontainer.json", f'"features": {{"ghcr.io/owner/features/node@{digest}": {{}}}}'),
        ):
            with self.subTest(path=path, text=text):
                errors = self.errors(path, text)

                self.assertEqual(errors, [])


class AdapterReach(unittest.TestCase):
    def test_runtime_naming_the_adapter_is_refused(self):
        path = pathlib.Path("source/runtime/src/planted.cpp")

        found = list(rules.adapter_reach(path, "#include <adapters/raylib.h>\nbfrost::raylib::Inflate();\n"))

        self.assertEqual(len(found), 2)

    def test_imgui_header_in_the_engine_is_refused(self):
        path = pathlib.Path("source/engine/application/src/planted.cpp")

        found = list(rules.adapter_reach(path, "#include <imgui.h>\n"))

        self.assertEqual(len(found), 1)

    def test_gizmo_header_in_the_engine_is_refused(self):
        path = pathlib.Path("source/engine/application/src/planted.cpp")

        found = list(rules.adapter_reach(path, "#include <ImGuizmo.h>\n"))

        self.assertEqual(len(found), 1)

    def test_imgui_header_in_an_adapter_is_refused(self):
        path = pathlib.Path("source/adapters/imgui/src/planted.cpp")

        found = list(rules.adapter_reach(path, "#include <imgui.h>\n"))

        self.assertEqual(len(found), 1)

    def test_imgui_header_in_the_editor_is_allowed(self):
        path = pathlib.Path("source/editor/src/planted.cpp")

        found = list(rules.adapter_reach(path, "#include <imgui.h>\n"))

        self.assertEqual(found, [])

    def test_library_header_in_a_game_is_refused(self):
        path = pathlib.Path("games/jetFighter/src/planted.cpp")

        found = list(rules.adapter_reach(path, "#include <raylib.h>\n"))

        self.assertEqual(len(found), 1)

    def test_adapter_and_its_tests_are_allowed(self):
        paths = [pathlib.Path("source/adapters/raylib/src/a.cpp"), pathlib.Path("tests/raylib/aTest.cpp")]

        found = [error for path in paths for error in rules.adapter_reach(path, "#include <raylib.h>\n")]

        self.assertEqual(found, [])
