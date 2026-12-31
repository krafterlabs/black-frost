import pathlib
import re
import unittest

CONFIG = pathlib.Path(__file__).resolve().parents[2] / "config"
SETTINGS = ["engine.ini", "editor.ini"]


def sections(name="engine.ini"):
    found = {}
    for line in (CONFIG / name).read_text().splitlines():
        if line.startswith("["):
            comments, keys = found.setdefault(line.strip("[]"), ([], {}))
        elif found and line.startswith(";"):
            comments.append(line)
        elif found and "=" in line:
            key, value = line.split("=", 1)
            keys[key.strip()] = value.strip()
    return found


class EngineSettings(unittest.TestCase):
    def test_each_section_holds_its_keys(self):
        held = {section: list(keys) for section, (_, keys) in sections().items()}

        self.assertEqual(held["log"], ["file", "fileMegabytes", "fileCount"])
        self.assertEqual(held["logLevels"], ["engine", "base", "game"])

    def test_each_key_states_its_range_and_default(self):
        for name in SETTINGS:
            for section, (comments, keys) in sections(name).items():
                for key, value in keys.items():
                    with self.subTest(file=name, section=section, key=key):
                        stated = re.compile(rf"; {key}: .+\. Default {re.escape(value or 'empty')}\.( .+)?")

                        found = [line for line in comments if stated.fullmatch(line)]

                        self.assertEqual(len(found), 1)


if __name__ == "__main__":
    unittest.main()
