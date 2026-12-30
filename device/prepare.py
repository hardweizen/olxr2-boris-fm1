#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copies the LXR's sources (submodule lxr/) to device/build/port and changes there what doesn't fit the FM-1. Every
change must hit exactly as often as it says: an LXR that has moved on stops the build instead of building something else."""
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LXR, OUT = ROOT / "lxr", ROOT / "device" / "build" / "port"
# not for the FM-1: drivers, replaced by device/platform.c and src/fm1_lcd.c. menu.c comes in through src/fm1_menu.c
SKIP = re.compile(r"/(main|crash|delay|syscall|syscalls|sysmem|lcd|DIO|encoder|menu|AudioCodecManager|cs4344_cs5343|flash_if|"
                  r"stm32f7xx_it|stm32f7xx_hal_msp|system_stm32f7xx)\.c$|/USB/")
SECTIONS = [(r'__attribute__ ?\(\(section\("\.(?:dtcm|dtcmz|itcm_text)"\)\)\)', "")]
CHANGES = {
    # the FM-1 has less memory: 32 patterns and kits instead of 64
    "Core/Inc/Soundengine/Sequencer/sequencer.h": [(r"#define NUM_PATTERN 16\*4 ", "#define NUM_PATTERN 32 ", 1),
                                                     (r"#define MAX_PATTERN 64", "#define MAX_PATTERN 32", 1)],
    # JieLi's compiler has no functions of type __fp16. The value is stored as __fp16 right away
    "Core/Src/Soundengine/DSPAudio/FX/Delay.c": [(r"static inline __fp16 Delay_feedback", "static inline float Delay_feedback", 1),
                                                 (r"return \(__fp16\)val;", "return val;", 1)],
    "Core/Inc/Parameters.h": [(r"#define NUM_KIT_SLOTS 64", "#define NUM_KIT_SLOTS 32", 1)],
    # the whole LXR runs in the audio interrupt, whose stack is small: its big buffers go to the RAM. Nothing here runs twice at once
    "Core/Src/Soundengine/DSPAudio/mixer.c": [(r"(?m)^(\t+)(int(?:16|32)_t \w+\[OUTPUT_DMA_SIZE(?:\*2)?\];)", r"\1static \2", 6)],
    "Core/Src/Soundengine/FxBus.c": [(r"(?m)^(\t+)(int32_t \w+\[OUTPUT_DMA_SIZE\*2\];)", r"\1static \2", 2)],
    "Core/Src/Soundengine/DSPAudio/FX/TailReverb.c": [
        (r"(?m)^(\t+)(int32_t in\[OUTPUT_DMA_SIZE\*2\];)", r"\1static \2", 1),
        (r"(?m)^(\t+)(float inL\[RVB_FRAMES\], inR\[RVB_FRAMES\];)", r"\1static \2", 1),
        (r"(?m)^(\t+)(float d\[NUM_LINES\]\[RVB_FRAMES\];)", r"\1static \2", 1)],
    "Core/Src/Soundengine/DSPAudio/ShardVoice.c": [(r"(?m)^(\t+)((?:float|int16_t) \w+\[SHARD_BLOCK_SIZE\];)", r"\1static \2", 3)],
    # a negative number becomes 0 on the STM32, that isn't certain on the FM-1
    "Core/Src/Soundengine/DSPAudio/Oscillator.c": [
        (r"\(uint32_t\)\((modBuffer\[i\]|modOsc->output)\*osc->fmMod\)", r"fm1_toUnsigned(\1*osc->fmMod)", 8),
        (r"return \(\(\(TABLESIZE\*f\)/REAL_FS\)\)\*1048576 ;", "return fm1_toUnsigned(((TABLESIZE*f)/REAL_FS)*1048576);", 1)],
    # controller 0 (bank select) would write behind the array
    "Core/Src/Soundengine/MIDI/MidiParser.c": [(r"midiParser_originalCcValues\[paramNr\+1\] = value\.itg;", "midiParser_originalCcValues[msg.data1] = value.itg;", 1)],
    # the STM32's fast memories
    "Core/Inc/Soundengine/config.h": [(*SECTIONS[0], 3)],
    "Core/Inc/main.h": [(*SECTIONS[0], 2)],
}


# buffers of a variable size: their size is never more than a block, 64 (the stack check needs to know)
for name, times in (("Snare", 2), ("HiHat", 1), ("CymbalVoice", 2), ("DrumVoice", 1), ("ModalVoice", 5), ("ModalResonator", 2),
                    ("FX/Compressor", 2), ("FX/Ringmod", 1)):
    CHANGES[f"Core/Src/Soundengine/DSPAudio/{name}.c"] = [
        (r"(?m)^(\t+(?:float|int16_t) \w+\[)size(\])(,mod2\[)?(?:size)?(\])?;",
         lambda m: m[1] + "64" + m[2] + (m[3] + "64" + m[4] if m[3] else "") + ";", times)]


def changed(name, text):
    for pattern, new, times in CHANGES.pop(name, []):
        text, n = re.subn(pattern, new, text)
        if n != times:
            sys.exit(f"prepare: {name}: {pattern!r} found {n} times, not {times}")
    return text


def put(to, text):
    if not to.exists() or to.read_text(encoding="latin-1") != text:    # (unchanged files keep their time)
        to.parent.mkdir(parents=True, exist_ok=True)
        to.write_text(text, encoding="latin-1", newline="")


files = {}
for d in ("Core/Inc", "Core/Src", "Middlewares/Third_Party/FatFs/src", "FATFS/App", "FATFS/Target"):
    for f in sorted((LXR / d).rglob("*.[ch]")):
        name = str(f.relative_to(LXR))
        if f.suffix == ".h" or name.endswith("/menu/menu.c") or not SKIP.search("/" + name) and "/Target/" not in name:
            with open(f, encoding="latin-1", newline="") as h:
                files["lxr/" + name] = changed(name, h.read())
if CHANGES:
    sys.exit(f"prepare: not in the LXR: {', '.join(CHANGES)}")
MENU = "lxr/Core/Src/menu/menu.c"                 # a unit like the others for the build: only fm1_menu.c gets its text
files[MENU] = "#ifdef FM1_INCLUDES_MENU\n" + files[MENU] + "\n#endif\n"
for f in sorted((ROOT / "src").glob("*.[ch]")):
    files["src/" + f.name] = f.read_text()
for name, text in files.items():
    put(OUT / name, text)
for f in OUT.rglob("*.[ch]"):
    if str(f.relative_to(OUT)) not in files:
        f.unlink()
units = [n for n in files if n.endswith(".c")]
print(f"prepare: {len(units)} units in {OUT.relative_to(ROOT)}")
