"""Compare one synthetic BNSH at every recorded offset with the whole-file reader."""
import mmap
import os
from pathlib import Path
import struct
import sys
import tempfile
from unittest.mock import patch

os.environ['DM_GAME'] = '01006F600FFC8000'
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'packer'))
import shader_split as ss


def block(off):
    data = bytearray(0xc00)
    data[:4] = b'BNSH'
    data[0x60:0x64] = b'grsc'
    struct.pack_into('<I', data, 0x1c, len(data))
    struct.pack_into('<IQ', data, 0x7c, 1, 0x100)
    struct.pack_into('<Q', data, 0x110, 0x150)
    struct.pack_into('<Q', data, 0x158 + (32 if off % 2 else 0), 0x1b0)
    struct.pack_into('<QQII', data, 0x1b8, 0x200, 0xb00, 0x100, 0x880)
    data[0x200:0x204] = ss.CTL_MAGIC
    struct.pack_into('<I', data, 0x904, 0x100)
    data[0xb00:0xb04] = ss.GFX_MAGIC
    struct.pack_into('<Q', data, 0xb10, off)
    return data


def check():
    files = ss.GAME.get('shader_bnsh_ranges').split()
    targets = ss.direct_targets([(name, name) for name in files])
    assert len(targets) == 3
    count = 0
    for rel, (rows, keys) in targets.items():
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, rel)
            with open(path, 'w+b') as f:
                for member, kind, off in rows:
                    assert not member and kind == 'BNSH'
                    f.seek(off)
                    f.write(block(off))
                f.flush()
                found = ss.Shaders()
                with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as d:
                    assert ss.direct_blob(d, '/' + rel, {'': [(k, o) for _, k, o in rows]}, found)
                assert len(found.uniq) == len(rows) == len(keys)
                with patch.object(ss, 'plain_blob', side_effect=AssertionError('whole-file read')):
                    got = ss.direct_file((path, rel), rows, tuple(found.uniq))
                    assert got == (rel, found.uniq, ss.var_pairs(found), {})
                    assert ss.direct_file((path, rel), rows[:1], ('missing',)) is None
                count += len(rows)
                f.seek(rows[0][2] + 0x1c)
                f.write(struct.pack('<I', 0x40000000))
                f.flush()
                assert not ss.direct_bnsh_ranges(path, rel, rows[:1], ss.Shaders())
                assert not ss.direct_bnsh_ranges(path, rel, [('', 'BNSH', os.path.getsize(path) - 5)], ss.Shaders())
    assert count == 10456
    print(f'Compared {count} synthetic BNSH containers at profile offsets')


if __name__ == '__main__':
    check()
