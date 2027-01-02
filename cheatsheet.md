# Cheat sheet: OLXR2+boris for the FM-1 1.13b

Everything works as on the LXR, see the [cheat sheet of OLXR2+boris](lxr/cheatsheet.md). Here is where it is on the FM-1.

## Buttons

| LXR | FM-1 |
|---|---|
| OSC, AEG, MOD, FM, FILTER | FX, SEL, ENV, LFO, EDIT (upper row) |
| CLICK | press OSC again until its last screen |
| LFO, MIX | ARP, SEQ |
| VOICE, PERF | HOME, SAVE |
| SAVE | GLO |
| LOAD | 8th black key |
| PLAY, REC | PLAY, REC |
| SHIFT, COPY | OCT-, OCT+ |
| steps 1-16 with KIT, MORPH, ... | white keys |
| voices 1-7 | first seven black keys |
| BAR -, BAR + | 9th and 10th black key |
| encoder push | 11th black key (PUSH) |
| SHIFT + PERF | hold OCT-, press SAVE. Then let go of both: white keys = [selected breaks](lxr/cheatsheet.md#selected-breaks-shift--perf-hold-steps), KNOB 4 = [`mov`](lxr/cheatsheet.md#rotate-a-track-shift--perf-first-screen) |
| PERF + SHIFT, in this order: [control all](lxr/cheatsheet.md#control-all-hold-perf-press-shift) | hold SAVE, press OCT-. Its light stays on, OCT- can be let go of. Page keys and KNOB 1-4, PRESETS or SELECT then change all voices until SAVE is let go |
| SHIFT + RELOAD (back to the saved pattern, `mov` is 0) | hold OCT-, press the 13th white key |

## Knobs

| FM-1 | Does |
|---|---|
| SELECT | the LXR's encoder. After the last setting of the last screen comes the first again, also backwards, if `wrp` in CONFIG is on. On the OSC page CLICK is part of it |
| KNOB 1-4 | rows 1-4 of the display |
| PRESETS | turns the selected value, the one in capitals. In lists and after PUSH the same as SELECT |
| ALGORITHM | voice 1-7. Does nothing on PERF, where the voice buttons mute |
| MASTER | volume |

## Display

- The four columns of the LXR are four rows. The selected setting is in capitals.
- Line on top: voice, engine, page, screen, tempo (`EXT` / `MID`: external clock).
- On the device, the load of both processor cores is there instead of the tempo, in percent: the highest of the last second. If the line gets too
  long, the engine's name is shortened or left out.
- At the start: name and version, until the first button or for one and a half seconds.
- PUSH shows a setting with its full name, value and unit in four rows.

## On the device

- **SHIFT + PROJECT**: what costs how much, on three pages; the fourth press leaves them. 1: both processor cores, each voice, the effects together
  (the highest of the last second), and how many blocks came too late since switching on. 2: the most that each engine has cost for one voice.
  3: the same for compressor, EQ, reverb, DJ filter and the effects. `-`: not played yet. SHIFT + MORPH starts pages 2 and 3 again.
- **CONFIG, 5th screen**: `dis` brightness of the text, 1 to 16. `led` brightness of the buttons: 16 full, the unlit ones glow; 15 (as delivered)
  about an eighth of it; 14 to 1 darker still. Both are kept, saved two seconds after the last change as soon as the sequencer stands still.
- **LOAD and SAVE** work as on the LXR: kits, patterns, songs, projects and settings are kept in the FM-1's own memory. As there, changes to the current
  kit and pattern are saved by themselves two seconds after the last one, and are back after switching on; SAVE + PROJECT keeps everything together.
- There is room for about ten projects with few patterns, less with full ones. `Memory is full!`: the save was not done, the saved projects stay as
  they are. Save over one that you don't need any more.
- Saving a project takes some seconds while the sequencer runs. The sound goes on, a short gap is possible. While the sequencer stands still, the lights are
  off during a longer save. `dis` and `led` don't belong to a project.
- 32 patterns. The engine `stream` needs a card and is silent. `wavetable` has the five wavetables that come with it.
- **Projects with the web page**: `Load from FM-1` and `Save to FM-1` below the synth, over USB MIDI, while the FM-1's sequencer stands still. A project of the
  LXR-02 has 64 patterns and kits, the first 32 go to the FM-1. What is open on the FM-1 stays open until you load a project there.
- **CONFIG, last screen, `Memory to USB?`**: PUSH turns the FM-1 into a drive of the computer, to back up projects or copy them between FM-1 and LXR-02
  (folders `proj00` to `proj31`). Sound, MIDI and audio over USB stop meanwhile. **Eject the drive on the computer**, that ends it. PUSH ends it too: at once
  if no computer is there, otherwise only when pressed twice. Load a project again to hear what has changed.
- The drive shows 2 MB, but it is 252 KB with compression: kits and patterns shrink, samples don't fit. A write error on the computer means it is full.
- No question `Load waves?` in CONFIG.
- MIDI and audio over USB in both directions, see [USB audio](#usb-audio).
- The sound pauses in small pieces when the load goes beyond 92 %, so that buttons and display keep working.
- Two crashes in a row while starting: SAFE MODE, from which a firmware can be installed. PLAY tries again. Four in a row: the chip's own update mode (nothing starts), for the rescue file (README).

## USB audio

On the device, always on, 44.1 kHz, 16 bit. The FM-1 appears as an audio device with 8 inputs and 2 outputs. No driver is needed.

| FM-1 to computer | |
|---|---|
| 1 to 5 | voices 1 to 5, mono: after volume, drive and sample rate, before pan, ducking and effects, whatever their `out` is |
| 6 | voices 6 and 7 (both hihats) |
| 7+8 | the stereo output with effects, compressor, EQ, DJ filter and limiter. MASTER doesn't change it |

| Computer to FM-1 | |
|---|---|
| 1+2 | into a track with the engine `midi` and `inp` on `usb`, otherwise straight to the output (`u12`), and into the reverb |

- `u12` (CONFIG, 4th screen): `St1` and `St2` play the computer on the FM-1's output, `off` doesn't and is the setting a new FM-1 starts with. If a track takes it in, that one is shown, e.g. `Tr3`.
- `usb` on the reverb screen (SHIFT + FX, press again): how much of the computer's audio goes into the reverb, also with `u12` on `off`.
- What the computer plays straight to the output is not in 7+8, so a DAW can't feed back. Through a `midi` track or the reverb it is: switch off the
  monitoring of the recorded track in the DAW then. The channel of a `midi` track is silent.
- Voice 1 ducks the computer's audio if the compressor is on.
- The LXR's settings `usb` and `u34` don't exist here.

## Browser version

| | |
|---|---|
| Turn on FM-1 / Turn on LXR-02 | which panel to show; reload the page to choose again. Card and keys are the same |
| Projects | box below the MIDI box. **Open a project folder** (`proj05` of an LXR-02's SD card) or **ZIP**: choose its place, it opens. **Save a project as ZIP**: unpacked, it belongs on the SD card. Both take what was saved with SAVE + PROJECT. **The whole SD card** replaces all projects of the page |
| LXR-02: faders | volume of the voices 1-5, of both hihats (6 and 7) and of everything. Mouse wheel, drag or click |
| LXR-02: DATA | the encoder: mouse wheel, or drag up and down. A click pushes it |
| LXR-02: CLICK | has its own button: Shift + C |
| MIDI | box below the panel: **Switch on MIDI**, allow it in the browser, choose devices and channels. Chrome, Edge, Brave |
| MIDI in, channel | `all` or one channel: notes play the selected voice at their pitch, without looking at its `ch` and `nte`. `as set on the LXR`: every voice with this `ch` plays, as on the LXR (at first all have channel 1 and `nte` C 3: only this note plays) |
| MIDI out, channel | `as set on the LXR`: each voice on its `ch` (MIX, 2nd screen), needed for tracks with the engine `midi`. Or everything on one channel |
| following a DAW's clock | CONFIG: `bpm` on MIDI clock, as on the LXR |
| keys on the buttons | the small light labels: the computer's keys, as on your keyboard (German: Z in place of Y) |
| names on the FM-1 picture | as on the device: its own prints on the keys, the LXR's names on the tape next to them; LOAD, BAR-, BAR+ and PUSH on small stickers with an arrow to their key. Hold the mouse over a button or knob to read what it does |
| wavetables | five come with it, engine `wavetable`, `wav` 1-5: `01-VOWEL` u o a e i, `02-CRACK` crackle: record, scratched record, cable, sparks, `03-HSYNC` hard sync, `04-GLASS`, `05-DIRT`. `pos` moves through them. A folder `wavetable` on a card of your own replaces them |
| Knobs | mouse wheel, or drag up and down |
| SHIFT, LOAD, SAVE | a click holds them until the next button |
| COPY | a click holds it until source and target voice are chosen, or until BAR +. Click it again to let go |
| hold any button | right click; click it again to let go |
| steps 1-8, 9-16 | keys Q to I, A to K |
| voices 1-7 | keys 1 to 7 |
| SHIFT, LOAD | Shift, L: a short press holds them until the next button |
| SELECT, PUSH | arrow keys left and right: through the menus. Enter: PUSH |
| PLAY, REC | space bar, Backspace |
| OSC, AEG, MOD, FM, FILTER, LFO, MIX | Shift + O, A, M, G, F, L, X; again for the next screen |
| SAVE, COPY | . and +: a short press holds them as a click does |
| VOICE, PERF | V, P. Shift + V: step menu. Shift + P: track settings, again for random settings and Mikado |
| SHIFT + COPY (clear menu) | press Shift briefly, then + |
| SHIFT + step (KIT, MORPH, SONG ...) | press Shift briefly, then the key of the step |
| knob of the selected setting | arrow keys up and down: change the value, with Shift in bigger steps. In lists and after PUSH both pairs of arrows work like SELECT, right and up go forward |
| BAR -, BAR + | Shift + arrow keys left and right. SHIFT + BAR + for the track length: with the mouse |
