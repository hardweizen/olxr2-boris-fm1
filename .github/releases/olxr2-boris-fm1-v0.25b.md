The drum machine firmware [OLXR2+boris](https://github.com/hardweizen/OLXR2-boris) for the Erica Synths LXR-02, on the M-VAVE FM-1.
Not official Erica Synths or M-VAVE firmware; you install it at your own risk.

**This is a beta release.** It is not recommended to be used in an actual live show, though the author personally doesn't care and does it anyway.
If you notice any strange or faulty behaviour please get in touch so we can fix it.

**[Play it in the browser](https://hardweizen.github.io/olxr2-boris-fm1/synth/)**, nothing to install · [Manual](https://hardweizen.github.io/olxr2-boris-fm1/manual/)

## New in 0.25b

Both are on SHIFT + PERF: on the FM-1 hold `OCT-` and press `SAVE`, then let go of both.

- **Selected breaks:** hold a few step buttons. All tracks play only these steps, one on every 1/16, in the order in which you pressed them, round and
  round. Add and drop steps while you play. When you let go of the last one, the pattern is where it would have been.
- **Rotate a track:** KNOB 4, `mov`. All steps of the selected track move up to 16 steps later or earlier, with their notes and settings, and their lights
  move along. At 0 the track is back in place. Save the pattern to keep it; SHIFT + RELOAD brings back the saved one.
- `mrp` (morph) made room for `mov` on that screen. It is still on the PERF page.

Everything else is the same as in 0.22.1b, and your projects stay. 0.23b and 0.24b were test versions and not released.

What is different from the LXR-02: no SD card and no long samples, 32 patterns in a project, one stereo output, no faders.
All of it is described in the [README](https://github.com/hardweizen/olxr2-boris-fm1#readme) and the
[cheat sheet](https://github.com/hardweizen/olxr2-boris-fm1/blob/main/cheatsheet.md).

## Try it, install it

1. Open [the web version](https://hardweizen.github.io/olxr2-boris-fm1/synth/) in Chrome, Edge or Brave. To have it without internet, download
   `olxr2-boris-fm1-0.25b.html` below and open it with a double click.
2. For a real FM-1, connect it by USB and press **Install** at the bottom of the page. If M-VAVE's firmware is still on it, what that has saved may be lost.

`olxr2-boris-fm1-0.25b-rescue.py` is only needed if the FM-1 no longer starts. The page says how to use it, on Linux.

`olxr2-boris-fm1-0.25b.fwsc` is the firmware alone, for The Firmware Hub and other installers. The page has it inside already.
