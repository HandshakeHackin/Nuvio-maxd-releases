import importlib.util
from pathlib import Path
import tempfile
import unittest

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('versions', root/'tools/validate_app_version.py')
versions = importlib.util.module_from_spec(spec)
spec.loader.exec_module(versions)


class Versions(unittest.TestCase):
    def test_real_package_and_updater_match(self):
        self.assertTrue(versions.validate(root))

    def test_previous_stale_updater_identity_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            p = Path(directory)
            (p/'tools').mkdir()
            (p/'update').mkdir()
            (p/'tools/build_info.py').write_text("info={'version':'1.0.1.5-native-experimental','localTestBuild':{'revision':'1.0.1.5'}}")
            (p/'update/core.hpp').write_text('inline constexpr const char* current_version = "1.0.1.3";')
            with self.assertRaises(ValueError):
                versions.validate(p)

    def test_matching_updater_cannot_hide_wrong_build_revision(self):
        with tempfile.TemporaryDirectory() as directory:
            p = Path(directory)
            (p/'tools').mkdir()
            (p/'update').mkdir()
            (p/'tools/build_info.py').write_text("info={'version':'1.0.1.6-native-experimental','localTestBuild':{'revision':'1.0.1.5'}}")
            (p/'update/core.hpp').write_text('inline constexpr const char* current_version = "1.0.1.6";')
            with self.assertRaises(ValueError):
                versions.validate(p)


if __name__ == '__main__':
    unittest.main()
