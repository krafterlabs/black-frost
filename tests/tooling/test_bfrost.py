import contextlib
import importlib.machinery
import importlib.util
import io
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.dont_write_bytecode = True
ROOT = pathlib.Path(__file__).resolve().parents[2]
LOADER = importlib.machinery.SourceFileLoader("bfrost", str(ROOT / "bfrost"))
bfrost = importlib.util.module_from_spec(importlib.util.spec_from_loader("bfrost", LOADER))
LOADER.exec_module(bfrost)

import builder
import checker
import machine
import project


class CommandLine(unittest.TestCase):
    def test_format_runs_the_format_mode_of_the_lint_script(self):
        with mock.patch.object(project, "run") as run:
            bfrost.main(["format"])

        run.assert_called_once_with(project.ROOT / "tools" / "lint.sh", "format")

    def test_defaults(self):
        options = bfrost.parse(["build"])
        self.assertEqual((options.config, options.platform), ("debug", "mac"))

    def test_wrong_words_show_the_usage(self):
        for arguments in (
            ["nonsense"],
            ["run"],
            ["ship"],
            ["generate"],
            ["build", "--config", "fast"],
            [],
        ):
            with self.subTest(arguments=arguments), contextlib.redirect_stderr(io.StringIO()) as errors:
                with self.assertRaises(SystemExit) as stop:
                    bfrost.parse(arguments)
                self.assertEqual(stop.exception.code, 2)
                self.assertIn("usage: bfrost", errors.getvalue())

    def test_help_shows_the_build_choices(self):
        output = io.StringIO()

        with contextlib.redirect_stdout(output), self.assertRaises(SystemExit):
            bfrost.parse(["--help"])

        self.assertIn("CONFIG=debug|release|dist", output.getvalue())
        self.assertIn("PLATFORM=web", output.getvalue())

    def test_each_build_has_its_own_folder(self):
        with mock.patch.object(project.platform, "machine", return_value="arm64"):
            self.assertEqual(project.output_name("debug", "mac"), "Debug-macos-arm64")
        self.assertEqual(project.output_name("dist", "web"), "Dist-web-wasm32")


