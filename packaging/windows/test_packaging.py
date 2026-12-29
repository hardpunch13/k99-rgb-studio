"""Portable subset of the native Windows packaging checks."""
import importlib.util
from pathlib import Path
from unittest import TestCase, main
from tempfile import TemporaryDirectory
import hashlib
import zipfile

spec = importlib.util.spec_from_file_location("buildkit", Path(__file__).with_name("package.py"))
kit = importlib.util.module_from_spec(spec)
spec.loader.exec_module(kit)

class PackagingTests(TestCase):
    def test_upstream_win64_dependency_machines(self):
        for name in [
            "dependencies/hidapi-hotplug-win/x64/hidapi-hotplug.dll",
            "dependencies/libusb-1.0.27/VS2019/MS64/dll/libusb-1.0.dll",
        ]:
            with self.subTest(name=name):
                kit.verify_amd64(kit.ROOT / name)

    def test_x86_dependency_is_rejected(self):
        with self.assertRaises(ValueError):
            kit.verify_amd64(kit.ROOT / "dependencies/hidapi-hotplug-win/x86/hidapi-hotplug.dll")

    def test_generated_makefile_dependency_paths_fail_closed(self):
        spec = importlib.util.spec_from_file_location("deps", Path(__file__).with_name("build-mbedtls.py"))
        deps = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(deps)
        with TemporaryDirectory() as d:
            deps.ROOT = Path(d)
            makefile = deps.ROOT / "Makefile"
            paths = (
                "mbedtls-3.6.6/install/include", "mbedtls-3.6.6/install/lib",
                "pawniolib-aef64eb/install/include", "pawniolib-aef64eb/install/lib",
                "pawniolib-aef64eb/install/bin/pawniolib.dll",
            )
            makefile.write_text("\n".join(paths), encoding="ascii")
            deps.verify_qmake()
            makefile.write_text("\n".join(paths) + "\nmbedtls-3.2.1/include", encoding="ascii")
            with self.assertRaises(RuntimeError):
                deps.verify_qmake()
            makefile.write_text("\n".join(paths[:-1]), encoding="ascii")
            with self.assertRaises(RuntimeError):
                deps.verify_qmake()

    def test_smoke_environment_windows_case_insensitivity(self):
        for root_key in ("SYSTEMROOT", "SystemRoot", "systemroot"):
            with self.subTest(root_key=root_key):
                root = str(Path("C:/Windows"))
                env = kit.smoke_environment({root_key: root, "Path": "Qt SDK",
                    "Qt6_DIR": "Qt SDK", "Qt_PLUGIN_PATH": "plugins",
                    "QML2_IMPORT_PATH": "qml", "TEMP": "tmp"})
                self.assertEqual(env["SYSTEMROOT"], root)
                self.assertEqual(env["PATH"], kit.os.pathsep.join(
                    map(str, (Path(root) / "System32", Path(root)))))
                self.assertEqual(env["TEMP"], "tmp")
                self.assertFalse(any(key.startswith(("QT_", "QT6_", "QML")) for key in env))

    def test_archive_roundtrip(self):
        with TemporaryDirectory() as d:
            root = Path(d)
            stage = root / "stage"
            stage.mkdir()
            (stage / "platforms").mkdir()
            (stage / "platforms/qwindows.dll").write_bytes(b"fixture")
            (stage / "README.txt").write_text("fixture", encoding="ascii")
            result = kit.archive(stage, root)
            self.assertEqual(kit.digest(result), hashlib.sha256(result.read_bytes()).hexdigest())
            with zipfile.ZipFile(result) as z:
                self.assertEqual(z.testzip(), None)
                self.assertEqual(z.read(kit.NAME + "/platforms/qwindows.dll"), b"fixture")
                self.assertEqual(len(z.namelist()), 2)

if __name__ == "__main__":
    main(verbosity=2)
