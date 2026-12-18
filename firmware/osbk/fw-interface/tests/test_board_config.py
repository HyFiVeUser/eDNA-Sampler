import ast
import subprocess
import sys
import unittest
from pathlib import Path


SRC_DIR = Path(__file__).resolve().parents[1] / "src"
if str(SRC_DIR) not in sys.path:
    sys.path.insert(0, str(SRC_DIR))

import board_config


class TestBoardConfigScript(unittest.TestCase):
    def setUp(self):
        self.module_path = str(SRC_DIR / "board_config.py")

    def test_main_prints_usage_for_missing_args(self):
        result = subprocess.run(
            [sys.executable, self.module_path],
            capture_output=True,
            text=True,
            check=False,
        )

        self.assertEqual(result.returncode, 1)
        self.assertIn("Usage: config_manager.py <variant> <minor> <fix> <batch>", result.stdout)

    def test_main_prints_resolved_config_for_valid_args(self):
        variant = "__unknown_variant_for_test__"

        result = subprocess.run(
            [sys.executable, self.module_path, variant, "1", "0", "12"],
            capture_output=True,
            text=True,
            check=False,
        )

        self.assertEqual(result.returncode, 0)


class TestBoardConfigRuntime(unittest.TestCase):
    @staticmethod
    def _fresh_manager():
        board_config._Borg._Borg__shared_state.clear()
        return board_config._ConfigManager()

    def test_unknown_variant_falls_back_to_base_layer(self):
        manager = self._fresh_manager()
        manager.initialise("__unknown_variant_for_test__", 1, 2, 3)
        self.assertEqual(manager._config, board_config.BASE_LAYER)

    def test_initialise_is_idempotent(self):
        manager = self._fresh_manager()
        manager.initialise("__unknown_variant_for_test__", 1, 2, 3)
        first_config = manager._config.copy()

        manager.initialise("purple", 1, 0, 12)

        self.assertEqual(manager._config, first_config)
        self.assertEqual(len(manager), len(first_config))


if __name__ == "__main__":
    unittest.main()
