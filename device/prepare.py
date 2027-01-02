#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copies the LXR's sources (submodule lxr/) to device/build/port and changes there what doesn't fit the FM-1. Every
change must hit exactly as often as it says: an LXR that has moved on stops the build instead of building something else."""
import re
import shutil
import struct
import sys
import wave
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
    # and two settings in the config menu, 1 to 16: brightness of display and buttons
    "Core/Inc/Parameters.h": [(r"#define NUM_KIT_SLOTS 64", "#define NUM_KIT_SLOTS 32", 1),
                              (r"(?m)^(\tPAR_MENU_WRAP,.*)$", r"\1\n\tPAR_FM1_DISPLAY,\n\tPAR_FM1_BUTTONS,", 1)],
    "Core/Inc/menu/menu.h": [(r"#define CARD_SUB_PAGE 4", "#define CARD_SUB_PAGE 3", 1),
                             (r"#define LOAD_WAVES_SUB_PAGE 3", "#define LOAD_WAVES_SUB_PAGE 7", 1),
                             (r"(?m)^(\t(TEXT|SHORT|LONG)_MENU_WRAP,.*)$", r"\1\n\t\2_FM1_DISPLAY,\n\t\2_FM1_BUTTONS,", 3)],
    "Core/Inc/menu/MenuText.h": [(r'(?m)^(\t\{"wrp"\},.*)$', r'\1\n\t{"dis"},\n\t{"led"},', 1),
                                 (r'(?m)^(\t\{"Menu wrap"\},.*)$', r'\1\n\t{"Display"},\n\t{"Buttons"},', 1),
                                 (r'"USB3\+4 to Reverb"', '"USB to Reverb"', 1)],
    # the whole LXR runs in the audio interrupt, whose stack is small: its big buffers go to the RAM. Nothing here runs twice at once
    "Core/Src/Soundengine/DSPAudio/mixer.c": [
        (r"(?m)^(\t+)(int(?:16|32)_t \w+\[OUTPUT_DMA_SIZE(?:\*2)?\];)", r"\1static \2", 6),
        # to the computer: the voices on 1 to 6, the main output on 7 and 8, as the platform wants them (24 bits). From it: one
        # pair of channels, for u12 and the reverb
        (r"(mixer_sendVoice\()int16_t(\* usbOut,)", r"\1int32_t\2", 1),
        (r"usbOut\[USB_AUDIO_TO_HOST\*i \+ v\] = (isMidi [^;]*);", r"usbOut[8*i + v] = (\1) * 256;", 1),
        (r"mixer_sendMain\(const", "mixer_sendMain(int32_t* const usbOut, const", 1),
        (r"\tint16_t\* const usbOut = usbAudio_beginSend\(OUTPUT_DMA_SIZE\);\r?\n\tif\(!usbOut\) return;", "", 1),
        (r"usbOut\[2\*i\]   = ([^;]*);", r"usbOut[8*i+6] = \1 * 256;", 1),
        (r"usbOut\[2\*i\+1\] = ([^;]*);", r"usbOut[8*i+7] = \1 * 256;", 1),
        (r"int16_t\* const usbOut = usbStereo \? NULL : ", "int32_t* const usbOut = ", 1),
        (r"if\(usbStereo\) mixer_sendMain\(", "if(usbOut) mixer_sendMain(usbOut, ", 1),
        # the voices on both cores, and what the effects cost: voices.h
        (r"(?m)^(IN_ITCM_RAM void mixer_calcNextSampleBlock\()", '#include "voices.h"\n' + r"\1", 1),
        (r"(?m)^(\t//calc the voices, decimate them and add them)", r"\tconst uint32_t ready = voices_calc();\n\1", 1),
        (r"\t\t\t\tmixer_calcVoiceSyncBlock\(&voiceSlots\[v\], sampleData\);\r?\n\t\t\tperfFx_shorten",
         "\t\t\t\tmemcpy(sampleData, voices_data[v], sizeof(sampleData));\n\t\t\tif(!(ready >> v & 1)) perfFx_shorten", 1),
        (r"(\t\t)(mixer_decimateBlock\(v,sampleData\);)", r"\1if(!(ready >> v & 1)) \2", 1),
        (r"(?m)^(\t)if\(usbOut\) usbAudio_endSend\(OUTPUT_DMA_SIZE\);", r"\1const uint32_t effectsStart = app_ticks24();", 1),
        (r"(?m)^(\t//bring the sums back into the 16-bit range)", r"\tfm1_loadAdd(FM1_LOAD_EFFECTS, app_ticks24() - effectsStart);\n\1", 1)],
    "Core/Src/Soundengine/FxBus.c": [(r"(?m)^(\t+)(int32_t \w+\[OUTPUT_DMA_SIZE\*2\];)", r"\1static \2", 2),
        (r"(?m)^(\tif\(!dub \|\| kitFades\)\r?\n\tswitch\(fxBus\.fxType\))", r"\tconst uint32_t effectStart = app_ticks24();\n\1", 1),
        (r"(?m)^(\tif\(kitFades\)\r?\n\t\tFxBus_addFaded)", r"\tif(fxBus.fxType) fm1_loadAdd(FM1_LOAD_FX_1 - 1 + fxBus.fxType, app_ticks24() - effectStart);\n\1", 1),
        (r"(tailReverb_process\(fxOut, reverbSends, dest, channels\));", r"FM1_TIMED(FM1_LOAD_REVERB, \1);", 1)],
    "Core/Src/Soundengine/DSPAudio/FX/TailReverb.c": [
        (r"(?m)^(\t+)(int32_t in\[OUTPUT_DMA_SIZE\*2\];)", r"\1static \2", 1),
        (r"(?m)^(\t+)(float inL\[RVB_FRAMES\], inR\[RVB_FRAMES\];)", r"\1static \2", 1),
        (r"(?m)^(\t+)(float d\[NUM_LINES\]\[RVB_FRAMES\];)", r"\1static \2", 1)],
    "Core/Src/Soundengine/DSPAudio/ShardVoice.c": [
        (r"(?m)^(\t+)(float|int16_t) (\w+)\[SHARD_BLOCK_SIZE\];",
         r"\1static \2 \3Of[2][SHARD_BLOCK_SIZE]; \2* const \3 = \3Of[app_core()];", 3)],
    # no wavetables from a card: one of its two questions in the config menu
    # USB audio: usb is always on (it costs nothing until a computer listens or plays), and there is no second pair of channels
    "Core/Inc/menu/menuPages.h": [
        (r"\bTEXT_USB_AUDIO,\s*TEXT_USB_12,\s*TEXT_USB_34,", "TEXT_USB_12, TEXT_EMPTY, TEXT_EMPTY,", 1),
        (r"\bPAR_USB_AUDIO,\s*PAR_USB_12,\s*PAR_USB_34\b", "PAR_USB_12, PAR_NONE, PAR_NONE", 1),
                                  # (its place goes to the next one)
                                  (r"\bTEXT_LOAD_WAVES,", "TEXT_CARD,", 1),
                                  (r"\bTEXT_CARD,(?=TEXT_EMPTY,TEXT_EMPTY,TEXT_EMPTY,TEXT_EMPTY,TEXT_EMPTY,TEXT_EMPTY,TEXT_EMPTY,\r?\n\t\t\tPAR_NONE,PAR_NONE,PAR_NONE,PAR_NONE,PAR_NONE,PAR_NONE,PAR_NONE,PAR_NONE\r?\n\t\t\},\{\r?\n)", "TEXT_EMPTY,", 1),
                                  (r"\bTEXT_MENU_WRAP,TEXT_EMPTY,TEXT_EMPTY,", "TEXT_MENU_WRAP,TEXT_FM1_DISPLAY,TEXT_FM1_BUTTONS,", 1),
                                  (r"\bPAR_MENU_WRAP,PAR_NONE,PAR_NONE,", "PAR_MENU_WRAP,PAR_FM1_DISPLAY,PAR_FM1_BUTTONS,", 1)],
    # SHIFT + PROJECT: the three pages of src/fm1_load.c
    "Core/Src/menu/menu.c": [(r'"SD Card error:"', '"Memory error:"', 3),
                             # the files as a drive of the computer
                             (r'"SD card to USB\?<"', '"Memory to USB? <"', 1),
                             (r'"Card on computer"', '"Memory on USB"', 2),
                             (r'"Card ejected"', '"Ejected"', 1),
                             (r'"Reading card"', '"Reading memory"', 1),
                             (r"(\t\telse\r?\n\t\t\t)menu_loadChangedWaves\(\);", r"\1{ extern void fm1_cardIsBack(void); fm1_cardIsBack(); }", 1),
                             (r'lcd_string\("Disk error!"\);', '{ extern uint32_t flashdisk_used(void); lcd_string(flashdisk_used() >= 98 ? "Memory is full!" : "Write error!"); }', 1),
                             (r"mixer_usbInput\[1\] = value;", "mixer_usbInput[1] = MIXER_USB_INPUT_OFF;", 1),
                             (r"\(menu_cpuMeterShown \+ 1\) % 6", "(menu_cpuMeterShown + 1) % 4", 1),
                             (r"(?m)^(\t\t\{SHORT_MENU_WRAP, CAT_GLOBAL, LONG_MENU_WRAP\},.*)$",
                              r"\1\n\t\t{SHORT_FM1_DISPLAY, CAT_GLOBAL, LONG_FM1_DISPLAY},\n\t\t{SHORT_FM1_BUTTONS, CAT_GLOBAL, LONG_FM1_BUTTONS},", 1),
                             (r"(?m)^(\t\t/\*PAR_MENU_WRAP\*/\tDTYPE_ON_OFF,.*)$", r"\1\n\t\tDTYPE_1B16,\n\t\tDTYPE_1B16,", 1)],
    "Core/Src/buttonHandler.c": [(r"if\(menu_cpuMeterPage\(\) == 1\)\r?\n.*stressFm.*\r?\n\s*cpuMeter_resetPeaks\(\);", "fm1_loadReset();", 1)],
    # a negative number becomes 0 on the STM32, that isn't certain on the FM-1
    "Core/Src/Soundengine/DSPAudio/Oscillator.c": [
        (r"\(uint32_t\)\((modBuffer\[i\]|modOsc->output)\*osc->fmMod\)", r"fm1_toUnsigned(\1*osc->fmMod)", 8),
        (r"return \(\(\(TABLESIZE\*f\)/REAL_FS\)\)\*1048576 ;", "return fm1_toUnsigned(((TABLESIZE*f)/REAL_FS)*1048576);", 1)],
    # the files: in the flash (device/flashdisk.c). What FatFs deletes there makes room again
    "FATFS/Target/ffconf.h": [(r"#define\t_USE_TRIM      0", "#define\t_USE_TRIM      1", 1)],
    # the brightness belongs to the FM-1, not to a project
    "Core/Src/Preset/presetManager.c": [
        (r"(?m)^(\tmemcpy\(&activeParameters\[PAR_BEGINNING_OF_GLOBALS\],data,bytesRead\);)",
         r"\tdata[PAR_FM1_DISPLAY - PAR_BEGINNING_OF_GLOBALS] = activeParameters[PAR_FM1_DISPLAY];\n"
         r"\tdata[PAR_FM1_BUTTONS - PAR_BEGINNING_OF_GLOBALS] = activeParameters[PAR_FM1_BUTTONS];\n\1", 1),
        # a new FM-1 doesn't play the computer's audio: 2 is "off" (usb12Names)
        (r"activeParameters\[PAR_USB_12\] = 0; //output 1", "activeParameters[PAR_USB_12] = 2;", 1),
        # memory for the files from the computer (platform.c)
        (r'(?m)^(static PatternFileData preset_patternBuffer;)',
         r'\1\n_Static_assert(sizeof(preset_patternBuffer) >= 4096, "files_part()");\n'
         r"uint8_t* preset_filesBuffer(void)\t{ return (uint8_t*)&preset_patternBuffer; }", 1)],
    # controller 0 (bank select) would write behind the array
    "Core/Src/Soundengine/MIDI/MidiParser.c": [(r"midiParser_originalCcValues\[paramNr\+1\] = value\.itg;", "midiParser_originalCcValues[msg.data1] = value.itg;", 1)],
    # USB: 8 channels to the computer in 24 bits, and no return of the computer's effects
    "Core/Inc/Soundengine/USB/usb_audio.h": [(r"int16_t\* usbAudio_beginSend", "int32_t* usbAudio_beginSend", 1)],
    # no streaming from a card: its buffer only holds a block for the computer (platform.c)
    "Core/Inc/Soundengine/SampleStream.h": [(r"#define SAMPLE_RING_SECTORS\t\t16", "#define SAMPLE_RING_SECTORS\t\t4", 1)],
    # parameters without a place in memory: reading address 0 is harmless only on the STM32
    "Core/Src/Soundengine/DSPAudio/modulationNode.c": [(r"if\(vm->destination == idx\) \{", "if(vm->destination == idx && parameterArray[idx].ptr) {", 1)],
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

def waves():
    """waves/*.WAV as the LXR's loader (SampleMemory.c) would write them into its flash"""
    names = sorted((ROOT / "waves").glob("*.WAV"))
    entries, data = b"", b""
    for f in names:
        with wave.open(str(f)) as w:
            if (w.getnchannels(), w.getsampwidth()) != (1, 2) or w.getnframes() % 2048:
                sys.exit(f"prepare: {f.name}: not a wavetable of 16 bit, mono, 2048 samples a cycle")
            x = struct.unpack(f"<{w.getnframes()}h", w.readframes(w.getnframes()))
        small = [int(sum(x[i:i + 4]) / 4) for i in range(0, len(x), 4)]          # 512 a cycle, rounded like in C
        entries += f.stem[:8].encode().ljust(8, b"\0") + struct.pack("<4I", len(data) // 2, len(small), 512, 0)
        data += struct.pack(f"<{len(small)}h", *small)
    image = struct.pack("<5I", 0x33425457, len(names), len(names), len(data) // 2, 0) + entries.ljust(5 * 24, b"\xff") + data
    words = struct.unpack(f"<{len(image) // 4}I", image)
    lines = [", ".join(f"0x{w:08x}u" for w in words[i:i + 12]) for i in range(0, len(words), 12)]
    return "#include <stdint.h>\nconst uint32_t fm1_waveFlash[] = {\n" + ",\n".join(lines) + "\n};\n"


files["src/fm1_waves.c"] = waves()
files["src/fm1_version.h"] = f'#define FM1_VERSION "{(ROOT / "VERSION").read_text().strip()}"\n'
if '"WTB3"' not in files["lxr/Core/Src/Soundengine/SampleMemory.c"]:
    sys.exit("prepare: SampleMemory.c has another format, see waves()")
for name, text in files.items():
    put(OUT / name, text)
for f in OUT.rglob("*.[ch]"):
    if str(f.relative_to(OUT)) not in files:
        f.unlink()

units = [n for n in files if n.endswith(".c")]
print(f"prepare: {len(units)} units in {OUT.relative_to(ROOT)}")
