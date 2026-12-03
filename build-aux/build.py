#!/usr/bin/env python3
"""Build and stage the editor and its game builders without changing the working directory."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import zipfile

ROOT = Path(__file__).resolve().parent.parent
CONFIGS = ('Debug', 'Release', 'Publish')
BUILD = ROOT / 'Build'


def run(*args):
    print('+', ' '.join(map(str, args)), flush=True)
    subprocess.run(args, cwd=ROOT, check=True)


def directory(config):
    return BUILD / ('meson-' + config.lower())


def setup(config):
    path = directory(config)
    args = ['meson', 'setup', str(path), str(ROOT), '--backend=ninja',
            '--buildtype=' + ('debug' if config == 'Debug' else 'release'),
            '-Dpublish=' + ('true' if config == 'Publish' else 'false')]
    if (path / 'meson-private' / 'coredata.dat').exists():
        args.insert(2, '--reconfigure')
    run(*args)


def stage(config):
    output = BUILD / config
    output.mkdir(parents=True, exist_ok=True)
    suffix = '.exe' if os.name == 'nt' else ''
    shutil.copy2(directory(config) / ('OvEditor' + suffix), output)
    data = output / 'Data'
    if data.exists():
        shutil.rmtree(data)
    data.mkdir()
    for item in ('Engine', 'Editor'):
        shutil.copytree(ROOT / 'Resources' / item, data / item, dirs_exist_ok=True)
    layout = output / 'Config' / 'layout.ini'
    layout.parent.mkdir(exist_ok=True)
    if not layout.exists():
        shutil.copy2(ROOT / 'Sources/OvEditor/layout.ini', layout)
    if os.name == 'nt':
        tools = output / 'Tools'
        tools.mkdir(exist_ok=True)
        shutil.copy2(ROOT / 'Tools/tracy-profiler.exe', tools)
        for dll in (ROOT / 'Dependencies').rglob('*.dll'):
            shutil.copy2(dll, output / dll.name)
    for other in CONFIGS:
        builder = output / 'Builder' / other
        builder.mkdir(parents=True, exist_ok=True)
        source = directory(other) / ('OvGame' + suffix)
        if source.is_file():
            shutil.copy2(source, builder / source.name)
            if os.name == 'nt':
                for dll in (ROOT / 'Dependencies').rglob('*.dll'):
                    shutil.copy2(dll, builder / dll.name)


def compile_config(config):
    setup(config)
    run('meson', 'compile', '-C', str(directory(config)))
    stage(config)
    # Keep all previously built editors' game builders up to date.
    for other in CONFIGS:
        if other != config and (directory(other) / ('OvEditor.exe' if os.name == 'nt' else 'OvEditor')).is_file():
            stage(other)


def release():
    for config in CONFIGS:
        compile_config(config)
    version = (ROOT / 'VERSION.txt').read_text().strip()
    name = 'Overload-' + version + ('-windows_x64' if os.name == 'nt' else '-linux_x64')
    releases = ROOT / 'Releases'
    releases.mkdir(exist_ok=True)
    source = BUILD / 'Publish'
    if os.name == 'nt':
        archive = releases / (name + '.zip')
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
            for path in source.rglob('*'):
                if path.is_file():
                    z.write(path, Path(name) / path.relative_to(source))
    else:
        archive = releases / (name + '.tar.gz')
        with tarfile.open(archive, 'w:gz') as t:
            t.add(source, arcname=name)
    print('Archive:', archive)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=['setup', 'build', 'release'])
    parser.add_argument('config', nargs='?', default='Debug', type=str.capitalize, choices=CONFIGS)
    parser.add_argument('--no-open', action='store_true', help='accepted for compatibility; archives are not opened automatically')
    args = parser.parse_args()
    if args.action == 'release':
        release()
    elif args.action == 'setup':
        setup(args.config)
    else:
        compile_config(args.config)


if __name__ == '__main__':
    try:
        main()
    except (subprocess.CalledProcessError, OSError) as error:
        print('Build failed:', error, file=sys.stderr)
        sys.exit(1)
