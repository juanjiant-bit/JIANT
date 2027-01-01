"""Package JIANT's OP-XY machines as loadable .xymod files, with the Open-XY SDK and its own pinned compiler.
Usage: python pack.py <open-xy checkout> <folder of machines> <output folder>"""
import sys
from pathlib import Path
sdk, folder, out = (Path(a).resolve() for a in sys.argv[1:4])
sys.path.insert(0, str(sdk))
if __name__ == '__main__':
    from tooling.machines.discovery import machine_at
    from tooling.native import loaded
    machines = [machine_at(p) for p in sorted(folder.glob('jiant-*')) if p.is_dir()]
    index = loaded.package_machines(out, sdk / 'local/toolchain/bin', sdk / 'local/toolchain', machines, overwrite=True)
    assert len(index['packages']) == 13
    for p in index['packages']:
        print(p['id'], p['bytes'], p['sha256'])
