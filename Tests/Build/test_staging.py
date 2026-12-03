"""Exercise the release layout without requiring a graphics toolchain."""
import importlib.util
from pathlib import Path
import tempfile
import unittest

root = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('overload_build', root / 'build-aux/build.py')
build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(build)


class StagingTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.old_root, self.old_build = build.ROOT, build.BUILD
        self.addCleanup(self.restore)
        build.ROOT, build.BUILD = self.root, self.root / 'Build'
        for name in ('Engine', 'Editor'):
            path = self.root / 'Resources' / name
            path.mkdir(parents=True)
            (path / 'resource.txt').write_text(name)
        layout = self.root / 'Sources/OvEditor/layout.ini'
        layout.parent.mkdir(parents=True)
        layout.write_text('default')
        if build.os.name == 'nt':
            profiler = self.root / 'Tools/tracy-profiler.exe'
            profiler.parent.mkdir(parents=True)
            profiler.write_text('profiler')
            (self.root / 'Dependencies').mkdir()
        self.suffix = '.exe' if build.os.name == 'nt' else ''
        for config in build.CONFIGS:
            d = build.directory(config)
            d.mkdir(parents=True)
            (d / ('OvEditor' + self.suffix)).write_text('editor ' + config)
            (d / ('OvGame' + self.suffix)).write_text('game ' + config)

    def restore(self):
        build.ROOT, build.BUILD = self.old_root, self.old_build

    def test_all_builders_resources_and_layout(self):
        build.stage('Publish')
        result = build.BUILD / 'Publish'
        self.assertEqual((result / 'Data/Engine/resource.txt').read_text(), 'Engine')
        self.assertEqual((result / 'Data/Editor/resource.txt').read_text(), 'Editor')
        for config in build.CONFIGS:
            self.assertEqual((result / 'Builder' / config / ('OvGame' + self.suffix)).read_text(), 'game ' + config)
        (result / 'Config/layout.ini').write_text('custom')
        (result / 'Data/Engine/obsolete').write_text('old')
        build.stage('Publish')
        self.assertEqual((result / 'Config/layout.ini').read_text(), 'custom')
        self.assertFalse((result / 'Data/Engine/obsolete').exists())


if __name__ == '__main__':
    unittest.main()
