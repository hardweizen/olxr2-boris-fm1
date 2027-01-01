# OLXR2+boris for the FM-1

The drum machine firmware [OLXR2+boris](https://github.com/hardweizen/OLXR2-boris) for the Erica Synths LXR-02, on the M-VAVE FM-1: same
sound, same sequencer, same menus, and as close to the original layout as the FM-1's panel allows. Version **1.12b**.

From 1.12b on, the FM-1 version has the same number as the LXR-02's, so you can see at a glance which functions are in it. Before that it counted on its
own: the version before this one is 0.25b, and nothing in between is missing.

It is not official Erica Synths or M-VAVE firmware, and not affiliated with or approved by either. You install it at your own risk.

**Play it in the browser:** [hardweizen.github.io/olxr2-boris-fm1](https://hardweizen.github.io/olxr2-boris-fm1/) · **Manual:** [read it](https://hardweizen.github.io/olxr2-boris-fm1/manual/)

**Download:** [Releases](https://github.com/hardweizen/olxr2-boris-fm1/releases) · **All buttons and functions:** [cheat sheet](cheatsheet.md)


![The FM-1 on the web page](docs/panel.png)

> **This is a beta release.** It is not recommended to be used in an actual live show, though the author personally doesn't care and does it anyway.
> If you notice any strange or faulty behaviour please get in touch so we can fix it.

## Try it without an FM-1

Download `olxr2-boris-fm1-1.12b.html` and open it with a double click. It is one file and needs no web server and no internet. You can play it with
mouse, computer keyboard or MIDI, on the panel of the FM-1 or of the original LXR-02.

Or skip the download and [play it on the website](https://hardweizen.github.io/olxr2-boris-fm1/synth/). Website and downloaded file keep their projects
apart: a ZIP takes them across.

## Install it on an FM-1

1. Open [the same page](https://hardweizen.github.io/olxr2-boris-fm1/synth/#install) in Chrome, Edge or Brave and connect the FM-1 by USB.
2. Press **Install** at the bottom of the page and don't unplug the cable while it writes.

What the firmware before it has saved on the FM-1, M-VAVE's or another one, may be lost. **Back to the stock firmware** on the same page puts M-VAVE's own firmware back.
If the FM-1 no longer starts, `olxr2-boris-fm1-1.12b-rescue.py` can bring it back from a Linux computer: the page says how.

## What it does

- Seven voices with all engines of OLXR2+boris except `stream`, on both processor cores, with effects, reverb, compressor and EQ.
- Kits, patterns, songs and projects in the FM-1's own memory, about ten projects.
- **The same projects on all three:** LXR-02, FM-1 and web page. The page copies them to and from the FM-1 and opens folders of an LXR-02's SD card.
- The FM-1's memory as a USB drive (`Memory to USB?`).
- USB audio: the voices on channels 1 to 6, the stereo output on 7 and 8, and one stereo pair back from the computer.
- USB MIDI with notes, CCs, NRPNs and clock.

## What is different from the LXR-02

- No SD card, so no long samples (`stream`), and five fixed wavetables on the device.
- 32 patterns in a project instead of 64. Of a project from the LXR-02 it takes the first 32.
- One stereo output and no faders: `vol` on the MIX page sets the level of a voice.

More about that, and how to build it: [docs/BUILDING.md](docs/BUILDING.md)

## Thank you

- Erica Synths for the LXR firmware, and [OpenElixir-02](https://github.com/tunefish777/openelixir-02), which OLXR2+boris is based on.
- Leo Kuroshita (Hügelton Instruments) for [Felucca](https://github.com/hugelton/Felucca) and felucca-bsp, and Charles Vestal and everyone who wrote
  [fm1-base](https://github.com/charlesvestal/fm1-base), the hardware layer that makes this possible.

Free software under the GPL-3.0, other parts and licences: [NOTICE.md](NOTICE.md)