class Commands(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)
        (self.root / "games" / "jetFighter" / "build").mkdir(parents=True)
        (self.root / "games" / "jetFighter" / "game.json").write_text("{}")
        self.output = io.StringIO()
        self.patch(project, "ROOT", self.root)
        self.run_command = self.patch(project, "run")
        self.install = builder.install
        self.package_engine = self.patch(builder, "package_engine")
        self.build_tool = self.patch(builder, "build_tool")
        self.check_versions = self.patch(machine, "check_versions")

    def patch(self, target, name, *value, **options):
        patcher = mock.patch.object(target, name, *value, **options)
        self.addCleanup(patcher.stop)
        return patcher.start()

    def quietly(self, action, *arguments):
        with contextlib.redirect_stdout(self.output):
            return action(*arguments)

    def programs(self):
        return [pathlib.Path(str(call.args[0])).name for call in self.run_command.call_args_list]

    def test_setup_installs_only_what_is_missing(self):
        self.patch(machine, "submodules")
        self.patch(builder, "generate")
        self.patch(
            shutil,
            "which",
            lambda tool, **_: None if tool == "ninja" else "/usr/bin/tool",
        )

        self.quietly(machine.setup, ["build"])

        self.assertEqual(self.run_command.call_args.args, ("brew", "install", "ninja"))

    def test_setup_and_check_compare_the_pinned_versions(self):
        self.patch(machine, "submodules")
        self.patch(builder, "generate")
        self.patch(builder, "build")
        self.patch(shutil, "which", return_value="/usr/bin/tool")

        self.quietly(machine.setup, ["web"])
        self.quietly(checker.check, True)
        self.quietly(checker.check, False)

        jobs = [set(call.args[0]) for call in self.check_versions.call_args_list]
        self.assertEqual(jobs, [{"build", "web"}, {"build", "check"}, {"build", "check", "web"}])

    def test_setup_without_homebrew_names_what_to_install(self):
        self.patch(machine, "submodules")
        generate = self.patch(builder, "generate")
        self.patch(shutil, "which", return_value=None)

        with self.assertRaises(SystemExit) as error:
            self.quietly(machine.setup, ["web"])

        self.assertIn("emscripten", str(error.exception))
        generate.assert_not_called()

    def test_failing_tests_show_their_log(self):
        self.patch(builder, "compile_code", return_value="Debug")
        (self.root / "bin-int" / "Debug").mkdir(parents=True)

        def fail_tests(command, stdout, **_):
            stdout.write("boom: 1 of 2 failed")
            return mock.Mock(returncode=8)

        self.patch(builder.subprocess, "run", side_effect=fail_tests)

        with self.assertRaises(SystemExit) as error:
            self.quietly(builder.build, "debug", "mac")

        self.assertIn("boom", self.output.getvalue())
        self.assertIn("bin-int/Debug/test.log", str(error.exception))

    def test_build_says_the_profile_and_platform_first(self):
        said = []
        self.patch(builder, "compile_code", side_effect=lambda *_: said.append(self.output.getvalue()) or "Release")
        (self.root / "bin-int" / "Release").mkdir(parents=True)
        self.patch(
            builder.subprocess,
            "run",
            side_effect=lambda command, stdout, **_: stdout.write("tests passed") and mock.Mock(returncode=0),
        )

        self.quietly(builder.build, "release", "web")

        self.assertEqual(said, ["building release for web\n"])

    def test_run_with_debug_starts_the_debug_program_so_its_logs_reach_the_terminal(self):
        game = self.root / "games" / "jetFighter"
        (game / "game.json").write_text('{"name": "Jet"}')
        (game / "build" / "debug" / "bin").mkdir(parents=True)
        (game / "build" / "debug" / "bin" / "Jet").write_text("debug program")
        (game / "dist" / "Jet.app" / "Contents" / "MacOS").mkdir(parents=True)
        (game / "dist" / "Jet.app" / "Contents" / "MacOS" / "Jet").write_text("dist program")
        self.patch(sys, "platform", "darwin")
        self.patch(builder, "install")

        bfrost.main(["run", "jetFighter", "--config", "debug"])

        app = game / "build" / "debugApp" / "Jet.app"
        self.assertEqual((app / "Contents" / "MacOS" / "Jet").read_text(), "debug program")
        self.assertEqual(self.run_command.call_args, mock.call(app / "Contents" / "MacOS" / "Jet"))

    def test_run_without_a_config_opens_the_packaged_app(self):
        game = self.root / "games" / "jetFighter"
        (game / "game.json").write_text('{"name": "Jet"}')
        self.patch(sys, "platform", "darwin")
        self.patch(builder, "install")

        bfrost.main(["run", "jetFighter"])

        self.assertEqual(self.run_command.call_args, mock.call("open", "-n", game / "dist" / "Jet.app"))

    def test_all_sets_up_formats_then_runs_the_full_check(self):
        steps = []
        self.patch(machine, "setup", side_effect=lambda jobs: steps.append(f"setup {jobs}"))
        self.patch(checker, "format_code", side_effect=lambda: steps.append("format"))
        self.patch(checker, "check", side_effect=lambda quick: steps.append(f"check quick={quick}"))

        bfrost.main(["all"])

        self.assertEqual(steps, ["setup ['build', 'web', 'check']", "format", "check quick=False"])

    def test_quick_check_stops_before_the_other_builds(self):
        build = self.patch(builder, "build")

        checker.check(True)

        self.assertEqual(build.call_args_list, [mock.call("debug", "mac")])
        self.assertEqual(self.programs()[-1], "lint.sh")

    def test_full_check_builds_every_kind(self):
        build = self.patch(builder, "build")

        checker.check(False)

        built = [call.args for call in build.call_args_list]
        self.assertEqual(
            built,
            [
                ("debug", "mac"),
                ("release", "mac"),
                ("dist", "mac"),
                ("debug", "web"),
                ("dist", "web"),
            ],
        )
        ran = [" ".join(str(part) for part in call.args) for call in self.run_command.call_args_list]
        for step in ("rules.py", "unittest", "lint.sh web"):
            self.assertTrue(any(step in command for command in ran), step)

    def test_check_builds_the_tool_against_a_debug_package(self):
        self.patch(builder, "build")

        checker.check(True)

        sdk = self.root / "bin-int" / "tooling" / "sdk"
        self.package_engine.assert_called_once_with("debug", sdk)
        self.build_tool.assert_called_once_with("debug", sdk)

    def test_check_runs_the_game_tests_with_the_tool_it_built(self):
        self.patch(builder, "build")

        checker.check(True)

        tool = self.root / "bin-int" / "tooling" / "sdk" / "bin" / "bfrostTool"
        game = self.root / "bin-int" / "tooling" / "jetFighter"
        self.assertIn(mock.call(tool, "test", game), self.run_command.call_args_list)
        self.assertEqual([path.name for path in game.iterdir()], ["game.json"])

    def test_test_command_builds_only_the_debug_kind_and_skips_lint(self):
        build = self.patch(builder, "build")

        bfrost.main(["test"])

        self.assertEqual(build.call_args_list, [mock.call("debug", "mac")])
        self.assertEqual(self.programs()[-1], "bfrostTool")

    def test_install_packages_every_kind_and_builds_the_release_tool(self):
        self.quietly(self.install)

        sdk = self.root / "build" / "sdk"
        packaged = [call.args for call in self.package_engine.call_args_list]
        self.assertEqual(packaged, [("debug", sdk), ("release", sdk), ("dist", sdk)])
        self.build_tool.assert_called_once_with("release", sdk)

    def test_web_and_check_setups_also_install_the_build_tools(self):
        self.patch(machine, "submodules")
        self.patch(builder, "generate")
        self.patch(shutil, "which", lambda tool, **_: None if tool == "ninja" else "/usr/bin/tool")

        for job in ("web", "check"):
            with self.subTest(job=job):
                self.quietly(machine.setup, [job])

                self.assertEqual(self.run_command.call_args.args, ("brew", "install", "ninja"))

    def test_web_analysis_gets_the_emscripten_environment(self):
        self.patch(builder, "build")

        checker.check(False)

        last = self.run_command.call_args_list[-1]
        self.assertIn("EMSDK_PYTHON", last.kwargs["env"])

    def test_a_missing_file_is_not_called_a_missing_tool(self):
        self.patch(machine, "submodules")
        self.run_command.side_effect = FileNotFoundError(2, "no such file", "/gone/compile_commands.json")

        with self.assertRaises(SystemExit) as error:
            self.quietly(bfrost.main, ["build"])

        self.assertEqual(str(error.exception), "bfrost: not found: /gone/compile_commands.json")

    def test_the_staged_check_runs_the_copy_without_the_hook_variables(self):
        copy = self.root / "build" / "staged"
        self.patch(checker, "staged_copy", return_value=(copy, {"PATH": "x"}))

        bfrost.main(["check", "--staged"])

        self.run_command.assert_called_once_with(
            sys.executable, copy / "bfrost", "check", "--quick", cwd=copy, env={"PATH": "x"}
        )

    def test_a_missing_tool_points_to_setup(self):
        self.run_command.side_effect = FileNotFoundError(2, "no such file", "cmake")
        self.patch(machine, "submodules")

        with self.assertRaises(SystemExit) as error:
            self.quietly(bfrost.main, ["build"])

        self.assertEqual(str(error.exception), "bfrost: cmake is not installed: make setup")

    def test_a_failing_tool_passes_its_exit_code_on(self):
        self.run_command.side_effect = subprocess.CalledProcessError(3, "cmake")
        self.patch(machine, "submodules")

        with self.assertRaises(SystemExit) as error:
            self.quietly(bfrost.main, ["build"])

        self.assertEqual(error.exception.code, 3)


