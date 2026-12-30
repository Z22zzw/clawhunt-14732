"""Starter self-check: templates parse; unfinished TODOs report red.

Run: python3 -m unittest test_starter_todo -v
Expected on the untouched starter: test_templates_parse passes,
test_todos_filled FAILS listing what remains (that is the assignment).
"""
import json
import unittest
from pathlib import Path

DATA = Path(__file__).resolve().parents[1] / "LumingCampStarter" / "Content" / "Data"


def null_paths(obj, prefix=""):
    out = []
    if obj is None:
        return [prefix]
    if isinstance(obj, dict):
        for k, v in obj.items():
            out += null_paths(v, f"{prefix}.{k}" if prefix else k)
    elif isinstance(obj, list):
        for i, v in enumerate(obj):
            out += null_paths(v, f"{prefix}[{i}]")
    return out


class TestStarter(unittest.TestCase):
    def test_templates_parse(self):
        for name in ("moves.template.json", "stages.template.json"):
            data = json.loads((DATA / name).read_text(encoding="utf-8"))
            self.assertIn("schema", data)

    def test_todos_filled(self):
        remaining = []
        for name in ("moves.template.json", "stages.template.json"):
            data = json.loads((DATA / name).read_text(encoding="utf-8"))
            remaining += [f"{name}:{p}" for p in null_paths(data)]
        self.assertEqual(remaining, [],
                         "unfilled TODO fields:\n" + "\n".join(remaining))


if __name__ == "__main__":
    unittest.main(verbosity=2)
