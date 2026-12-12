#!/usr/bin/env python3
"""Synthetic coverage checks for the original-data inventory capture validators."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import integration_widescreen as integration


class InventoryCaptureValidationTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.output = Path(self.temporary.name)
        result = {"status": "passed", "layouts": 4, "panels": 2, "brothers": 3,
                  "moves": 96, "swaps": 24, "cancels": 288, "wheel_checks": 168,
                  "redraw_checks": 264, "click_checks": 72, "save_load_checks": 24,
                  "captures": 24, "fixture_restored": True}
        (self.output / "spell-order.json").write_text(json.dumps(result))
        for wide, width in ((0, 640), (1, 854)):
            pixels = f"P6\n{width} 480\n255\n".encode() + bytes(width * 480 * 3)
            for sidebar in range(2):
                for panel in range(2):
                    for brother in range(3):
                        name = f"spell-order-{wide}-{sidebar}-{panel}-{brother}.ppm"
                        (self.output / name).write_bytes(pixels)

    def test_all_spell_panel_combinations(self):
        result = integration.validate_spell_ordering(self.output)
        self.assertEqual(result["captures"], 24)

    def test_missing_group_panel_is_rejected(self):
        (self.output / "spell-order-1-1-1-2.ppm").unlink()
        with self.assertRaises(FileNotFoundError):
            integration.validate_spell_ordering(self.output)

    def test_wrong_aspect_is_rejected(self):
        classic = (self.output / "spell-order-0-0-0-0.ppm").read_bytes()
        (self.output / "spell-order-1-1-1-2.ppm").write_bytes(classic)
        with self.assertRaises(AssertionError):
            integration.validate_spell_ordering(self.output)


if __name__ == "__main__":
    unittest.main()
