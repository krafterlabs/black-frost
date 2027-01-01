import pathlib
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import project
import runner

COPIED = {
    "config/editor.ini": "config/editor.ini",
    "vendor/imgui/misc/fonts/Roboto-Medium.ttf": "fonts/Roboto-Medium.ttf",
    "vendor/imgui/docs/FONTS.md": "fonts/FONTS.md",
    "source/editor/assets/fa-solid-900.ttf": "fonts/fa-solid-900.ttf",
    "source/editor/assets/font-awesome-license.txt": "fonts/font-awesome-license.txt",
    "games/jet/assetsSrc/jet.glb": "assetsSrc/jet.glb",
}


class EditorFiles(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)
        self.resources = self.root / "editorApp"
        for name in COPIED:
            (self.root / name).parent.mkdir(parents=True, exist_ok=True)
            (self.root / name).write_text(name)

    def add(self):
        with mock.patch.object(project, "ROOT", self.root):
            runner.add_editor_files(self.root / "games" / "jet", self.resources)

    def test_the_editor_gets_its_settings_font_and_the_games_sources(self):
        self.add()

        for target in COPIED.values():
            self.assertTrue((self.resources / target).is_file(), target)

    def test_a_personal_file_that_was_removed_is_removed_from_the_editor(self):
        personal = self.root / "config" / "editorUser.ini"
        personal.write_text("[text]\nfontSize = 20\n")
        self.add()
        personal.unlink()

        self.add()

        self.assertFalse((self.resources / "config" / "editorUser.ini").exists())

    def test_the_editor_is_told_where_the_project_and_the_tool_are(self):
        self.add()

        written = (self.resources / "config" / "editorProject.ini").read_text()

        self.assertIn(f"folder = {self.root / 'games' / 'jet'}\n", written)
        self.assertIn(f"tool = {self.root / 'build' / 'sdk' / 'bin' / 'bfrostTool'}\n", written)

    def test_the_hub_is_told_where_the_projects_are(self):
        (self.root / "config" / "engine.ini").write_text("[window]\n")
        with mock.patch.object(project, "ROOT", self.root):
            runner.add_hub_files(self.resources)

        written = (self.resources / "config" / "editorProject.ini").read_text()

        self.assertEqual(written, f"[project]\nroot = {self.root}\n")
        self.assertTrue((self.resources / "config" / "engine.ini").is_file())

    def test_a_layout_saved_in_the_editor_survives_the_next_edit(self):
        self.add()
        saved = self.resources / "config" / "editorLayout.ini"
        saved.write_text("[panels]\nhidden = console\n")

        self.add()

        self.assertEqual(saved.read_text(), "[panels]\nhidden = console\n")


if __name__ == "__main__":
    unittest.main()
