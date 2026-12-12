#!/usr/bin/env python3
"""Source-custody negative controls in a private copy; never edits the checkout."""
from pathlib import Path
import argparse
import importlib.util
import json
import shutil
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--repo', type=Path, required=True)
    parser.add_argument('--mesh-source', type=Path)
    args = parser.parse_args()
    engine = args.repo.resolve() / 'experiments/voxel-frontiers-003'
    spec = importlib.util.spec_from_file_location('roof_identity_under_test', engine/'tools/cavern_identity.py')
    identity = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(identity)
    original = identity.inputs()
    if (engine/'cavern/mesh_backend.inc').exists():
        assert 'cavern/mesh_backend.inc' in original, 'Compiled mesh implementation is not inventoried'
    with tempfile.TemporaryDirectory(prefix='roof-lab-identity-') as name:
        root = Path(name)
        for relative in original:
            target = root/relative
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(engine/relative, target)
        identity.ROOT = root
        assert identity.inputs() == original, 'Copied dependency inventory differs'
        baseline = identity.fingerprint(identity.inputs())
        mesh = root/'cavern/mesh_backend.inc'
        if not mesh.exists():
            assert args.mesh_source and args.mesh_source.is_file(), '--mesh-source required for a non-mesh checkout'
            mesh.write_bytes(args.mesh_source.read_bytes())
            assert 'cavern/mesh_backend.inc' in identity.inputs(), 'Included implementation was omitted'
            assert identity.fingerprint(identity.inputs()) != baseline, 'Adding a compiled include did not change identity'
        before = identity.fingerprint(identity.inputs())
        mesh.write_bytes(mesh.read_bytes()+b'\n// Negative custody control: changed included implementation.\n')
        assert identity.fingerprint(identity.inputs()) != before, 'Changed mesh include failed to invalidate source identity'
        before = identity.fingerprint(identity.inputs())
        flags = root/'platformio.ini'
        flags.write_bytes(flags.read_bytes()+b'\n; Negative control: changed target configuration.\n')
        assert identity.fingerprint(identity.inputs()) != before, 'Changed target configuration failed to invalidate identity'
    print(json.dumps({'result':'PASS','source_inventory_files':len(original),
                      'negative_controls':['changed mesh_backend.inc invalidates source fingerprint',
                                           'changed target configuration invalidates source fingerprint'],
                      'checkout_mutated':False,'physical_operations':[]}))


if __name__ == '__main__':
    main()
