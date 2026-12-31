# Copyright, licences and trademarks

OLXR2+boris for the FM-1 is a **modified version** of the LXR firmware, Copyright (C) 2012-2026 Erica Synths, by way of
[OpenElixir-02](https://github.com/tunefish777/openelixir-02) and OLXR2+boris. It is not official firmware of Erica Synths or M-VAVE and
not approved by or affiliated with either. "LXR" and "Erica Synths" are names of Erica Synths, "FM-1" is a product of M-VAVE; they are
used here only to say what this firmware is based on and what it runs on.

The files of this repository are free software under the GNU General Public License version 3 (GPL-3.0-only), see [LICENSE](LICENSE),
without any warranty.

| Part | Licence |
|---|---|
| `lxr/` (submodule), the LXR firmware OLXR2+boris | GPL-3.0-only with additional terms and third-party parts, see its `NOTICE.md` |
| `fm1-base/` (submodule), hardware layer of the FM-1 | MPL-2.0 and others, see its `LICENSING.md` |
| start-up files in the installer and rescue file (`uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin`), from JieLi's AC79 SDK, Copyright (c) Zhuhai Jieli Technology Co., Ltd.; not in this repository, taken from the SDK when building | Apache-2.0, see [LICENSES/Apache-2.0.txt](LICENSES/Apache-2.0.txt) and fm1-base's `LICENSING.md` |
| `waves/`, the five wavetables: made from scratch for this firmware, calculated by `waves/make_wavetables.py` without any samples | GPL-3.0-only |
| `src/font.h`, display font from [luma.core](https://github.com/rm-hull/luma.core) | MIT, below |

The MIT License (MIT)
---------------------

Copyright (c) 2017-2026 Richard Hull and contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## The FM-1's hardware layer

fm1-base is by Charles Vestal and others and contains felucca-bsp by Leo Kuroshita (Hügelton Instruments), from the firmware
[Felucca](https://github.com/hugelton/Felucca). The installer page and the rescue tool come from there too. Who wrote what: fm1-base's
`LICENSING.md` and `CREDITS.md`.

## Handwriting on the tape

The letters in `web/tape.svg` are outlines from the font Gochi Hand, Copyright (c) 2011, Juan Pablo del Peral
(juandelperal@htfonts.com), with Reserved Font Names "Gochi" and "Gochi Hand", SIL Open Font License 1.1.

## Letters of the FM-1 picture

`web/fonts.css` holds a few letters of two fonts, both SIL Open Font License 1.1 (https://openfontlicense.org): Poppins, Copyright 2020
The Poppins Project Authors (https://github.com/itfoundry/Poppins), and, under the name "Print", letters of a font by Brian J.
Bonislawsky DBA Astigmatic (AOETI) (astigma@astigmatic.com), Copyright (c) 2012, with Reserved Font Names "Audiowide".
