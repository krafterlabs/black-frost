import pathlib
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest import mock

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import release


class Versioning(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)
        (self.root / "CMakeLists.txt").write_text("project(bfrost VERSION 0.1.0 LANGUAGES C CXX)\n")
        (self.root / "games" / "jet").mkdir(parents=True)
        (self.root / "games" / "jet" / "game.json").write_text('{\n    "name": "Jet",\n    "engine": "0.1.0"\n}\n')
        (self.root / "CHANGELOG.md").write_text("# Changelog\n\n## 0.1.0\n\n- start\n")

    def test_the_version_comes_from_the_root_cmake_file(self):
        found = release.version(self.root)

        self.assertEqual(found, "0.1.0")

    def test_a_tag_must_name_the_version(self):
        release.require_tag("v0.1.0", "0.1.0")

        for tag in ("0.1.0", "v0.1.1", "v0.1.0-rc1", ""):
            with self.subTest(tag=tag), self.assertRaises(SystemExit):
                release.require_tag(tag, "0.1.0")

    def test_the_next_version_follows_semantic_versioning(self):
        cases = {"patch": "0.1.1", "minor": "0.2.0", "major": "1.0.0", "0.3.2": "0.3.2"}

        for part, wanted in cases.items():
            self.assertEqual(release.next_version("0.1.0", part), wanted)

        for part in ("0.1.0", "0.0.9", "1.0", "big"):
            with self.subTest(part=part), self.assertRaises(SystemExit):
                release.next_version("0.1.0", part)

    def test_notes_group_conventional_titles(self):
        titles = ["feat(editor): add a thing (#3)", "fix: mend it", "docs: words", "feat!: drop it", "no type here"]

        notes = release.notes("0.2.0", titles)

        self.assertEqual(
            notes,
            "## 0.2.0\n\n### Breaking\n\n- drop it\n\n### Added\n\n- editor: add a thing (#3)\n\n"
            "### Fixed\n\n- mend it\n",
        )

    def test_bump_writes_the_version_the_games_and_the_changelog(self):
        release.bump(self.root, "minor", ["fix: mend it"])

        self.assertEqual(release.version(self.root), "0.2.0")
        self.assertIn('"engine": "0.2.0"', (self.root / "games" / "jet" / "game.json").read_text())
        changelog = (self.root / "CHANGELOG.md").read_text()
        self.assertLess(changelog.index("## 0.2.0"), changelog.index("## 0.1.0"))
        self.assertIn("- mend it", changelog)


class Archive(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)

    def test_a_licence_comment_of_embedded_code_is_collected(self):
        (self.root / "dr.h").write_text("/* A decoder. */\nint x;\n/*\nLicence: public domain.\n*/\n")
        (self.root / "plain.h").write_text("int y;\n")

        found = release.embedded_licences(self.root)

        self.assertIn("==== dr.h ====", found)
        self.assertIn("public domain", found)
        self.assertNotIn("plain.h", found)
        self.assertNotIn("A decoder", found)

    def test_debug_symbols_test_files_and_build_paths_are_refused(self):
        stage = self.root / "stage"
        (stage / "lib").mkdir(parents=True)
        (stage / "lib" / "ok.a").write_bytes(b"code")
        (stage / "game" / "template" / "tests").mkdir(parents=True)
        (stage / "game" / "template" / "tests" / "newGameTest.cpp").write_bytes(b"a new game's own test")
        release.require_clean(stage, self.root / "source")

        for name, body in (
            ("lib/a.a", b"x.debug_info"),
            ("include/appTest.cpp", b""),
            ("lib/b.a", str(self.root / "source").encode()),
        ):
            bad = stage / name
            bad.parent.mkdir(exist_ok=True)
            bad.write_bytes(body)
            with self.subTest(name=name), self.assertRaises(SystemExit):
                release.require_clean(stage, self.root / "source")

            bad.unlink()

    def test_debug_symbols_are_stripped_from_every_debug_library(self):
        stage = self.root / "stage"
        (stage / "bin").mkdir(parents=True)
        (stage / "debug" / "lib").mkdir(parents=True)
        for name in ("a.a", "b.so", "c.dylib", "d.h"):
            (stage / "debug" / "lib" / name).write_bytes(b"code")

        with mock.patch.object(release.project, "run") as ran:
            release.strip_debug(stage)

        stripped = sorted(call.args[-1].name for call in ran.call_args_list)
        self.assertEqual(stripped, ["a.a", "b.so", "c.dylib"])

    def test_the_archive_has_one_folder_and_a_checksum(self):
        stage = self.root / "blackfrost-0.1.0-linux-x86_64"
        (stage / "bin").mkdir(parents=True)
        (stage / "bin" / "bfrostTool").write_text("tool")

        archive = release.pack(stage, self.root / "out")

        with tarfile.open(archive) as packed:
            self.assertIn("blackfrost-0.1.0-linux-x86_64/bin/bfrostTool", packed.getnames())

        checksum = (self.root / "out" / f"{archive.name}.sha256").read_text().split()
        self.assertEqual(checksum[1], archive.name)
        self.assertEqual(len(checksum[0]), 64)


class InstallScript(unittest.TestCase):
    def test_the_installer_never_writes_over_a_folder(self):
        with tempfile.TemporaryDirectory() as folder:
            script = pathlib.Path(__file__).resolve().parents[2] / "tools" / "install.sh"

            done = subprocess.run(["sh", str(script), folder], capture_output=True, text=True)

        self.assertNotEqual(done.returncode, 0)
        self.assertIn("already there", done.stderr)


if __name__ == "__main__":
    unittest.main()
