#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The rescue file (device/rescue.py) against a simulated FM-1: rescue_test.py RESCUE.py [OLD.fwsc]"""
import importlib.util
import random
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "fm1-base" / "bsp" / "tests"))
spec = importlib.util.spec_from_file_location("rescue_boris", sys.argv[1])
b = importlib.util.module_from_spec(spec)
spec.loader.exec_module(b)


class Fake(b.Uboot):
    def __init__(self, flash, breaks=None):
        self.flash, self.ran, self.breaks, self.erased = bytearray(flash), False, breaks, []

    def inquiry(self): return "WL82", "UBOOT1.00"
    def start_loader(self, blob): pass
    def chip(self): return 0x980F, 3, 0x856014
    def read(self, addr, n): return bytes(self.flash[addr:addr + n])
    def run_app(self): self.ran = True

    def cmd(self, cmd, args=b""):
        if cmd == b.CMD_ERASE_SECTOR:
            if self.breaks is not None and len(self.erased) >= self.breaks:
                raise ConnectionError
            a = int.from_bytes(args[:4], "big")
            self.erased.append(a)
            self.flash[a:a + b.SECTOR] = b"\xFF" * b.SECTOR
        return b""

    def write_block(self, cmd, addr, data):
        assert cmd == b.CMD_WRITE_FLASH and self.flash[addr:addr + len(data)] == b"\xFF" * len(data)
        self.flash[addr:addr + len(data)] = data


image, rnd = b.firmware(), random.Random(1)
old = bytearray(rnd.randbytes(b.FLASH_SIZE))
old[:0x4000] = image[:0x4000]
old[0x3968:0x3970] = b"settings"      # another head than ours stays as it is
if len(sys.argv) > 2:
    before = b.package_flash_image(Path(sys.argv[2]).read_bytes())
    old[0x4000:len(before)] = before[0x4000:]
want = bytes(old[:0x4000]) + image[0x4000:] + bytes(old[0x93000:])
quiet = lambda *a, **k: None
with tempfile.TemporaryDirectory() as d:
    dev = Fake(old)
    assert not b.write_boris(dev, image, b"", d, lambda: False, quiet) and dev.flash == old and not dev.ran
    assert next(Path(d).glob("*.bin")).read_bytes() == old
    assert b.write_boris(dev, image, b"", d, lambda: True, quiet) and dev.flash == want and dev.ran
    dev = Fake(old, 40)               # the cable is pulled, then again
    try:
        b.write_boris(dev, image, b"", d, lambda: True, quiet)
        raise AssertionError
    except ConnectionError:
        pass
    dev.breaks = None
    assert b.write_boris(dev, image, b"", d, lambda: True, quiet) and dev.flash == want
    old[0:0x4000] = rnd.randbytes(0x4000)
    dev = Fake(old)
    try:
        b.write_boris(dev, image, b"", d, lambda: True, quiet)
        raise AssertionError
    except b.Fail:
        assert dev.flash == old
print("ok: rescue")
