#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Makes one HTML file that installs the firmware on an FM-1 (fm1-base's installer page with the package inside, so that
it works by double-click, without a web server):  device/installer.py PACKAGE.fwsc VERSION OUT.html"""
import base64
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "fm1-base" / "tools"))
from make_site import fill, product_of, strip_module  # noqa: E402
from build import read_conf  # noqa: E402

WEB = ROOT / "fm1-base" / "web"


def once(html, old, new):
    if html.count(old) != 1:
        sys.exit(f"installer: found {html.count(old)} times, not once: {old!r}")
    return html.replace(old, new)


package, version, out = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
conf, raw = read_conf(ROOT / "device" / "fm1.toml"), package.read_bytes()
html = (WEB / "installer.html").read_text(encoding="utf-8")
html = once(html, '<p><a href="../" data-t="manual">Back to {{NAME}}</a></p>', "")
html, n = re.subn(r'(?<=    bakh: )"Back up first\.", confirmbak: "[^"]*"',
                  '"Your own sounds:", confirmbak: "what the FM-1\'s present firmware has saved may be lost. This page can\'t '
                  'back it up. {{NAME}} itself saves nothing yet."', html)
html, m = re.subn(r'(?<=    bakok: )"I\'ve backed up[^"]*"', '"I have nothing on the FM-1 that I need to keep."', html)
if (n, m) != (1, 1):
    sys.exit("installer: the backup's texts not found")
html = fill(html, {"RES": "", "RES_JA": "", "NAME": conf["title"], "REPO": conf["repo"],
                   "REPO_SHORT": conf["repo"].replace("https://", ""), "LICENSE": conf["licence"],
                   "CREDITS": " " + conf["credits"]}, "installer")
lib = "\n".join(strip_module((WEB / f).read_text(encoding="utf-8")) for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
meta = {"version": version, "product": product_of(raw), "backup": False, "res": None, "boot": None,
        "pkg": "data:application/octet-stream;base64," + base64.b64encode(raw).decode()}
for mark, text in (("/*LIB*/", lib), ("/*META*/", json.dumps(meta)), ("/*APP*/", "null")):
    html = once(html, mark, text)
out.write_text(html, encoding="utf-8")
print(f"installer: {out} ({meta['product']}, {out.stat().st_size // 1024} KB)")
