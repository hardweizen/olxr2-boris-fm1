# Building OLXR2+boris for the FM-1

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
V=$(tr -d b < VERSION)   # the build tool takes no letters: 0.22.1b is the package 0.22.1
fm1-base/tools/setup_toolchain.sh --only jieli,ac79-sdk
python3 fm1-base/tools/build.py device --release $V
python3 device/installer.py device/build/olxr2-boris-fm1-$V.fwsc $(cat VERSION) build/olxr2-boris-fm1-installer.html
python3 device/rescue.py device/build/olxr2-boris-fm1-$V.fwsc $(cat VERSION) build/olxr2-boris-fm1-rescue.py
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

## The rescue file

It is made by `device/rescue.py PACKAGE.fwsc VERSION OUT.py` and tested by `device/test/rescue_test.py`; it brought a real FM-1 back from 0.19.

## What is different from the LXR, in detail

- No SD card on the FM-1: it keeps its files in 252 KB of its own flash, compressed (`device/flashdisk.c`), about ten projects. The browser version still has one in memory, so the engine `stream` is there too. On the device it is silent, and
  the five wavetables are part of the firmware.
- 64 patterns in the browser, 32 on the device (memory).
- One stereo output: everything plays there, whatever `out` says (`off` stays off).
- No faders: all voices at full level, `vol` on the MIX page sets them.
- No screensaver.
- USB audio is always on, with one layout: 8 channels to the computer, the voices on 1 to 6 and the stereo output on 7 and 8, and one stereo pair
  from it, see the [cheat sheet](../cheatsheet.md#usb-audio). There is no second pair for the return of effects. The browser version has none.
- The device calculates the voices on both of its processor cores (`device/voices.h`), and the inner loops run from the RAM (`device/ram_code.py`).
- White text instead of red. Its display and button lights have a brightness of their own (CONFIG), and SHIFT + PROJECT shows what each engine and effect costs.
