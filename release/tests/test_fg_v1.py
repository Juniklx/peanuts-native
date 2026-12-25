"""FG-V1: run native pacing regressions on the fork's regular Linux CI."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


class FrameGenerationV1(unittest.TestCase):
    @unittest.skipUnless(shutil.which('cc'), 'C compiler required')
    def test_native_pacer(self):
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / 'fgpace'
            subprocess.run(['cc', '-std=c11', '-O2', str(ROOT / 'engine/host/tests/t_android_fgpace.c'),
                            str(ROOT / 'engine/gfx/vk_android/lsfg/lsfg_pacer.c'), '-lm', '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

    def test_presentation_grid(self):
        subprocess.run([sys.executable, str(ROOT / 'packer/tests/test_vk_present_deadline.py')], check=True)


if __name__ == '__main__':
    unittest.main()
