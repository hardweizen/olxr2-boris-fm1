The drum machine firmware [OLXR2+boris](https://github.com/hardweizen/OLXR2-boris) for the Erica Synths LXR-02, on the M-VAVE FM-1.
Not official Erica Synths or M-VAVE firmware; you install it at your own risk.

**This is a beta release.** It is not recommended to be used in an actual live show, though the author personally doesn't care and does it anyway.
If you notice any strange or faulty behaviour please get in touch so we can fix it.

**[Play it in the browser](https://hardweizen.github.io/olxr2-boris-fm1/synth/)**, nothing to install · [Manual](https://hardweizen.github.io/olxr2-boris-fm1/manual/)

## New in 1.13b

- **Three delays as effects of their own:** `del`, `tap` and `spi` on SHIFT + FX. Delay and tape run free (`Fre`) or in time (`Syn`).
- **Tape delay** `tap`: `tim` time, `flu` flutter, `sat` saturation, `fbk` feedback up to 110 %.
- **Presets for the spiral delay:** `pre` chooses `Spi` spiral, `Cho` chorus, `Pha` phaser, `Res` resonator or `Wob` wobble to start from.
- **`frq` of the spiral delay goes from 0 to 99:** up to 28 slow, 0.05-30 Hz, from 29 on exact semitones. A dot in front of the number marks the
  root and the fifth of the kit's scale.
- **Stereo spread:** `spr` makes all three delays wider. It replaces the ping-pong delay.
- **`Dub`:** the voices fade out over two bars, so that only the echoes are left, and its noise is no longer louder than the beat.
- The spiral delay has no sync any more.
- Older kits are converted when you load them: ping-pong becomes `Fre` with full `spr` and the same time, and the spiral delay of 1.12b gets
  the nearest new `frq`. Step automation of its `frq` and `tim` is not converted, so check it.
- Older versions play kits with the tape without an effect, and the spiral delay of new kits at another `frq`.
- **Audio from the computer** (`u12` in the CONFIG menu) is `off` on a new FM-1. Where it has been saved before, your setting stays.

Everything else is the same as in 1.12b, and your projects stay.

What is different from the LXR-02: no SD card and no long samples, 32 patterns in a project, one stereo output, no faders.
All of it is described in the [README](https://github.com/hardweizen/olxr2-boris-fm1#readme) and the
[cheat sheet](https://github.com/hardweizen/olxr2-boris-fm1/blob/main/cheatsheet.md).

## Try it, install it

1. Open [the web version](https://hardweizen.github.io/olxr2-boris-fm1/synth/) in Chrome, Edge or Brave. To have it without internet, download
   `olxr2-boris-fm1-1.13b.html` below and open it with a double click.
2. For a real FM-1, connect it by USB and press **Install** at the bottom of the page. If M-VAVE's firmware is still on it, what that has saved may be lost.

`olxr2-boris-fm1-1.13b-rescue.py` is only needed if the FM-1 no longer starts. The page says how to use it, on Linux.

`olxr2-boris-fm1-1.13b.fwsc` is the firmware alone, for The Firmware Hub and other installers. The page has it inside already.