class RunGame(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)
        self.game = self.root / "games" / "jetFighter"
        self.game.mkdir(parents=True)
        (self.game / "game.json").write_text('{"name": "RimeRun"}')
        self.run_command = self.patch(project, "run")
        self.install = self.patch(builder, "install")
        self.patch(project, "ROOT", self.root)
        self.patch(sys, "platform", "darwin")

    def patch(self, target, name, *value):
        patcher = mock.patch.object(target, name, *value)
        self.addCleanup(patcher.stop)
        return patcher.start()

    def test_run_installs_packages_and_opens_a_new_copy_of_the_game(self):
        bfrost.main(["run", "jetFighter"])

        tool = self.root / "build" / "sdk" / "bin" / "bfrostTool"
        app = self.game / "dist" / "RimeRun.app"
        self.install.assert_called_once_with()
        self.assertEqual(
            self.run_command.call_args_list,
            [mock.call(tool, "package", self.game), mock.call("open", "-n", app)],
        )

    def test_edit_starts_the_editor_inside_a_copy_of_the_packaged_app(self):
        game = self.root / "games" / "jetFighter"
        (game / "game.json").write_text('{"name": "Jet"}')
        (game / "build" / "debug" / "bin").mkdir(parents=True)
        (game / "build" / "debug" / "bin" / "JetEditor").write_text("editor program")
        (game / "dist" / "Jet.app" / "Contents" / "MacOS").mkdir(parents=True)
        (game / "dist" / "Jet.app" / "Contents" / "MacOS" / "Jet").write_text("dist program")
        self.patch(sys, "platform", "darwin")
        self.patch(builder, "install")

        bfrost.main(["edit", "jetFighter"])

        app = game / "build" / "editorApp" / "Jet.app"
        self.assertEqual((app / "Contents" / "MacOS" / "JetEditor").read_text(), "editor program")
        self.assertEqual(self.run_command.call_args, mock.call(app / "Contents" / "MacOS" / "JetEditor"))

    def test_run_refuses_a_name_that_is_not_a_game_folder(self):
        for name in ("missing", "..", "../games/jetFighter", ""):
            with self.subTest(name=name):
                with self.assertRaises(SystemExit) as error:
                    bfrost.main(["run", name])

                self.assertIn("jetFighter", str(error.exception))
                self.install.assert_not_called()

    def test_run_off_a_mac_stops_before_building(self):
        self.patch(sys, "platform", "linux")

        with self.assertRaises(SystemExit) as error:
            bfrost.main(["run", "jetFighter"])

        self.assertIn("Mac", str(error.exception))
        self.install.assert_not_called()


