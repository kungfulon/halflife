#!/usr/bin/env python3
"""Run the Linux projects with just the SDK, prepared dependencies and output directories."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

LINUX = Path(__file__).resolve().parent
SDK = LINUX.parent
LOCK = json.loads((LINUX / 'scout.lock.json').read_bytes())

# A portable SDK keeps its inputs in linux/deps. Also accept an existing
# installation of the three binary caches when building in the merged tree.
DEPS = Path(os.environ.get('HLSDK_DEPS', LINUX / 'deps')).resolve()
BASE = LINUX
SYSROOT = DEPS / 'sysroot'
if ('HLSDK_DEPS' not in os.environ and not DEPS.exists() and
        ((SDK.parent / 'binaries/libsteam_api.so').is_file() or
         (SDK.parent / 'steamworks/1.57/public/steam').is_dir())):
    BASE = DEPS = SDK.parent
    SYSROOT = DEPS / 'tools/sysroot'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify(path, expected):
    if not path.is_file() or digest(path.read_bytes()) != expected:
        raise SystemExit('Missing or mismatched build input: ' + str(path))


def steamworks():
    spec = LOCK['steamworks']
    root = DEPS / 'steamworks' / spec['version']
    files = {'public/steam/' + k: v for k, v in spec['headers'].items()}
    files.update(spec['linux32'])
    missing = []
    for name, checksum in files.items():
        path = root / name
        if path.resolve() != path:
            raise SystemExit('Expected a local Steamworks file: ' + str(path))
        if path.exists():
            verify(path, checksum)
        else:
            missing.append(name)
    for path in (root / 'public/steam').glob('*.h'):
        if str(path.relative_to(root)) not in files:
            raise SystemExit('Unexpected Steamworks header: ' + str(path))
    if missing:
        source = Path(os.getenv('STEAMWORKS_ZIP') or os.getenv('CLIENT_STEAMWORKS_ZIP')
                      or Path.home() / spec['archive'])
        verify(source, spec['sha256'])
        with zipfile.ZipFile(source) as archive:
            for name in missing:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
                    member = Path(tmp) / path.name
                    member.write_bytes(archive.read('sdk/' + name))
                    verify(member, files[name])
                    member.replace(path)
    return root


def toolchain(name):
    root = SYSROOT / name
    stamp = root / 'build.json'
    if not stamp.is_file():
        raise SystemExit('Supply the prepared i386 toolchain at ' + str(root))
    record = json.loads(stamp.read_bytes())
    files = record.get('compiler') or record['tools']
    if digest(json.dumps(files, sort_keys=True).encode()) != LOCK['toolchains'][name]:
        raise SystemExit('Unexpected toolchain manifest: ' + str(stamp))
    for path, checksum in files.items():
        verify(root / path, checksum)
    return root


def check_inputs(directory, name):
    for line in (LINUX / (name + '.sha256')).read_text().splitlines():
        checksum, filename = line.split()
        verify(directory / filename, checksum)


def run(args):
    cmd = ['docker', 'run', '--rm', '--platform', LOCK['platform'], '--network', 'none',
           '--user', '%d:%d' % (os.getuid(), os.getgid()), '--workdir', '/workspace',
           '--env', 'HOME=/tmp', '--env', 'LANG=C', '--env', 'LC_ALL=C',
           '--env', 'PYTHONDONTWRITEBYTECODE=1', '--entrypoint', '/usr/bin/env']

    def mount(host, target, writable=False):
        if writable:
            host.mkdir(parents=True, exist_ok=True)
        elif not host.is_dir():
            raise SystemExit('Missing input directory: ' + str(host))
        cmd.extend(['--mount', 'type=bind,source=%s,target=/workspace/%s%s' %
                    (host, target, '' if writable else ',readonly')])

    # The release compiler records these relative paths in diagnostics and
    # debug lines, regardless of the name or location of the host checkout.
    mount(SDK, 'hlsdk')
    projects = set(args.projects)
    if projects - {'vgui', 'tier0'}:
        mount(steamworks(), 'steamworks/1.57')
    render = projects.intersection(('hw', 'sw'))
    libraries = DEPS / 'binaries'
    if render or 'engine' in projects:
        check_inputs(SDK, 'bzip2')
        mount(toolchain('engine-gnu451'), 'sysroot/engine-gnu451')
    if render:
        check_inputs(SDK, 'renderer-sources')
        check_inputs(libraries, 'renderer')
    if 'chromehtml' in projects:
        check_inputs(libraries, 'cef')
        for name in ('chromehtml-binutils', 'chromehtml-gnu451'):
            mount(toolchain(name), 'sysroot/' + name)
    if render or 'chromehtml' in projects or 'check' in args.command:
        mount(libraries, 'binaries')
    if not args.command:
        return
    mount(BASE / ('build' if BASE == LINUX else 'build/linux'), 'build/linux', writable=True)
    if args.stage:
        dest = Path(args.stage).resolve()
        if (BASE not in dest.parents or dest.relative_to(BASE).parts[0] in
                ('build', 'binaries', 'deps', 'tools', 'steamworks', 'release', 'gameui', SDK.name)):
            raise SystemExit('GAME_DIR would overwrite protected files or leave the build tree')
        mount(dest, 'game', writable=True)
    raise SystemExit(subprocess.call(cmd + [LOCK['image']] + args.command))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', action='store_true')
    parser.add_argument('--stage')
    parser.add_argument('projects', nargs='*')
    parser.add_argument('--run', dest='command', nargs=argparse.REMAINDER, default=[])
    options = parser.parse_args()
    if options.base:
        print(os.path.relpath(BASE, LINUX))
    else:
        run(options)
