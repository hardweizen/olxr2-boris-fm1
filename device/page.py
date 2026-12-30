#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Everything in one page: the browser version with the FM-1's installer and rescue file below it.
page.py PAGE.html INSTALLER.html RESCUE.py VERSION OUT.html  (web/build.sh, device/installer.py, device/rescue.py)"""
import base64
import gzip
import sys
from pathlib import Path

page, installer, rescue, version, out = sys.argv[1:]
MARK = "<!-- INSTALLER -->"
SECTION = """<section id="install" aria-labelledby="installhead">
<h2 id="installhead">Install %V% on an FM-1</h2>
<p>For a real FM-1, connected by USB, in Chrome, Edge or Brave. The LXR-02 gets its firmware from its SD card.</p>
<iframe id="installer" title="Installer for the FM-1" allow="midi *"></iframe>
<details><summary>The FM-1 crashes while starting, and the installer can't find it</summary>
<p><button id="rescue">Save the rescue file (Linux)</button> It writes %V% through the chip's own update mode.</p>
<ol><li>Install pyusb. Arch, CachyOS: <code>sudo pacman -S python-pyusb</code>. Debian, Ubuntu, Mint: <code>sudo apt install python3-usb</code>.</li>
<li>Connect the FM-1 and start <code>sudo python3 olxr2-boris-fm1-%V%-rescue.py</code> in the folder with the file.</li>
<li>Switch the FM-1 off and on once, then leave it on. After about four crashes in a row it goes to its update mode, and the file finds it.</li>
<li>It saves the whole memory first and asks before it writes.</li></ol></details>
</section>
<script>
(() => {
  const PAGE = "%PAGE%", RESCUE = "%RESCUE%";
  const unpack = (text) => new Response(new Blob([Uint8Array.from(atob(text), (c) => c.charCodeAt(0))]).stream().pipeThrough(new DecompressionStream('gzip')));
  const frame = document.getElementById('installer');
  frame.onload = () => {
    const inside = frame.contentDocument;
    if (!inside || !inside.body) return;
    const fit = () => { frame.style.height = inside.body.scrollHeight + 40 + 'px'; };
    new ResizeObserver(fit).observe(inside.body);
    fit();
  };
  unpack(PAGE).text().then((html) => { frame.srcdoc = html; });
  document.getElementById('rescue').onclick = async () => {
    const link = document.createElement('a');
    link.href = URL.createObjectURL(await unpack(RESCUE).blob());
    link.download = 'olxr2-boris-fm1-%V%-rescue.py';
    link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 10000);
  };
})();
</script>"""

html = Path(page).read_text(encoding="utf-8")
if html.count(MARK) != 1:
    sys.exit("page: no place for the installer")
pack = lambda f: base64.b64encode(gzip.compress(Path(f).read_bytes(), 9, mtime=0)).decode()
section = SECTION.replace("%V%", version).replace("%PAGE%", pack(installer)).replace("%RESCUE%", pack(rescue))
Path(out).write_text(html.replace(MARK, section), encoding="utf-8")
print(f"page: {out} ({Path(out).stat().st_size // 1024} KB)")
