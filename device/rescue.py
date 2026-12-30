#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Makes one Python file that writes this firmware through the chip's own update mode, for an FM-1 whose firmware crashes before
its USB is up: rescue.py PACKAGE.fwsc VERSION OUT.py. The transport is fm1-base's bsp/tools/fm1_rescue.py (MPL-2.0); only what it
prints while it waits is changed."""
import base64
import lzma
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "fm1-base" / "bsp" / "tools" / "fm1_rescue.py"

FLOW = r'''

# ================================================================ OLXR2+boris (GPL-3.0-only) ===
# The same steps as rescue() above, with this firmware in place of M-VAVE's. Like the web installer it writes only the
# firmware's area [0x4000, 0x93000): neither the bootloader below nor the data above.
APP_END = 0x93000


def firmware():
    image = lzma.decompress(base64.b64decode("".join(FIRMWARE.split())))
    if len(image) != APP_END or hashlib.sha256(image).hexdigest() != FIRMWARE_SHA256:
        raise Fail("this file is damaged: download it again")
    return image


def ask_boris():
    try:
        return input(f"\n  Everything checks out. Type yes and press Return to write OLXR2+boris {VERSION}: ").strip().lower() == "yes"
    except EOFError:
        return False


def write_boris(dev, image, loader, backup_dir, confirm, say=print):
    vendor, product = dev.inquiry()
    say(f"  device: {vendor} {product}")
    if vendor != "WL82":
        raise Fail(f"not a WL82 UBOOT ({vendor!r})")
    dev.start_loader(loader)
    key, typ, fid = dev.chip()
    if (key, typ) != (0x980F, 3) or fid not in FLASH_IDS:
        raise Fail(f"this is not the FM-1's chip and flash ({key:04X}, {typ}, {fid:06X}); nothing written")
    say("  reading the whole memory ...")
    now = dev.read(0, FLASH_SIZE)
    head = head_entries(now)
    if b"uboot.boot" not in head or b"app_dir_head" not in head or struct.unpack_from("<I", head[b"app_dir_head"][1], 4)[0] != WRITE_MIN:
        raise Fail("the FM-1's bootloader looks different than expected: not writing")
    path = os.path.join(backup_dir, time.strftime("fm1-backup-%Y%m%d-%H%M%S.bin"))
    with open(path, "wb") as f:
        f.write(now)
    say(f"  backup saved: {path}")
    diff = [a for a in range(WRITE_MIN, APP_END, SECTOR) if image[a:a + SECTOR] != now[a:a + SECTOR]]
    say(f"  {len(diff)} of {(APP_END - WRITE_MIN) // SECTOR} blocks have to be written")
    if diff and not keep_alive(dev, confirm):
        say("  nothing written.")
        return False
    for i, a in enumerate(reversed(diff)):
        for attempt in range(3):
            try:
                dev.write_sector(a, image[a:a + SECTOR], APP_END)
                break
            except Fail as e:
                if attempt == 2:
                    raise Fail(f"{e}; the FM-1 is still in update mode: run this again")
        say(f"\r  writing {i + 1}/{len(diff)}", end="")
    say("\n  reading it back ...")
    if dev.read(0, FLASH_SIZE) != now[:WRITE_MIN] + image[WRITE_MIN:APP_END] + now[APP_END:]:
        raise Fail("something was not written correctly: run this again")
    say(f"  done: OLXR2+boris {VERSION} is on the FM-1. It restarts now.")
    dev.run_app()
    return True


def main_boris():
    try:
        image = firmware()
        if os.geteuid() != 0:
            raise Fail("start it with sudo: the system has to give the device up")
        try:
            import usb.core
            import usb.util
        except ImportError:
            raise Fail("pyusb is missing (Debian, Ubuntu, Mint: sudo apt install python3-usb)")
        loader = get_loader(sys.argv[1] if len(sys.argv) > 1 else None)
        here = os.path.dirname(os.path.abspath(__file__))
        for attempt in range(1, 6):
            bot = open_device(usb, 180)
            try:
                write_boris(Uboot(bot), image, loader, here, ask_boris, say=lambda *a, **k: print(*a, **k, flush=True))
                return 0
            except (Fail, usb.core.USBError) as e:
                print(f"\n  attempt {attempt}: {e}")
                if "not writing" in str(e) or "not the FM-1" in str(e):
                    return 1
            finally:
                try:
                    usb.util.dispose_resources(bot.dev)
                except Exception:
                    pass
        raise Fail("gave up; send this whole output")
    except Fail as e:
        print(f"rescue: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main_boris())
'''


def make(package, version):
    source = TOOL.read_text()
    head, tail = '\nif __name__ == "__main__":\n    sys.exit(main())\n', "import argparse\n"
    if source.count(head) != 1 or source.count(tail) != 1:
        sys.exit("rescue: fm1_rescue.py has changed")
    scope = {"__name__": "fm1_rescue"}
    exec(compile(source, str(TOOL), "exec"), scope)
    image = scope["package_flash_image"](Path(package).read_bytes())
    if len(image) != 0x93000:
        sys.exit("rescue: not the usual size of the firmware's area")
    import hashlib
    data = base64.encodebytes(lzma.compress(image, preset=9)).decode()
    for old, new in (("(switch it on, or wait for it to cycle)", "(connected by USB and switched on)"),
                     ("if it starts normally: hold REC while you switch it on, or, on a firmware with a countdown", "let it crash and restart by itself, about four times and without switching it off, until the"),
                     ("(X0X, MONK-1), hold OCT- and OCT+ until the countdown ends and the screen goes black", "crash screen doesn't come back")):
        if source.count(old) != 1:
            sys.exit("rescue: fm1_rescue.py has changed")
        source = source.replace(old, new)
    return (source.replace(head, "").replace(tail, "import argparse\nimport base64\nimport lzma\n") + FLOW.replace(
        '\n\nif __name__ == "__main__":', f'\n\nVERSION = "{version}"\nFIRMWARE_SHA256 = "{hashlib.sha256(image).hexdigest()}"\nFIRMWARE = """\n{data}"""\n\nif __name__ == "__main__":'))


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    Path(sys.argv[3]).write_text(make(sys.argv[1], sys.argv[2]))
    print(f"rescue: {sys.argv[3]} ({Path(sys.argv[3]).stat().st_size // 1024} KB)")
