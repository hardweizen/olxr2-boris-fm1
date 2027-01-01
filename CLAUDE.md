# Notes for working on this repository

- `lxr/` and `fm1-base/` are submodules: never change files in them here. LXR features are developed in the LXR's repository, this one moves the link.
- `cheatsheet.md` and `README.md` list what is different from the LXR: update them in the same commit as the code. The version is in `VERSION`
  and in the title of the cheat sheet.
- The version is the one of the LXR firmware in `lxr/` (`BORIS_VERSION` in its `CMakeLists.txt`), from 1.12b on. A change of the FM-1 version alone gets a
  third number, `1.12.1b`.
- The panel layout is one table: `fm1_panel` in `src/fm1_panel.c`. Labels of the drawn panel: `web/page.html`.
- `src/` must not depend on the browser.
- WebAssembly traps when a function is called with other arguments than it is defined with. `wasm-ld` only warns ("function signature mismatch"): take it as an error.
- The device: `fm1-base/tools/build.py` runs from the repository's root. Changes to the LXR's code for the device go into `device/prepare.py`, which counts its hits.
- The device's audio interrupt runs the whole LXR on 7.9 KB of stack: no big local buffers.
- The device: buttons and files run in the main loop with the audio interrupt locked out, card access lets it in (`wait_begin` in `device/platform.c`).
  Nothing in the interrupt may touch the card.
- USB audio: `usbAudio_*` in `device/platform.c`, `app_usb*` in `device/app.c`. The LXR's blocks go to the computer one by one, 64 frames; the
  display is drawn in strips of 24 rows to have the RAM for it.
- The start screen (`app_splash`) runs before `app_init()` and before SAFE MODE: a crash there leaves only the chip's update mode (`device/rescue.py`).
  `plat_enc()` and `plat_unlock()` switch the interrupts on, whatever they were: nothing before `app_init()` may read the panel. The simulator has no
  interrupts; it stops when the panel is read too early.
- Projects for the page: `src/fm1_files.c` answers requests, `web/projects.js` asks them, in the page through `Machine.files()`, on the device as SysEx
  (`app_sysex`, at most 640 bytes in a message). Tests: `test/run.js`, `device/test/projects.js`. Projects are counted from 0, as the LXR shows them.
- `plat_disk_mode()` only signs off from USB: the platform's main loop signs on again, so a dialog that blocks it calls `usb_retry()` (`app_diskPoll`).
- "Memory to USB": `menu_cardToUsb()` of the LXR's menu, its `usbCard_*` in `device/platform.c`, the blocks in `device/app.c`. In the simulator `FM1_DISK_COMMAND`
  plays the computer: it changes the file `$IMAGE` (mtools), then the disk is ejected.
- `device/page.py` puts browser version, installer and rescue file into one page: that is what is handed over.
- The website https://hardweizen.github.io/olxr2-boris-fm1/ is the folder `docs/` of `main`, built by GitHub Pages (Jekyll, layout and CSS of its own).
  With every release copy the page that is handed over to `docs/synth/index.html` and raise the versions in `docs/manual/index.md`.
- The manual, `docs/manual/index.md`, is for LXR-02, FM-1 and browser, and the same file is in the LXR's repository (with `docs/lxr.jpg` and `docs/fm1.jpg`):
  change both. It is in our own words: no text or pictures from Erica Synths' manual.
- `device/flashdisk.c` has its own test on the PC: `device/test/flashdisk_test.c`.
- Before a commit: `web/build.sh && node test/run.js`, and for the device the simulator with `device/test/first.txt` and `device/test/fuzz.py`.
- `docs/BUILDING.md` has the build steps and the differences in detail, the README only the short version. Release texts: `.github/releases/`.
- Every release text links the web version and the manual on GitHub Pages at the top.
- As long as the version is a beta (`1.12b`), README and every release text have the beta note word for word, as in the LXR's repository.
  `build.py --release` takes no letters: 1.12b is the package 1.12. Releases are named "OLXR2+boris for the FM-1 <version> - <changes>".
- `fmhub.json` and `docs/card.png` are the card on The Firmware Hub (thefirmwarehub.com), read from `main`. It offers the newest release with a `.fwsc`,
  so every release needs the package attached.
