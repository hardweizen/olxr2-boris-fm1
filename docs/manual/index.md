# OLXR2+boris: the manual

I hate preparing things in advance, and my goldfish brain can't remember too many button combinations. So this manual is for people like me: enough to get a beat going right away, and the rest to look up when you need it.

It covers the LXR-02 (version 1.13b), the FM-1 (1.13b) and the browser. It is the same firmware on all three, so there is one manual. Where something differs, it says so.

You don't need a device to follow along: [open the synth in your browser](https://hardweizen.github.io/olxr2-boris-fm1/synth/) and choose a panel.

> **This is a beta release.** It is not recommended to be used in an actual live show, though the author personally doesn't care and does it anyway.
> If you notice any strange or faulty behaviour please get in touch so we can fix it.

<nav class="toc" aria-label="Contents" markdown="1">

1. [Your first beat](#your-first-beat)
2. [The panels](#the-panels)
3. [Display, knobs and menus](#display-knobs-and-menus)
4. [Saving and loading](#saving-and-loading)
5. [Steps and patterns](#steps-and-patterns)
6. [Shaping sounds](#shaping-sounds)
7. [Voice engines](#voice-engines)
8. [Playing in a scale](#playing-in-a-scale)
9. [Let chance play along](#let-chance-play-along)
10. [Effects and mix](#effects-and-mix)
11. [Playing live](#playing-live)
12. [Songs](#songs)
13. [Computer, MIDI and USB audio](#computer-midi-and-usb-audio)
14. [Settings](#settings)
15. [What the FM-1 and the browser do differently](#what-the-fm-1-and-the-browser-do-differently)
16. [Installing and updating](#installing-and-updating)
17. [If something goes wrong](#if-something-goes-wrong)

</nav>

**How to read this:** buttons are in capitals and have the names of the LXR-02. "SHIFT + FX" means: hold SHIFT and press FX. `frq` is something you see on the display. If you play on an FM-1, keep the [table of its buttons](#fm-1) next to you.

## Your first beat

Five minutes, no prep. You start with an empty pattern.

1. **Kick.** Voice 1 is selected. Press the step buttons 1, 5, 9 and 13, then PLAY.
2. **Hi-hat.** Press voice button 6, then the steps 3, 7, 11 and 15.
3. **Snare.** Press voice button 4, then the steps 5 and 13.
4. **Room for the snare.** Press MIX three times and turn knob 1 up: `fx` sends the snare into a delay that follows the tempo.
5. **Surprise.** Select voice 2. Hold SHIFT and press PERF three times until `den` and `rng` appear. Turn knob 1: a random rhythm. Turn knob 2: random notes. Don't like it? Wait a second and turn again. Nobody has to know.
6. **Shape it.** Press VOICE to leave that screen, then FILTER, and turn knob 1.
7. **Perform it.** Press PERF and hold step 11: the beat stutters until you let go. Try the steps 8 to 16.
8. **Keep it.** Hold SAVE and press PROJECT (step 11). Click the encoder twice.

One thing to remember from here: menus such as the one with `den` and `rng` stay open. **VOICE always brings you back** to the pages of the selected voice.

## The panels

### LXR-02

![The LXR-02's panel, as the browser version shows it](../lxr.jpg)

- **Step buttons 1 to 16:** the steps of the selected voice. With SHIFT, LOAD or SAVE held, they do what is written below them (KIT, SONG, FX ...).
- **Voice buttons 1 to 7:** choose the voice you see and edit. A fresh kit has three drums, snare, cymbal, closed and open hi-hat, but every voice can be something else.
- **OSC to MIX:** the pages with the sound settings of that voice.
- **VOICE, PERF, LOAD, SAVE:** what you are working on.
- **Encoder:** turn it to move and to change, press it to click.
- **Faders:** the volume of each voice, and of everything.

The keys on the buttons in the picture are the ones of your computer keyboard, for the browser version.

### FM-1

![The same on the FM-1. The tape shows the LXR-02's names](../fm1.jpg)

| LXR-02 | On the FM-1 |
|---|---|
| steps 1 to 16 | white keys |
| voices 1 to 7 | first seven black keys |
| OSC, AEG, MOD, FM, FILTER | FX, SEL, ENV, LFO, EDIT |
| CLICK | OSC again, until its last screen |
| LFO, MIX | ARP, SEQ |
| VOICE, PERF | HOME, SAVE |
| SAVE | GLO |
| LOAD | 8th black key |
| BAR -, BAR + | 9th and 10th black key |
| encoder: turn, click | SELECT, and PUSH on the 11th black key |
| SHIFT, COPY | OCT-, OCT+ |
| PLAY, REC | PLAY, REC |
| knobs 1 to 4 | KNOB 1 to 4 |

Two more knobs help: PRESETS turns the selected value, ALGORITHM goes through the voices. There are no faders: set the levels with `vol` on the MIX page.

### Browser

Use the mouse, the computer keyboard or a MIDI device. Turn knobs with the mouse wheel or by dragging up and down. SHIFT, LOAD and SAVE stay down after a click until you press the next button. A right click holds any other button, and a second one lets it go.

| Keys | Do |
|---|---|
| Q to I, A to K | steps 1 to 8, 9 to 16 |
| 1 to 7 | voices |
| space bar, Backspace | PLAY, REC |
| V, P, L | VOICE, PERF, LOAD |
| . and + | SAVE, COPY |
| Shift + O, A, M, G, F, L, X | OSC, AEG, MOD, FM, FILTER, LFO, MIX |
| arrows left and right | through the settings |
| arrows up and down | change the value |
| Enter | click the encoder |

The rest is under "Mouse and keyboard" below the synth.

## Display, knobs and menus

A page shows up to four settings, one for each knob. The LXR-02 has them side by side, the FM-1 one below the other. Many pages have more than one screen:

- **Next screen:** press the same button again. That also works for SHIFT + FX and the other menus.
- **Or go through everything with the encoder:** the selected setting is in capitals. After the last one it starts over with the first.
- **Click the encoder** to see one setting large, with its full name and its value in Hz, ms or dB. Turn to change it, click again to leave.
- **SHIFT + knob** changes values in bigger steps.

## Saving and loading

A **project** holds everything: kits, patterns and songs. A **kit** is the sound of all voices with effects and scale. A **pattern** is the steps of all tracks. It remembers which kit it belongs to and loads it, unless you switch `kcm` off in the [settings](#settings).

| To save or load | Hold SAVE or LOAD and press |
|---|---|
| a kit | KIT (step 8) |
| a pattern | PATTERN (step 16), then a step button. BAR - and BAR + show the next 16 places |
| a song | SONG (step 10) |
| the project with everything in it | PROJECT (step 11) |
| one voice from another kit (LOAD only) | step 1 to 7 |

Choose the place with the encoder and click. When saving, it asks `Edit Name?`: click for no, or turn to the left for yes and give it a name.

- **What you are working on is safe:** changes to the current kit and pattern are remembered two seconds after the last one, also when you switch off.
- **Save a pattern before you go to another one.** Otherwise its changes are gone, and no goldfish will remember them for you.
- **Go back:** SHIFT + RELOAD brings back the saved kit and pattern.
- **From other projects:** the lists of kits and patterns have an entry `Change Project`.

## Steps and patterns

Press a step button to switch a step on or off. The buttons show the selected voice.

### Longer, shorter, faster

- **More bars:** SHIFT + BAR + makes the track one bar longer, up to four bars. COPY + BAR + does the same and copies the current bar into the new one. BAR - and BAR + move between them.
- **Any length:** SHIFT + LAST STEP, then press the step where the track should end. Tracks of different lengths drift against each other. Press SHIFT + LAST STEP twice to change all tracks together.
- **Speed:** on the same screen, knob 2 sets `spd`.

| `spd` | A step is |
|---|---|
| `/4` `/2` | a quarter, an eighth |
| `3/4` | an eighth triplet |
| `x1` | a sixteenth, the normal speed |
| `3/2` | a sixteenth triplet |
| `x2` `x4` | a 32nd, a 64th |

The pattern changes when its longest track is through.

### Settings for a single step

SHIFT + VOICE opens the step menu. Press a step to choose it, turn the knobs to change it. Press the same step again for the next screen.

| Setting | What it does |
|---|---|
| `vel` | velocity |
| `nte` | note. C4 is the pitch of the voice as you have tuned it |
| `prb` | how likely the step plays |
| `cnd` | when it plays: `1:2` is the first of every two rounds, `3:4` the third of every four |
| `flm` | flam: the step repeats up to eight times |
| `shf` | plays earlier or later |
| `dst` `val` | two automations: a setting of the voice and its value on this step |

**A sound of its own for a step:** on any page of the voice, hold the step until it blinks and turn a knob. Only this step changes, with up to two settings per step.

**Several at once:** hold more steps and turn. Each one moves from its own value, so accents and melodies stay.

### Recording

Press REC while it plays.

- MIDI notes and [rolls](#playing-live) are written into the pattern.
- Knobs you turn are recorded as automation. SHIFT + REC chooses into which of the two lanes.
- Hold SHIFT + COPY to erase steps of the voice while they go by.

### Copy and clear

- **Copy a track:** hold COPY, press the voice to copy, then the one to copy it to.
- **Clear:** hold SHIFT and press COPY, choose with the encoder what to clear, and press COPY again. `clear [steps]?` resets note, velocity and the other settings of all steps but leaves the rhythm.

## Shaping sounds

These are the pages of a voice with the drum engine. Other engines have their own settings on OSC, MOD and FM, the rest stays the same.

| Page | Settings |
|---|---|
| OSC | `coa` pitch in semitones, `fin` fine tuning, `wav` waveform, `pwm` pulse width, `qnt` play in the scale |
| AEG, the volume envelope | `atk` attack, `dec` decay, `slp` shape of the decay |
| MOD | pitch envelope: `dec` decay, `slp` shape, `mod` amount. Second screen, velocity: `dst` which setting it moves, `amt` how much, `vol` whether it changes the volume |
| FM | `amt` amount, `frq` pitch and `wav` waveform of the second oscillator, `mod` whether it modulates the first or is mixed with it |
| CLICK | a short attack in front of the sound: `wav` which one, `vol` level, `frq` pitch |
| FILTER | `frq` cutoff, `res` resonance, `typ` type, `drv` drive |
| LFO | `frq` speed, or `snc` in time with the beat, `mod` amount, `wav` shape. Second screen: `rtg` which voice restarts it, `ofs` where it starts, `voi` and `dst` what it moves |
| MIX | `vol` `pan`, `srt` lower sample rate for grit, `drv` drive. Second screen: `out` output, `len` track length, `ch` MIDI channel, `nte` MIDI note. Third screen: `fx` and `rev`, the [sends](#effects-and-mix) |

An LFO can also move settings of another voice (`voi`), or with `Prf` the DJ filter and the sample rate of everything.

Voices 6 and 7 are a pair, like a closed and an open hi-hat: they share one sound with two decay times, and each cuts the other off.

## Voice engines

An engine is what makes the sound. Select a voice, press SHIFT + KIT, turn to an engine and click. Volume and sends stay, and so do envelope and filter if you have changed them.

| Engine | Good for |
|---|---|
| drum, snare, cymbal, hi-hat | the LXR's own drums. The drum engine also makes basses |
| stream | long samples from the SD card, made for the LXR-02 |
| VA | analog basses, acid, reese |
| sine | round kicks, toms, sub |
| fm | bells, metal, hard basses |
| modal | things you hit: strings, wood, skins, bells |
| string | plucked strings, from guitar to sitar |
| particle | clouds of random grains |
| wavetable | moving, digital sounds |
| midi | no sound of its own: plays a VST or another synth |

What to turn first:

- **VA:** `shp` goes from triangle over saw to pulse. For acid: a short `fdc`, a lot of `fam` and resonance, a little `gld`. For a reese: `det` around the middle, a long decay, no `fam`.
- **sine:** `swp` and `swd` are the pitch drop of a kick, `clk` its click, `fld` folds the wave and makes it dirty.
- **fm:** `ra1` sets the character, `de1` how much of it. Above the middle, `de1` falls off after each hit.
- **modal:** `str` is the material, `dmp` how long it rings, `exc` what it is hit with.
- **string:** `dmp` how long it rings, `str` from sitar to stiff metal.
- **particle:** `den` how many grains, `spr` how far their pitches scatter, `res` from a small room to ringing.

All settings of all engines: [engines in detail](https://github.com/hardweizen/olxr2-boris/blob/main/docs/ENGINES.md).

### Wavetables

`pos` moves through the wavetable. Let an LFO or the velocity do it. `wav` chooses one of up to five wavetables, `sub` adds an octave below.

On the LXR-02, put your own WAV or AIFF files into a folder `wavetable` on the SD card. The first five are loaded when you switch it on. Ready-made ones, for example for Serum, work as they are. Of any other file, short pieces become the waves: that can sound wonderfully broken.

The FM-1 and the browser come with five: vowels, crackle, hard sync, glass and dirt.

### Long samples from the SD card

The engine `stream` plays WAV and AIFF files straight from the SD card, as long as you like: loops, vocals, whole backing tracks. One voice in a kit can use it.

1. Put the files into a folder `streams` on the card, best with 44.1 kHz and 16 bit. Subfolders are fine.
2. Choose the engine `stream` and click on `smp` for the list of files.
3. `trg` = `run` lets a sample play on over the end of the pattern, `new` starts it at each step.
4. `sta` is where it starts, `len` how many steps it lasts. With `lop` = `on` and an LFO on `sta`, it wanders through the file in time.

The FM-1 has no SD card, so `stream` stays silent there. In the browser it plays the samples of an SD card that you open with "The whole SD card", as long as all files together are smaller than 12 MB.

To stop a long sample, mute the track, stop the sequencer or give it a step with velocity 0.

## Playing in a scale

Press PERF until `roo` and `scl` appear: root note and scale of the kit. Then switch on `qnt` on the OSC page of each voice that should follow. From then on every note is in key, whatever you turn. Very handy if you'd rather turn knobs than learn scales. The scales are major, minor, both pentatonics, blues, dorian, phrygian, harmonic minor, and root with fifth.

Random notes always use this scale, also for voices with `qnt` off.

## Let chance play along

For everyone who doesn't like to prepare: let the machine come up with something and keep what works.

SHIFT + PERF opens three screens for the selected track. Press it again for the next one.

**1. Euclid.** `len` is the length, `stp` spreads that many hits as evenly as possible, `rot` turns the result round.

`mov` on the same screen moves all steps of the selected track, up to 16 steps later or earlier, against all the other tracks. The lights move along, and every step takes its note and all its settings with it. At 0 the track is back in place. Save the pattern if you want to keep it, SHIFT + RELOAD brings back the saved one.

**2. Track settings.** They work on top of the steps, which stay as you made them.

| Setting | What it does |
|---|---|
| `prb` | how likely the steps of the track play |
| `vel` | makes hits randomly softer, up to this much |
| `hum` | lets the timing drift a little, like a player |
| `not` | 1 to 50, Game of Life: the pattern starts to live and changes each time the track starts over. 51 to 100: random notes, the higher the wilder |

**3. Mikado.** Like throwing the sticks: `den` throws a rhythm, `rng` throws notes. Keep turning and the same throw gets denser or wider. Pause for a second and the next turn is a new throw. The result is a normal pattern that you can edit. `off` brings back what was there, as long as you stay on this screen.

For variation you can plan, use `cnd` in the [step menu](#settings-for-a-single-step).

## Effects and mix

Every voice has two sends on the third screen of its MIX page: `fx` into the effect and `rev` straight into the reverb. The dry sound goes to `out`. With `out` on `off` you only hear the sends.

SHIFT + FX opens the effects, press it again for the next screen:

| Screen | Settings |
|---|---|
| Effect | `typ`: delay, tape delay, spiral delay, drive, ring modulator, compressor or off. The second `typ` of delay and tape is `Fre` for a free time or `Syn` to follow the tempo. `spr` makes all three delays wider |
| Its settings | for the delay: `tim` time or note length, `ton` tone, `fbk` feedback |
| Tape delay | `tap`: `tim` time or note length, `flu` flutter, how unsteady the tape runs, `sat` saturation, warmer and darker every time round, `fbk` feedback |
| Spiral delay | `spi`: every echo is higher or lower than the one before. `pre` a preset to start from, `frq` how far, `tim` time, `sid` which way (left down, middle both, right up), `fbk` feedback |
| Reverb | `fx` how much of the effect goes on into the reverb, `dec` decay, `dmp` darker tail |
| Compressor | voice 1 pushes everything else down, as you know it from techno: `duc` how deep, `thr` from which level, `atk` and `rel` how fast |
| EQ | `low` `mid` `hi` like on a DJ mixer, `frq` the frequency of the mids |

The spiral delay has five presets to start from: `Spi` for spirals, `Cho` a chorus, `Pha` a phaser, `Res` a resonator that `tim` tunes, `Wob` for pulsing echoes. Turn the knobs from there. Up to 28, `frq` is a slow movement. From 29 on, every step is a semitone, and a dot in front of the number marks the root and the fifth of your scale. Turning `tim` bends the echoes of tape and spiral delay. Above 115, `fbk` doesn't let them end.

Effects belong to the kit. The **DJ filter** doesn't: it is on the second screen of PERF, for playing live. Turn `dj` left for a low-pass, right for a high-pass, and leave it in the middle for none. `res` is its resonance.

The way of the sound: voices, effect, reverb, compressor, EQ, DJ filter, limiter.

## Playing live

This is what the whole thing is for. (Yes, it is still a beta. See above.)

Press PERF. The first two screens have the tempo `bpm`, the rate of the rolls, `mrp` to morph into another kit (load it with LOAD + MORPH), the sample rate of everything, shuffle and the DJ filter.

### Mutes and rolls

- **Mute:** on the PERF page press a voice button. Everywhere else: SHIFT + voice button.
- **Roll:** hold a step button from 1 to 7. `rol` sets how fast.

### Effects while you hold a button

| Step | Name | What happens |
|---|---|---|
| 8 | `Swap` | the kick pauses and the other tracks play each other's rhythms. A new mix with each press |
| 9 to 12 | `Loop 4` `8` `16` `32` | repeats a quarter, an eighth, a sixteenth, or a sixteenth at double speed |
| 13 | `Low-pass` | closes over two bars |
| 14 | `High-pass` | opens over two bars |
| 15 | `Dub` | everything into delay and reverb, until it becomes a wall of noise. The voices fade out over two bars, then there are only the echoes |
| 16 | `Short` | cuts every sound short |

Combine them. When you let go, the pattern is exactly where it would have been. Nothing is saved.

### Play only some steps

Press SHIFT + PERF, let go of SHIFT and hold a few step buttons. Now only these steps play, on all tracks, one after the other in the order in which you pressed them, round and round. One step alone stutters, three run against the beat. Add some, drop some. When you let go of the last one, the pattern is exactly where it would have been.

### Change sounds and jump back

Hold PERF, press OSC, FILTER or another page button and turn as many knobs as you like. The voice buttons choose the voice. Let go of PERF, and everything is back as it was.

If the new sound is better: press REC before you let go. To keep it for good, save the kit.

### Control all

The same for the whole kit: hold PERF, press SHIFT, then FILTER, and turn the cutoff. All voices move, each from its own value, so the kit keeps its balance. You can let go of SHIFT, its light stays on. Go through as many pages as you like. Let go of PERF, and everything is back as it was; press REC before that, and it stays.

The order matters: PERF first, then SHIFT. Settings that belong to an engine move only on voices with the same engine, and MIDI tracks are left alone. Press SHIFT again and hold it for bigger steps.

In the browser nothing has to be held: press P, then Shift, let go of both, turn knobs with the mouse, and press P again at the end. Or right click on PERF and click on SHIFT.

### Changing patterns

SHIFT + PATTERN, then a step button. The next pattern starts when the current one is through. You don't have to stop to load kits or save, except where this manual says so.

## Songs

SHIFT + SONG shows a list of up to 64 entries.

1. Turn to an entry and click. Turn to choose a pattern and click again.
2. Besides patterns there are `END`, `LOOP` (back to the start) and `REP`, which repeats the pattern above it.
3. SHIFT + COPY removes an entry.
4. **SHIFT + PLAY** plays the song from its start.
5. Save it with SAVE + SONG.

## Computer, MIDI and USB audio

### USB audio

**LXR-02:** press SHIFT + CONFIG until `usb` appears.

| `usb` | To the computer | From the computer |
|---|---|---|
| `off` | only MIDI | only MIDI |
| `2ch` | the stereo output, for recording | channels 1+2 and 3+4 |
| `6ch` | voices 1 to 5, and 6+7 together, each on its own channel | channels 1+2 and 3+4 |

Channels 1+2 are meant for a synth on the computer, 3+4 for the return of your effects.

**FM-1:** always on. Channels 1 to 6 are the voices (6 and 7 together), 7+8 the stereo output. One stereo pair comes back.

**Avoid feedback:** in your DAW, switch off the monitoring of the track you record on.

The browser version has no USB audio.

### Play a VST or another synth

1. Give a voice the engine `midi`.
2. Give it a MIDI channel of its own: MIX, second screen, `ch`. In a new kit all voices send on the same one.
3. Program notes as always. `gat` on the OSC page sets their length.
4. The knobs send MIDI CCs, for example cutoff 74 and resonance 71 on the FILTER page.
5. To bring its sound back into the mix by USB, set `inp` on the OSC page to `usb`. Volume, sends and ducking then work on it like on any voice.

### Clock

In CONFIG, turn `bpm` all the way down to `EXT` to follow an external clock. In the browser, switch on MIDI below the synth first.

### Files

- **LXR-02, the SD card as a drive:** SHIFT + CONFIG until `SD card to USB?`, click. The sound stops meanwhile. Eject the drive on the computer when you are done.
- **FM-1, its memory as a drive:** SHIFT + CONFIG until `Memory to USB?`, press PUSH. Eject it on the computer, too.
- **Browser:** below the synth, open a project folder from the SD card or a ZIP, save a project as ZIP, or copy projects from and to an FM-1.

A project is a folder such as `proj05`. It is the same on all three, so a beat from the browser can move to your LXR-02. Save it with SAVE + PROJECT first: only what is saved is copied.

All MIDI messages are in the [cheat sheet](https://github.com/hardweizen/olxr2-boris/blob/main/cheatsheet.md#midi).

## Settings

SHIFT + CONFIG, again for the next screen. These belong to the device, not to the kit.

| Setting | What it does |
|---|---|
| `bpm` | tempo, or external clock |
| `shu` | shuffle |
| `ch` | the global MIDI channel |
| `ssv` | screen saver |
| `mtx` `mrx` | which MIDI messages are sent and received |
| `mrt` | passes MIDI on between USB and the MIDI jacks |
| `flw` | the step buttons follow the bar that is playing |
| `kcm` | `Aut`: a pattern loads its kit |
| `cki` `cko` | pulses per quarter note of the clock input and output |
| `lim` | limiter on the outputs |
| `wtf` | `on` makes low notes of the classic waveforms brighter |
| `usb` `u12` `u34` | [USB audio](#usb-audio) and the outputs for what the computer sends (LXR-02) |
| `wrp` | menus start over after the last setting |
| `dis` `led` | brightness of display and buttons (FM-1) |

## What the FM-1 and the browser do differently

| | LXR-02 | FM-1 | Browser |
|---|---|---|---|
| Patterns in a project | 64 | 32, of a bigger project the first 32 | 64 |
| Memory | SD card | built in, about ten projects | in your browser. Save a ZIP now and then |
| Engine `stream` | yes | no | with a whole SD card, up to 12 MB |
| Wavetables | your own | the five that come with it | those five, or your own with a whole SD card |
| Outputs | two stereo | one stereo | one stereo |
| Faders | yes | no, use `vol` | on the LXR-02's panel |
| USB audio | switched on in CONFIG | always on | no |
| MIDI | USB and MIDI jacks | USB | Chrome, Edge, Brave |

On the FM-1, SHIFT + PROJECT shows how busy the processor is. More about the FM-1 and the browser: [cheat sheet of the FM-1 version](https://github.com/hardweizen/olxr2-boris-fm1/blob/main/cheatsheet.md).

## Installing and updating

You install it at your own risk. Back up your projects first.

### LXR-02

1. Download the `.img` file from the [releases](https://github.com/hardweizen/olxr2-boris/releases).
2. Copy it to the top folder of the SD card and delete other files there that start with `LXR` and end with `.img`.
3. Switch the LXR-02 off. Hold the encoder and switch it on, until `LXR Updater` appears.
4. Wait for `Update OK!`.

Your kits, patterns and projects still work. The official firmware from Erica Synths goes back on in the same way.

### FM-1

1. Open the [synth page](https://hardweizen.github.io/olxr2-boris-fm1/synth/) in Chrome, Edge or Brave and connect the FM-1 by USB.
2. Press **Install** at the bottom of the page. Don't unplug the cable while it writes.

What M-VAVE's own firmware has saved on the FM-1 may be lost. "Back to the stock firmware" on the same page puts it back.

## If something goes wrong

| What you see | What to do |
|---|---|
| A voice is silent | is it muted? Is `out` on `off`, or its fader down? |
| Everything is dull or thin | you forgot the DJ filter: SHIFT + RELOAD, or `dj` to the middle. SHIFT + RELOAD also brings back the saved kit and pattern |
| The DJ filter closes when the DAW stops | some DAWs then send CC 1 = 0, which moves the filter. Don't send the mod wheel to the LXR |
| `Crash! Restart` with a code (LXR-02) | take a photo of the code, switch off and on again, and send it to us |
| `Memory is full!` (FM-1) | nothing was saved. Save over a project that you don't need any more |
| `SAFE MODE` (FM-1) | it crashed twice while starting. PLAY tries again, or install the firmware once more |
| The FM-1 no longer starts | the synth page has a rescue file for Linux and says how to use it |

Found a bug? [Tell us on GitHub](https://github.com/hardweizen/olxr2-boris-fm1/issues), and say whether it was on the LXR-02, the FM-1 or in the browser.

Every button combination on one page: [cheat sheet](https://github.com/hardweizen/olxr2-boris/blob/main/cheatsheet.md).

This manual is written for this firmware. For the LXR-02 itself, its connections and its original functions there is the [manual by Erica Synths](https://www.ericasynths.lv/media/LXR_manual.pdf).
