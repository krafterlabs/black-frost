import importlib.machinery
import importlib.util
import pathlib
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
import project
import runner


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
        bfrost.main(["run", "jetFighter", "--config", "dist"])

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
        (game / "build" / "release" / "bin").mkdir(parents=True)
        (game / "build" / "release" / "bin" / "JetEditor").write_text("editor program")
        (game / "dist" / "Jet.app" / "Contents" / "MacOS").mkdir(parents=True)
        (game / "dist" / "Jet.app" / "Contents" / "MacOS" / "Jet").write_text("dist program")
        self.patch(sys, "platform", "darwin")
        self.patch(builder, "install")

        bfrost.main(["edit", "jetFighter"])

        app = game / "build" / "editorApp" / "Jet.app"
        self.assertEqual((app / "Contents" / "MacOS" / "JetEditor").read_text(), "editor program")
        self.assertEqual(self.run_command.call_args, mock.call(app / "Contents" / "MacOS" / "JetEditor"))

    def test_edit_without_a_game_opens_the_projects_screen(self):
        hub = self.patch(runner, "hub")

        bfrost.main(["edit"])

        hub.assert_called_once_with()

    def test_run_refuses_a_name_that_is_not_a_game_folder(self):
        for name in ("missing", "..", "../games/jetFighter", ""):
            with self.subTest(name=name):
                with self.assertRaises(SystemExit) as error:
                    bfrost.main(["run", name])

                self.assertIn("jetFighter", str(error.exception))
                self.install.assert_not_called()

    def test_run_off_a_mac_starts_the_program_without_the_mac_opener(self):
        game = self.root / "games" / "jetFighter"
        (game / "game.json").write_text('{"name": "Jet"}')
        self.patch(sys, "platform", "linux")
        self.patch(builder, "install")

        bfrost.main(["run", "--config", "dist"])

        self.assertEqual(
            self.run_command.call_args, mock.call(game / "dist" / "Jet.app" / "Contents" / "MacOS" / "Jet")
        )


if __name__ == "__main__":
    unittest.main()
