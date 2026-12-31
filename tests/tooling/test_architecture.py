import json
import pathlib
import sys
import tempfile
import unittest
import xml.dom.minidom

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import architecture

HEADER = """#pragma once
namespace bfrost
{
    class Window;

    struct Size
    {
    public:
        int Wide{0};
    };

    class Screen : public Window
    {
    public:
        Screen() = default;
        bool operator==(const Screen&) const = default;
        void Draw(const Size& size);

    private:
        struct Pixel
        {
            int Value = 0;
        };

        Size Last;
    };

    void Open(const char* title = "a { b");
}
"""


class Parsing(unittest.TestCase):
    def types(self, text):
        return {kind.name: kind for kind in architecture.parse_types("a.h", "base", text)}

    def test_every_type_is_found_and_a_forward_declaration_is_not(self):
        found = self.types(HEADER)

        self.assertEqual(sorted(found), ["Screen", "Screen::Pixel", "Size"])

    def test_bases_and_public_members_are_read(self):
        screen = self.types(HEADER)["Screen"]

        self.assertEqual(screen.bases, ["Window"])
        self.assertEqual(screen.members, ["Draw()"])

    def test_free_functions_are_the_ones_outside_every_type(self):
        found = architecture.free_functions(HEADER)

        self.assertEqual(found, ["Open"])


class Modules(unittest.TestCase):
    def test_the_editor_is_a_module_of_its_own(self):
        path = pathlib.PurePath("source/editor/src/panels/logPanel.h")

        module = architecture.module_of(path)

        self.assertEqual(module, "editor")


class Users(unittest.TestCase):
    def test_only_files_that_include_the_type_use_it(self):
        texts = {
            pathlib.Path("source/a/include/a/size.h"): "struct Size {};",
            pathlib.Path("source/a/src/real.cpp"): "#include <a/size.h>\nSize size;",
            pathlib.Path("source/a/src/other.cpp"): "int Size = 0;",
        }
        kind = architecture.parse_types(*list(texts)[:1], "a", "struct Size {};")[0]

        found = architecture.users(kind, texts, architecture.seen_by(texts))

        self.assertEqual(found, ["real"])


class Outputs(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = pathlib.Path(folder.name)
        self.put("source/engine/core/base/include/base/screen.h", HEADER)
        self.put("cmake/engine.cmake", "bfrost_add_module(base LAYER core)\n")
        described = ["why", "does"]
        self.notes = {
            "updatedAt": "2026-01-01",
            "modules": {"base": {"area": "Core", "why": "w", "provides": ["p"]}},
            "types": {"base": {name: described for name in ("Screen", "Screen::Pixel", "Size")}},
            "headers": {"source/engine/core/base/include/base/screen.h": "opens a window"},
        }
        self.pictures = {
            "system": {"title": "t", "boxes": [], "arrows": []},
            "sequences": [
                {
                    "file": "flow",
                    "title": "t",
                    "actors": ["a", "b"],
                    "steps": [["a", "b", "draw", "source/engine/core/base/include/base/screen.h", "Draw"]],
                }
            ],
        }

    def put(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def save(self):
        self.put("docs/architecture/notes.json", json.dumps(self.notes))
        self.put("docs/architecture/pictures.json", json.dumps(self.pictures))

    def errors(self):
        self.save()
        return list(architecture.stale(self.root))

    def test_written_outputs_are_not_stale_and_are_well_formed(self):
        self.save()

        architecture.write(self.root)

        self.assertEqual(list(architecture.stale(self.root)), [])
        for path in (self.root / "docs/diagrams").iterdir():
            xml.dom.minidom.parse(str(path))

    def test_a_tree_inside_a_build_folder_is_still_read(self):
        self.root = self.root / "build" / "staged"
        self.put("source/engine/core/base/include/base/screen.h", HEADER)
        self.put("cmake/engine.cmake", "bfrost_add_module(base LAYER core)\n")

        self.assertEqual(
            self.errors().count("docs/diagrams/classes-core.svg is stale: run python3 tools/architecture.py"), 1
        )
        self.assertNotIn("docs/architecture/notes.json: base Screen is not in the code", self.errors())

    def test_changed_code_makes_the_outputs_stale(self):
        self.save()
        architecture.write(self.root)
        self.put("source/engine/core/base/include/base/screen.h", HEADER.replace("Draw", "Paint"))
        self.pictures["sequences"][0]["steps"][0][4] = "Paint"

        errors = self.errors()

        self.assertIn("docs/diagrams/classes-core.svg is stale: run python3 tools/architecture.py", errors)

    def test_a_type_without_a_description_is_an_error(self):
        del self.notes["types"]["base"]["Size"]

        errors = self.errors()

        self.assertIn("docs/architecture/notes.json: describe base Size", errors)

    def test_a_description_of_a_type_that_is_gone_is_an_error(self):
        self.notes["types"]["base"]["Gone"] = ["why", "does"]

        errors = self.errors()

        self.assertIn("docs/architecture/notes.json: base Gone is not in the code", errors)

    def test_a_sequence_naming_a_call_that_is_gone_is_an_error(self):
        self.pictures["sequences"][0]["steps"][0][4] = "Vanished"

        errors = self.errors()

        self.assertTrue(any("Vanished" in error for error in errors), errors)

    def test_broken_notes_give_a_message(self):
        self.save()
        self.put("docs/architecture/notes.json", "{")

        errors = list(architecture.stale(self.root))

        self.assertEqual(len(errors), 1)
        self.assertIn("notes.json", errors[0])

    def test_an_extra_diagram_is_stale_and_removed_by_write(self):
        self.save()
        architecture.write(self.root)
        self.put("docs/diagrams/old.svg", '<svg data-generator="tools/architecture.py"/>')

        changed = architecture.write(self.root)

        self.assertEqual(changed, ["docs/diagrams/old.svg"])
        self.assertFalse((self.root / "docs/diagrams/old.svg").exists())

    def test_a_hand_drawn_diagram_is_left_alone(self):
        self.save()
        architecture.write(self.root)
        self.put("docs/diagrams/layers.drawio", "<mxfile/>")

        changed = architecture.write(self.root)

        self.assertEqual(changed, [])
        self.assertTrue((self.root / "docs/diagrams/layers.drawio").exists())

    def test_a_tree_without_the_notes_has_nothing_to_check(self):
        self.assertEqual(list(architecture.stale(self.root)), [])


if __name__ == "__main__":
    unittest.main()
