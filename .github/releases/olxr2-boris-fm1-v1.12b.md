The drum machine firmware [OLXR2+boris](https://github.com/hardweizen/OLXR2-boris) for the Erica Synths LXR-02, on the M-VAVE FM-1.
Not official Erica Synths or M-VAVE firmware; you install it at your own risk.

**This is a beta release.** It is not recommended to be used in an actual live show, though the author personally doesn't care and does it anyway.
If you notice any strange or faulty behaviour please get in touch so we can fix it.

**[Play it in the browser](https://hardweizen.github.io/olxr2-boris-fm1/synth/)**, nothing to install · [Manual](https://hardweizen.github.io/olxr2-boris-fm1/manual/)

## New in 1.12b

- **Control all:** hold PERF (`SAVE` on the FM-1) and press SHIFT (`OCT-`), and a knob moves the setting on all voices at once, each from its own value. Let
  go of PERF and everything is as before, or press REC first to keep it. SHIFT only switches it on, you can let go of it. In the browser nothing has to be held:
  P, then Shift, and P again at the end.
- **Spiral delay,** a new effect after the delay: SHIFT + FX, `typ` `spi`. Every echo is higher or lower than the one before, from slightly out of tune to
  spirals and metal. `frq` is the shift per echo, `tim` the time, `sid` down, both or up, `fbk` the feedback, which can hold the echoes without end.
- With a very short time and a slow `frq` it is a phaser.
- While PERF is held, SHIFT no longer mutes voices or opens menus.
- Kits with the spiral delay play without an effect in older versions.

**Why 1.12b after 0.25b?** From now on the FM-1 version has the same number as the [LXR-02 version](https://github.com/hardweizen/OLXR2-boris/releases) with the same
functions. Nothing in between is missing, and it is still a beta.

Everything else is the same as in 0.25b, and your projects stay.

What is different from the LXR-02: no SD card and no long samples, 32 patterns in a project, one stereo output, no faders.
All of it is described in the [README](https://github.com/hardweizen/olxr2-boris-fm1#readme) and the
[cheat sheet](https://github.com/hardweizen/olxr2-boris-fm1/blob/main/cheatsheet.md).

## Try it, install it

1. Open [the web version](https://hardweizen.github.io/olxr2-boris-fm1/synth/) in Chrome, Edge or Brave. To have it without internet, download
   `olxr2-boris-fm1-1.12b.html` below and open it with a double click.
2. For a real FM-1, connect it by USB and press **Install** at the bottom of the page. If M-VAVE's firmware is still on it, what that has saved may be lost.

`olxr2-boris-fm1-1.12b-rescue.py` is only needed if the FM-1 no longer starts. The page says how to use it, on Linux.

`olxr2-boris-fm1-1.12b.fwsc` is the firmware alone, for The Firmware Hub and other installers. The page has it inside already.
