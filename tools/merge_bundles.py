#!/usr/bin/env python3
"""Combine native .dusk packages after validating shared content and native metadata."""
import argparse
import json
import subprocess
import tempfile
import zipfile
from pathlib import Path, PurePosixPath


def merge(inputs, output, symgen):
    shared = None
    libraries = {}
    platforms = set()
    for bundle in inputs:
        with zipfile.ZipFile(bundle) as archive:
            files = {}
            for item in archive.infolist():
                path = PurePosixPath(item.filename)
                if (path.is_absolute() or '..' in path.parts or '\\' in item.filename
                        or ':' in item.filename or str(path) != item.filename.rstrip('/')):
                    raise ValueError(f'Unsafe entry: {item.filename}')
                if item.is_dir():
                    continue
                if item.filename in files:
                    raise ValueError(f'Duplicate entry: {item.filename}')
                files[item.filename] = archive.read(item)
        common = {name: data for name, data in files.items() if not name.startswith('lib/')}
        if 'mod.json' not in common:
            raise ValueError(f'Missing mod.json: {bundle}')
        # Windows checkouts may use CRLF. Compare the manifest's values, while
        # still requiring every shared resource to match byte-for-byte.
        common['mod.json'] = (json.dumps(json.loads(common['mod.json']),
                                        sort_keys=True, ensure_ascii=False, indent=2) + '\n').encode('utf-8')
        if shared is not None and common != shared:
            changed = sorted(name for name in common.keys() | shared.keys()
                             if common.get(name) != shared.get(name))
            raise ValueError('Packages must have identical metadata and shared resources; '
                             f'differing files in {bundle}: {", ".join(changed)}')
        shared = common
        found = {PurePosixPath(name).parts[1] for name in files
                 if name.startswith('lib/') and len(PurePosixPath(name).parts) >= 3}
        if not found or platforms.intersection(found):
            raise ValueError(f'Missing or duplicate platform: {bundle}')
        for platform in found:
            main = [f'lib/{platform}/{name}' for name in ('mod.so', 'mod.dll')]
            if sum(name in files for name in main) != 1:
                raise ValueError(f'Expected one mod library for {platform}')
        platforms.update(found)
        libraries.update({name: data for name, data in files.items() if name.startswith('lib/')})
    if shared is None:
        raise ValueError('At least one package is required')
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for name, data in (shared | libraries).items():
            target = root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        modules = [str(root / name) for name in sorted(libraries)
                   if PurePosixPath(name).name in ('mod.so', 'mod.dll')]
        subprocess.run([str(Path(symgen).resolve()), 'modmeta', '--check', '--update-json',
                        str(root / 'mod.json'), *modules], check=True)
        output = Path(output)
        output.parent.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(output, 'w') as archive:
            for file in sorted(root.rglob('*')):
                if file.is_file():
                    entry = zipfile.ZipInfo(file.relative_to(root).as_posix())
                    entry.compress_type = zipfile.ZIP_DEFLATED
                    archive.writestr(entry, file.read_bytes())
    return platforms


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inputs', nargs='+', type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--symgen', required=True)
    args = parser.parse_args()
    result = merge(args.inputs, args.output, args.symgen)
    print(f'Created {args.output}: {", ".join(sorted(result))}')
