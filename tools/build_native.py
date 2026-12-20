#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build Shiba Strike with the public native app kit, without deploying it."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

STARTER_URL = 'https://github.com/MiladRTX/ps5-homebrew-starter.git'
STARTER_COMMIT = 'c3f939230aee18863da1f359e39eb43bf95a056d'
ROOT = Path(__file__).resolve().parents[1]
NATIVE_SOURCES = (
    'native_main.c', 'native_platform.c', 'native_platform.h', 'native_lifecycle.c',
    'game.c', 'game.h', 'app.c', 'app.h', 'scene.c', 'art.c', 'art.h',
    'fleet.c', 'terrain.c', 'sound.c', 'sound.h',
)
PRESENTATION = ('sce_sys/param.json', 'sce_sys/icon0.png')
SOURCE_FILES = (
    'LICENSE', 'THIRD_PARTY_NOTICES.md', '.gitignore', *NATIVE_SOURCES,
    *PRESENTATION, 'tools/build_native.py', 'desktop.c', 'Makefile', 'tests/game_test.c',
    'tests/app_test.c', 'tests/sound_test.c', 'tools/pack_art.py',
    'assets/pilot.png', 'assets/expressions.png', 'assets/crew.png',
    'assets/falcon.png', 'assets/logo.png', 'assets/sky.png',
)


def executable(value, candidates, path=None):
    """Accept either an executable path or a command name, including overrides."""
    for name in ([value] if value else candidates):
        found = shutil.which(str(Path(name).expanduser()), path=path)
        if found:
            return str(Path(found).absolute())
    raise SystemExit('Missing executable: ' + (value or ' / '.join(candidates)))


def source_zip():
    # An explicit allowlist excludes caches, previews, logs and local files.
    for name in SOURCE_FILES:
        if not (ROOT / name).is_file() or (ROOT / name).is_symlink():
            raise SystemExit('Missing regular source file: ' + name)
    destination = ROOT / 'dist/ShibaStrike-Source.zip'
    destination.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as directory:
        staged = Path(directory) / destination.name
        with zipfile.ZipFile(staged, 'w') as archive:
            for name in sorted(SOURCE_FILES):
                entry = zipfile.ZipInfo('ShibaStrike/' + name, (1980, 1, 1, 0, 0, 0))
                entry.create_system = 3
                entry.external_attr = 0o100644 << 16
                entry.compress_type = zipfile.ZIP_DEFLATED
                archive.writestr(entry, (ROOT / name).read_bytes())
        staged.replace(destination)
    print('Source archive:', destination)


def stage_inputs(kit, stage):
    # The upstream script owns dependency version checks and cache setup.
    # Keep its build, dist and generated runtime private to this invocation.
    for name in ('tools/build.sh', 'tools/setup-native-dependencies.sh',
                 'runtime/libc.prx.sha256'):
        if not (kit / name).is_file():
            raise SystemExit(f'Not a native app kit: missing {kit / name}')
    (stage / 'tools').mkdir()
    for name in ('build.sh', 'setup-native-dependencies.sh', 'ninja-build.sh',
                 'build-host-tools.sh', 'validate-assets.sh', 'zip-open-modes.py',
                 'rebuild-libc.sh'):
        (stage / 'tools' / name).symlink_to(kit / 'tools' / name)
    for name in ('tooling', 'third_party'):
        (stage / name).symlink_to(kit / name, target_is_directory=True)
    cache = kit / '.deps'
    if not cache.is_dir():
        cache = stage.parent / '.deps'
        cache.mkdir(exist_ok=True)
    (stage / '.deps').symlink_to(cache, target_is_directory=True)
    (stage / 'runtime').mkdir()
    for name in ('libc.prx.sha256', 'libc.prx'):
        source = kit / 'runtime' / name
        if source.is_file():
            (stage / 'runtime' / name).symlink_to(source)

    (stage / 'src').mkdir()
    for name in NATIVE_SOURCES:
        shutil.copy2(ROOT / name, stage / 'src' / name)
    shutil.copy2(ROOT / 'build/artwork.h', stage / 'src/artwork.h')
    (stage / 'sce_sys').mkdir()
    for name in PRESENTATION:
        shutil.copy2(ROOT / name, stage / name)


def receipt(directory):
    return {str(p.relative_to(directory)): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(directory.rglob('*')) if p.is_file()}


def export_title(stage):
    title = json.loads((stage / 'sce_sys/param.json').read_text(encoding='utf-8'))['titleId']
    dist = ROOT / 'dist'
    dist.mkdir(exist_ok=True)
    output = dist / title
    manifest = dist / 'SHA256.json'
    built = stage / 'dist' / title
    # Don't merge old files into the newly built title or discard local changes.
    if output.exists():
        if (output.is_symlink() or not manifest.is_file()
                or receipt(output) != json.loads(manifest.read_text(encoding='utf-8'))):
            raise SystemExit(f'Move the unrecognized or modified title aside first: {output}')
        output.rename(stage / 'previous-title')
    built.rename(output)
    (stage / 'dist' / (title + '.zip')).replace(dist / 'ShibaStrike-PS5.zip')
    hashes = stage / 'SHA256.json'
    hashes.write_text(json.dumps(receipt(output), indent=2) + '\n', encoding='utf-8')
    hashes.replace(manifest)
    print('Built native Games title:', output)
    print('No console connection or system-setting changes were made.')


