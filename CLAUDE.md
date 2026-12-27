# Notes for working on this repository

- `lxr/` and `fm1-base/` are submodules: never change files in them here. LXR features are developed in the LXR's repository, this one moves the link.
- `cheatsheet.md` and `README.md` list what is different from the LXR: update them in the same commit as the code. The version is in `VERSION`
  and in the title of the cheat sheet.
- The panel layout is one table: `fm1_panel` in `src/fm1_panel.c`. Labels of the drawn panel: `web/page.html`.
- `src/` must not depend on the browser.
- WebAssembly traps when a function is called with other arguments than it is defined with. `wasm-ld` only warns ("function signature mismatch"): take it as an error.
- Before a commit: `web/build.sh && node test/run.js`.
