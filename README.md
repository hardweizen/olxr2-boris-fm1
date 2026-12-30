# OLXR2+boris for the FM-1

The drum machine firmware [OLXR2+boris](https://github.com/hardweizen/OLXR2-boris) for the Erica Synths LXR-02, on the M-VAVE FM-1. Same
sound, same sequencer, same menus and as close to the original layout as the FM-1's panel allows.

**State: version 0.21.1.** The browser version is complete. For the FM-1 itself there is a test version: sound, display, buttons, saving,
USB MIDI, USB audio, its memory as a drive of the computer and, new in 0.21, projects to and from the web page.

> Not official Erica Synths or M-VAVE firmware, and not affiliated with or approved by either.

## Try it

Open `olxr2-boris-fm1.html` with a double click. One file, no web server, no internet. Buttons and keys: [cheat sheet](cheatsheet.md).

The page keeps kits and patterns in the browser, as the LXR does on its SD card. **Projects** below the synth opens a single
project, a folder such as `proj05` of an LXR-02's SD card or a ZIP, saves one as a ZIP, and loads or saves projects of an FM-1 connected by USB.
**The whole SD card** replaces everything in the page with the projects of a card; the card itself is only read.

**Two panels:** the start screen asks which one to turn on, the FM-1 or the original LXR-02 with its two-line display and faders. Sound, card and keys
are the same. The LXR-02's faders work as on the device: one for each of the voices 1-5, one for both hihats, one for the volume.

**MIDI:** the box below the panel connects MIDI devices and, through a virtual port, a DAW. It works in Chrome, Edge and Brave; the browser asks
for permission. Notes, CCs, NRPNs and clock in both directions, see the [cheat sheet](cheatsheet.md#browser-version). Sent messages are timed to the sound.

Five wavetables for the engine `wavetable` come with it (`waves/`, made by `make_wavetables.py`): vowels, crackle, hard sync, glass, dirt. They are put
on the page's card if it has no folder `wavetable`; with files of your own in there, yours are used.

## On an FM-1 (test version)

The page of a release (`olxr2-boris-fm1-<version>.html`) has the installer and the rescue file below the synth. Open it, or `olxr2-boris-fm1-installer.html` alone, in Chrome or Edge, connect the FM-1 by USB, press **Install**. The same page puts M-VAVE's firmware back
(**Back to the stock firmware**, with the file from M-VAVE's site). What M-VAVE's firmware has saved on the FM-1 may be lost.

If a firmware crashes before the page can reach the FM-1 (0.18 and 0.19 do, don't install them), `olxr2-boris-fm1-<version>-rescue.py` writes this one
through the chip's own update mode. After four failed starts in a row, without switching off in between, the FM-1 goes there by itself. On Linux, with
`python3-usb` installed: `sudo python3 olxr2-boris-fm1-<version>-rescue.py`. It saves the whole memory to a file first and asks before it writes.
It is made by `device/rescue.py PACKAGE.fwsc VERSION OUT.py` and tested by `device/test/rescue_test.py`; it brought a real FM-1 back from 0.19.

## How it is built

- `lxr/` is the LXR firmware as a submodule. Its sources are compiled **unchanged**.
- `src/` is the FM-1: panel, display. The browser and the device use the same files.
- `web/` takes the place of the LXR's hardware in the browser and packs everything into one file.
- `device/` does the same for the FM-1 itself. `prepare.py` copies the LXR's sources and changes the few places that don't fit (memory, compiler).
- `fm1-base/` is the FM-1's hardware layer.

```
git clone --recurse-submodules https://github.com/hardweizen/olxr2-boris-fm1
sudo apt install clang lld wasi-libc libclang-rt-18-dev-wasm32 nodejs
web/build.sh          # build/olxr2-boris-fm1.html
node test/run.js      # plays the firmware without a browser
node device/test/projects.js device/build/host/olxr2-boris-fm1_host <empty folder>   # projects over USB MIDI, after build.py device --host
```

For the FM-1 (the compiler comes from JieLi, Linux or Docker):

```
fm1-base/tools/setup_toolchain.sh --only jieli,ac79-sdk
python3 fm1-base/tools/build.py device --release $(cat VERSION)
python3 device/installer.py device/build/olxr2-boris-fm1-$(cat VERSION).fwsc $(cat VERSION) build/olxr2-boris-fm1-installer.html
python3 device/rescue.py device/build/olxr2-boris-fm1-$(cat VERSION).fwsc $(cat VERSION) build/olxr2-boris-fm1-rescue.py
# all of it in one page
python3 device/page.py build/olxr2-boris-fm1.html build/olxr2-boris-fm1-installer.html build/olxr2-boris-fm1-rescue.py $(cat VERSION) build/olxr2-boris-fm1-$(cat VERSION).html
# the simulator, with a script of button presses (gcc-multilib):
CC=device/test/cc32 python3 fm1-base/tools/build.py device --host
device/build/host/olxr2-boris-fm1_host device/test/first.txt /tmp
```

### A newer LXR version

```
git -C lxr fetch && git -C lxr checkout <commit> && web/build.sh && node test/run.js && git add lxr
```

A new button, driver or display function of the LXR also needs work in `src/` or `web/platform.c`; the build or the test then fails or it
shows in the browser.

## What is different from the LXR

- No SD card on the FM-1: it keeps its files in 252 KB of its own flash, compressed (`device/flashdisk.c`), about ten projects. The browser version still has one in memory, so the engine `stream` is there too. On the device it is silent, and
  the five wavetables are part of the firmware.
- 64 patterns in the browser, 32 on the device (memory).
- One stereo output: everything plays there, whatever `out` says (`off` stays off).
- No faders: all voices at full level, `vol` on the MIX page sets them.
- No screensaver.
- USB audio is always on, with one layout: 8 channels to the computer, the voices on 1 to 6 and the stereo output on 7 and 8, and one stereo pair
  from it, see the [cheat sheet](cheatsheet.md#usb-audio). There is no second pair for the return of effects. The browser version has none.
- The device calculates the voices on both of its processor cores (`device/voices.h`), and the inner loops run from the RAM (`device/ram_code.py`).
- White text instead of red. Its display and button lights have a brightness of their own (CONFIG), and SHIFT + PROJECT shows what each engine and effect costs.

Licences: [NOTICE.md](NOTICE.md)