def build(args):
    kit = args.kit.expanduser().resolve()
    clang = executable(args.clang, ['clang-18', 'clang'])
    llvm_config = executable(args.llvm_config, ['llvm-config-18', 'llvm-config'])
    # llvm-config may live in /usr/bin while its matching tools live elsewhere.
    llvm_bin = Path(subprocess.check_output([llvm_config, '--bindir'], text=True).strip())
    env = dict(os.environ)
    env['PATH'] = os.pathsep.join((str(llvm_bin), str(Path(clang).parent),
                                   env.get('PATH', os.defpath)))
    bash = executable(None, ['bash'], env['PATH'])
    subprocess.run([bash, '-c',
                    '(( BASH_VERSINFO[0] > 4 || '
                    '(BASH_VERSINFO[0] == 4 && BASH_VERSINFO[1] >= 4) )) || '
                    '{ echo "Bash 4.4+ is required; put it first on PATH." >&2; exit 2; }'],
                   check=True, env=env)
    for name in ('python3', 'wget', 'unzip', 'sha256sum', 'tar', 'make',
                 'ninja', 'sort', 'cmp', 'realpath', 'readlink'):
        executable(None, [name], env['PATH'])
    subprocess.run(['sort', '-z'], input='', text=True, check=True, env=env)
    executable(str(llvm_bin / 'llvm-ar'), [], env['PATH'])
    llvm_readelf = executable(str(llvm_bin / 'llvm-readelf'), [], env['PATH'])
    executable(str(llvm_bin / 'llvm-ranlib'), [], env['PATH'])
    linker = llvm_bin / 'ld.lld'
    # SDK v0.42 also supports Homebrew's separately packaged lld.
    if sys.platform == 'darwin' and not os.access(linker, os.X_OK):
        brew = executable(None, ['brew'], env['PATH'])
        prefix = subprocess.check_output([brew, '--prefix', 'lld'], text=True, env=env).strip()
        linker = Path(prefix) / 'bin/ld.lld'
    executable(str(linker), [], env['PATH'])
    cxx = executable(os.environ.get('CXX'), ['clang++-18', 'clang++'], env['PATH'])
    # SDK stubs overlap. Locale collation otherwise puts libkernel_stub_weak.so
    # before libkernel.so, selecting libkernel_web's wrong native import namespace.
    env.update(PS5_CLANG=clang, LLVM_CONFIG=llvm_config, CXX=cxx,
               USE_CCACHE='0', LC_ALL='C')

    # Keep the standalone build independent of unrelated kit app overrides.
    for key in list(env):
        if key.startswith(('APP_', 'PACBREW_')) or key == 'BUILD_LABEL':
            del env[key]
    env.update(APP_SOURCE_DIR='src', APP_INCLUDE_PATHS='src', APP_ASSETS='',
               APP_PARAM='sce_sys/param.json', APP_SCE_SYS='sce_sys')
    workspace = ROOT / 'build'
    workspace.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='shibastrike-', dir=workspace) as directory:
        stage = Path(directory)
        stage_inputs(kit, stage)
        # The kit validates the pinned libc.prx hash and signs/inspects the title.
        subprocess.run([bash, stage / 'tools/build.sh'], check=True, cwd=stage, env=env)
        dynamic = subprocess.check_output([llvm_readelf, '-d', stage / 'build/llvm-pie.elf'],
                                          text=True, env=env)
        for forbidden in ('libScePosixForWebKit', 'libkernel_web', 'libkernel_sys'):
            if forbidden in dynamic:
                raise SystemExit('Unsafe native title import provider: ' + forbidden)
        export_title(stage)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__,
        epilog=f'Verified starter: {STARTER_URL} at {STARTER_COMMIT} (use its kit directory).')
    parser.add_argument('--kit', type=Path, help='Path to the public starter kit directory')
    parser.add_argument('--clang', default=os.environ.get('PS5_CLANG'),
                        help='Clang executable path or name (default: clang-18, then clang)')
    parser.add_argument('--llvm-config', default=os.environ.get('LLVM_CONFIG'),
                        help='LLVM config path or name (default: llvm-config-18, then llvm-config)')
    parser.add_argument('--source-zip', action='store_true',
                        help='Only create dist/ShibaStrike-Source.zip; no kit or compiler needed')
    args = parser.parse_args()
    if args.source_zip:
        source_zip()
    elif args.kit is None:
        parser.error('--kit is required unless --source-zip is used')
    else:
        build(args)


if __name__ == '__main__':
    main()
