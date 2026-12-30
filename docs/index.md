# OLXR2+boris

An improvised techno machine in one box: custom firmware for the Erica Synths LXR-02, and now also for the M-VAVE FM-1.

I like techno and playing live, but I hate carrying stuff and preparing things in advance. So this is my personal "best of" compilation, inspired by other machines (most of which I owned over the years), for people who'd rather turn knobs than plan. You don't even need the box: try it right here in the browser.

<div class="go"><a class="first" href="synth/">Play it in the browser</a> <a href="manual/">Read the manual</a></div>

![The LXR-02's panel in the browser, with a pattern on the step buttons](lxr.jpg)

## What it does

- Seven voices, and an engine of your choice for each: drums, cymbals, plucked strings, FM, a virtual analog bass, wavetables and more.
- A sequencer with up to 64 steps, its own length and speed for each track, and sound settings for single steps.
- Random patterns, probability, conditions and a Game of Life, all in the scale you choose.
- Delay, reverb, compressor with ducking, EQ and DJ filter.
- Effects under your fingers for breaks and build-ups, and sound changes that jump back when you let go.
- USB audio and MIDI, and tracks that play your VSTs or other synths.

## Browser, FM-1 or LXR-02

It is the same firmware with the same sound and sequencer. For the most part it does the same things, too:

| | LXR-02 | FM-1 | Browser |
|---|---|---|---|
| Patterns in a project | 64 | 32 | 64 |
| Long samples (engine `stream`) | from the SD card | no | short ones, with a whole SD card |
| Wavetables | up to five of your own | the five that come with it | those five, or your own with a whole SD card |
| Outputs | two stereo | one stereo | one stereo |
| Faders | yes | no | on the LXR-02's panel |
| USB audio | yes | yes | no |
| MIDI | USB and MIDI jacks | USB | Chrome, Edge, Brave |

Projects move between all three. The browser version keeps yours in this browser, on this website. If you have used the page as a downloaded file before, save your projects there as ZIP and open them here.

![The same drum machine on the panel of the FM-1](fm1.jpg)

## Put it in your box

- **LXR-02:** [download the firmware](https://github.com/hardweizen/olxr2-boris/releases), copy it to the SD card and switch the LXR on with the encoder held. [The steps in the manual](manual/#installing-and-updating)
- **FM-1:** connect it by USB, open [the synth page](synth/#install) in Chrome, Edge or Brave and press **Install** at the bottom. [Read this first](manual/#installing-and-updating)

> **This is a beta release.** It is not recommended to be used in an actual live show, though the author personally doesn't care and does it anyway.
> If you notice any strange or faulty behaviour please get in touch so we can fix it.

You install it at your own risk.