class MakefileFrontDoor(unittest.TestCase):
    def recipe(self, *words):
        outer = ("MAKEFLAGS", "MAKEOVERRIDES", "CONFIG", "PLATFORM", "GAME", "PORT", "FOR")
        clean = {name: value for name, value in os.environ.items() if name not in outer}
        command = ["make", "-n", *words]
        return subprocess.run(command, cwd=ROOT, env=clean, capture_output=True, text=True, check=True).stdout

    def test_every_variable_reaches_the_tool(self):
        self.assertIn("--platform web", self.recipe("build", "PLATFORM=web"))
        self.assertIn("--config release", self.recipe("build", "CONFIG=release"))
        self.assertIn("--for web check", self.recipe("setup", "FOR=web check"))

    def test_run_passes_the_game_to_the_tool(self):
        self.assertIn("./bfrost run jetFighter", self.recipe("run", "GAME=jetFighter"))

    def test_all_calls_the_tool(self):
        self.assertIn("./bfrost all", self.recipe("all"))

    def test_generate_is_not_a_target(self):
        with self.assertRaises(subprocess.CalledProcessError):
            self.recipe("generate")

    def test_no_variable_means_no_option(self):
        self.assertNotIn("--", self.recipe("build"))


class PinnedVersions(unittest.TestCase):
    def warnings(self, printed, which="/usr/bin/tool"):
        output = io.StringIO()
        with mock.patch.object(project, "VERSIONS", {"cmake": "4.5.2"}):
            with mock.patch.object(shutil, "which", return_value=which), contextlib.redirect_stdout(output):
                with mock.patch.object(subprocess, "run", return_value=mock.Mock(stdout=printed, stderr="")):
                    machine.check_versions(["build"])
        return output.getvalue()

    def test_another_version_is_warned_about(self):
        self.assertEqual(self.warnings("cmake version 3.28.3\n"), "warning: cmake is 3.28.3, pinned 4.5.2\n")

    def test_the_pinned_version_is_silent(self):
        self.assertEqual(self.warnings("cmake version 4.5.2\n"), "")

    def test_an_unreadable_version_is_warned_about(self):
        self.assertEqual(self.warnings("oops"), "warning: cmake is unknown, pinned 4.5.2\n")

    def test_a_missing_tool_is_left_to_setup(self):
        self.assertEqual(self.warnings("", which=None), "")

    def test_the_dev_container_installs_the_pinned_versions(self):
        text = (ROOT / ".devcontainer" / "Dockerfile").read_text()

        installed = {name.lower(): version for name, version in re.findall(r"ARG (\w+)_VERSION=(\S+)", text)}

        self.assertEqual(installed, {name: project.VERSIONS[name] for name in installed})
        self.assertEqual(len(installed), 4)


