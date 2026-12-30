import os
import pathlib
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import checker
import project


class StagedCopy(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.library = pathlib.Path(folder.name) / "library"
        self.root = pathlib.Path(folder.name) / "root"
        hook = {name for name in os.environ if name.startswith("GIT_")}
        self.clean = {name: value for name, value in os.environ.items() if name not in hook}
        self.clean |= {"GIT_AUTHOR_NAME": "a", "GIT_AUTHOR_EMAIL": "a@b", "GIT_COMMITTER_NAME": "a"}
        self.clean |= {"GIT_COMMITTER_EMAIL": "a@b"}
        self.library.mkdir()
        self.git(self.library, "init", "-q")
        (self.library / "library.h").write_text("pinned")
        self.git(self.library, "add", ".")
        self.git(self.library, "commit", "-qm", "library")
        self.root.mkdir()
        self.git(self.root, "init", "-q")
        self.git(
            self.root, "-c", "protocol.file.allow=always", "submodule", "add", "-q", self.library, "vendor/library"
        )
        (self.root / ".gitignore").write_text("/build/\n/bin-int/\n")
        (self.root / "code.cpp").write_text("staged")
        (self.root / "gone.cpp").write_text("gone")
        self.git(self.root, "add", ".")
        (self.root / "code.cpp").write_text("unfinished")
        (self.root / "new.cpp").write_text("untracked")
        patcher = mock.patch.object(project, "ROOT", self.root)
        patcher.start()
        self.addCleanup(patcher.stop)
        hooked = {"GIT_DIR": str(self.root / ".git"), "GIT_INDEX_FILE": str(self.root / ".git" / "index")}
        patcher = mock.patch.dict(os.environ, hooked)
        patcher.start()
        self.addCleanup(patcher.stop)

    def git(self, folder, *words):
        command = ["git", "-C", folder, *words]
        return subprocess.run(command, env=self.clean, capture_output=True, text=True, check=True).stdout

    def test_holds_what_is_staged_and_leaves_the_work_alone(self):
        before = self.git(self.root, "status", "--porcelain")

        copy, _ = checker.staged_copy()

        self.assertEqual((copy / "code.cpp").read_text(), "staged")
        self.assertFalse((copy / "new.cpp").exists())
        self.assertEqual((copy / "vendor" / "library" / "library.h").read_text(), "pinned")
        self.assertTrue(self.git(copy, "submodule", "status").startswith(" "))
        self.assertEqual((self.root / "code.cpp").read_text(), "unfinished")
        self.assertEqual(self.git(self.root, "status", "--porcelain"), before)

    def test_a_second_copy_follows_the_index_and_keeps_the_build_cache(self):
        copy, _ = checker.staged_copy()
        (copy / "bin-int").mkdir()
        (copy / "bin-int" / "cache").write_text("kept")
        (copy / "code.cpp").write_text("changed by a check")
        (copy / "leftover.svg").write_text("redrawn")
        kept = (copy / ".gitignore").stat().st_mtime_ns
        self.git(self.root, "rm", "-q", "--cached", "gone.cpp")

        checker.staged_copy()

        self.assertEqual((copy / "code.cpp").read_text(), "staged")
        self.assertFalse((copy / "gone.cpp").exists())
        self.assertFalse((copy / "leftover.svg").exists())
        self.assertEqual((copy / "bin-int" / "cache").read_text(), "kept")
        self.assertEqual((copy / ".gitignore").stat().st_mtime_ns, kept)


if __name__ == "__main__":
    unittest.main()
