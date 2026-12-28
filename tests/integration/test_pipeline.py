"""Packaging and build identity regression tests; run in cloud CI."""
import importlib.util
import json
from pathlib import Path
import tempfile
import sys
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/ci"))
spec = importlib.util.spec_from_file_location("pipeline", ROOT / "tools/ci/pipeline.py")
pipeline = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pipeline)


class PackagingTests(unittest.TestCase):
    def test_architecture_and_delay_imports_are_audited(self):
        output = "Machine: IMAGE_FILE_MACHINE_AMD64 (0x8664)\nImport {\n Name: KERNEL32.dll\n}\nDelayImport {\n Name: VCRUNTIME140.dll\n}\n"
        self.assertEqual(pipeline.imported_dlls(output), {"kernel32.dll", "vcruntime140.dll"})
        self.assertFalse(pipeline.is_system_dll("vcruntime140.dll"))
        self.assertFalse(pipeline.is_system_dll("libc++.dll"))
        self.assertFalse(pipeline.is_system_dll("api-ms-win-unknown-custom.dll"))
        self.assertTrue(pipeline.is_system_dll("dwrite.dll"))
        self.assertTrue(pipeline.is_system_dll("api-ms-win-core-registry-l1-1-0.dll"))
        self.assertTrue(pipeline.is_system_dll("api-ms-win-crt-runtime-l1-1-0.dll"))
        with self.assertRaises(RuntimeError):
            pipeline.imported_dlls(output.replace("AMD64 (0x8664)", "I386 (0x14C)"))
        with self.assertRaises(RuntimeError):
            pipeline.imported_dlls("garbage")

    def test_zip_paths_cannot_escape(self):
        for name in ["../outside", "..\\outside", "C:/outside"]:
            with self.subTest(name=name), tempfile.TemporaryDirectory() as temp:
                archive = Path(temp) / "bad.zip"
                with zipfile.ZipFile(archive, "w") as zipped:
                    zipped.writestr(name, "bad")
                with self.assertRaises(RuntimeError):
                    pipeline.extract(archive, Path(temp) / "fresh")

    def test_native_and_configuration_changes_invalidate_cache(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "build/config").mkdir(parents=True)
            (root / "native").mkdir()
            (root / "tools/ci").mkdir(parents=True)
            (root / "build/dependencies.lock.json").write_text("{}")
            (root / "build/config/windows.json").write_text("{}")
            (root / "tools/ci/engine_recipe.py").write_text("recipe")
            (root / "tools/ci/build_support.py").write_text("support")
            original = pipeline.input_hash(root)
            (root / "native/module.cpp").write_text("new native source")
            native = pipeline.input_hash(root)
            self.assertNotEqual(original, native)
            (root / "build/config/windows.json").write_text("new compiler flags")
            self.assertNotEqual(native, pipeline.input_hash(root))

    def test_every_engine_patch_applies_exactly_once(self):
        from engine_recipe import apply_patches
        with tempfile.TemporaryDirectory() as temp:
            module, folder = Path(temp) / "module", Path(temp) / "patches"
            module.mkdir()
            folder.mkdir()
            (module / "a.cpp").write_text("{\n\t\tdrop();\n}\n\tdrop();\n")
            # The second replacement already appears inside the first one.
            changes = [{"path": "a.cpp", "why": "test", "old": tabs + "drop();", "replacement": tabs + "free();"}
                       for tabs in ["\t\t", "\t"]]
            (folder / "1.json").write_text(json.dumps(changes))
            apply_patches(module, folder)
            self.assertEqual((module / "a.cpp").read_text(), "{\n\t\tfree();\n}\n\tfree();\n")
            with self.assertRaises(RuntimeError):
                apply_patches(module, folder)

    def test_space_unicode_extraction_preserves_bytes(self):
        with tempfile.TemporaryDirectory() as temp:
            archive = Path(temp) / "candidate.zip"
            with zipfile.ZipFile(archive, "w") as zipped:
                zipped.writestr("Cairn.pck", b"GDPC\x00\xff")
            destination = Path(temp) / "clean path é 世界"
            pipeline.extract(archive, destination)
            self.assertEqual((destination / "Cairn.pck").read_bytes(), b"GDPC\x00\xff")


if __name__ == "__main__":
    unittest.main()