class Housekeeping(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)

    def test_clean_moves_only_the_output_folders(self):
        for name in ("bin", "bin-int", "source"):
            (self.root / name).mkdir()
        with mock.patch.object(project, "ROOT", self.root), mock.patch.object(project, "run") as run:
            with mock.patch.object(shutil, "which", return_value="/usr/bin/trash"):
                with contextlib.redirect_stdout(io.StringIO()):
                    builder.clean()
        run.assert_called_once_with("trash", "bin", "bin-int")

    def test_clean_without_a_trash_command_removes_nothing(self):
        (self.root / "bin").mkdir()
        with mock.patch.object(project, "ROOT", self.root), mock.patch.object(project, "run") as run:
            with mock.patch.object(shutil, "which", return_value=None), self.assertRaises(SystemExit):
                builder.clean()
        run.assert_not_called()

    def test_only_missing_libraries_are_fetched(self):
        status = "-abc vendor/glm\n 123 vendor/raylib (6.0)\n"
        with mock.patch.object(project, "run", return_value=mock.Mock(stdout=status)) as run:
            machine.submodules()
        self.assertEqual(run.call_args.args[-2:], ("--", "vendor/glm"))

    def test_generate_leaves_the_build_settings_where_editors_look(self):
        def configure(*command, **options):
            if "cmake" in command:
                folder = command[command.index("-B") + 1]
                folder.mkdir(parents=True)
                (folder / "compile_commands.json").write_text(command[command.index("--preset") + 1])

        with mock.patch.object(project, "ROOT", self.root), mock.patch.object(project, "run", side_effect=configure):
            with mock.patch.object(machine, "submodules"):
                builder.generate("debug", "mac")
                builder.generate("release", "web")

        editor = self.root / "bin-int" / "editor"
        self.assertEqual((editor / "mac" / "compile_commands.json").read_text(), "bfrost-debug")
        self.assertEqual((editor / "web" / "compile_commands.json").read_text(), "bfrost-release")

    def test_setup_prepares_the_editor(self):
        with mock.patch.object(machine, "submodules"), mock.patch.object(project, "run"):
            self.addCleanup(mock.patch.stopall)
            mock.patch.object(machine, "check_versions").start()
            with mock.patch.object(shutil, "which", return_value="/usr/bin/tool"):
                with mock.patch.object(builder, "generate") as generate, contextlib.redirect_stdout(io.StringIO()):
                    machine.setup(["build", "web"])

        self.assertEqual(generate.call_args_list, [mock.call("debug", "mac"), mock.call("debug", "web")])


if __name__ == "__main__":
    unittest.main()
