import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import guide

PAGE = (
    '---\ntitle: "Renderer"\n---\n# Renderer\n\nDraws.\n\n## Sign-off\n\n| Developer |\n|---|\n| Someone |\n\n## Next\n'
)
NOTES = {"types": {"base": {"Config": ["why", "does"]}}}
ENGINE = {"files": {"source/a.cpp": {"does": "x", "why": "y"}, "source/gone.cpp": {"does": "x", "why": "y"}}}
FLOWS = {"flows": [{"id": "one", "steps": [{"file": "source/a.cpp", "line": 9}]}]}
PICTURE = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="-0.5 -0.5 640 480"><text>System map</text></svg>'


class Building(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)
        self.out = self.root / "bin" / "guide"
        files = {
            ".gitignore": "/bin/\n",
            "docs/guide/index.html": "<!DOCTYPE html>",
            "docs/guide/style.css": "body{}",
            "docs/guide/app.js": "start();",
            "docs/guide/engine.json": json.dumps(ENGINE),
            "docs/guide/game.json": json.dumps({"files": {}}),
            "docs/guide/flows.json": json.dumps(FLOWS),
            "docs/architecture/notes.json": json.dumps(NOTES),
            "docs/design/renderer.md": PAGE,
            "docs/handover.md": "# Handover\n",
            "docs/diagrams/system-map.svg": PICTURE,
            "README.md": "# Blackfrost\n",
            "source/a.cpp": "int a;\n",
            "source/b.cpp": "int b;\n",
        }
        for name, text in files.items():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, "utf-8")
        for words in (
            ["init", "-q"],
            ["add", "."],
            ["-c", "user.name=a", "-c", "user.email=a@b", "commit", "-qm", "a"],
        ):
            subprocess.run(["git", *words], cwd=self.root, check=True)

    def read(self, name):
        return json.loads((self.out / "data" / name).read_text("utf-8"))

    def test_the_page_and_its_data_are_written(self):
        out = self.out

        guide.build(self.root, out)

        self.assertEqual((out / "app.js").read_text("utf-8"), "start();")
        self.assertTrue((out / "diagrams" / "system-map.svg").is_file())
        self.assertEqual(self.read("classes.json"), NOTES["types"])
        self.assertEqual(
            self.read("meta.json")["diagrams"], [{"file": "system-map.svg", "title": "System map", "width": 640}]
        )

    def test_docs_leave_out_the_handover_and_sign_offs(self):
        out = self.out

        guide.build(self.root, out)

        docs = self.read("docs.json")
        self.assertEqual([doc["path"] for doc in docs], ["README.md", "docs/design/renderer.md"])
        self.assertEqual(docs[1]["title"], "Renderer")
        self.assertNotIn("Someone", docs[1]["text"])
        self.assertIn("## Next", docs[1]["text"])

    def test_stale_explanations_are_reported(self):
        out = self.out

        warnings = guide.build(self.root, out)

        self.assertIn("source/b.cpp has no explanation", warnings)
        self.assertIn("source/gone.cpp is explained but does not exist", warnings)
        self.assertIn("flow one points past the end of source/a.cpp", warnings)


if __name__ == "__main__":
    unittest.main()
