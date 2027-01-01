#!/bin/bash
# Instructions per block of 64 frames, counted by valgrind on the PC, for each engine and effect. Not the FM-1's cycles, but the
# relations. After: python3 fm1-base/tools/build.py device (makes device/build/port)
cd "$(dirname "$0")/../.." || exit 1
P=device/build/port/lxr; D=device/build/cost; mkdir -p $D
F="-O2 -g -fno-pic -ffast-math -U__fp16 -D__fp16=float -w -fno-strict-aliasing -fno-common -include device/shim.h -DSTM32F765xx -DUSE_HAL_DRIVER -DCPU_METER=1 -std=gnu11 $COST_FLAGS"
I="-Idevice -Idevice/libc -Idevice/build/port/src -I$P/Core/Inc -Ilxr/Drivers/CMSIS/Include -Ilxr/Drivers/CMSIS/Device/ST/STM32F7xx/Include
-Ilxr/Drivers/STM32F7xx_HAL_Driver/Inc -Ilxr/Middlewares/JS/STM32_USB_Device_Library/Core/Inc -Ilxr/Middlewares/JS/STM32_USB_Device_Library/Class/CDC/Inc
-Ilxr/USB_DEVICE_MIDI/Target -Ilxr/USB_DEVICE_MIDI/App -I$P/FATFS/App -I$P/FATFS/Target -I$P/Middlewares/Third_Party/FatFs/src -Ifm1-base/include"
I=$(echo $I)
SRC="$(find device/build/port -name '*.c') device/libc.c device/platform.c device/flashdisk.c"
for f in $SRC; do o=$D/$(echo "$f" | tr / _).o; [ "$o" -nt "$f" ] || echo "device/test/cc32 $F $I -c $f -o $o"; done | xargs -P8 -I{} sh -c '{}' || exit 1
device/test/cc32 $F $I -c device/test/cost.c -o $D/cost.main.o || exit 1
gcc -m32 $D/*.o -lm -o $D/cost || exit 1
run() { valgrind --tool=callgrind --cache-sim=yes --I1=32768,8,32 --D1=32768,8,32 --LL=8388608,16,64 --toggle-collect="${T:-cost_measured}" --callgrind-out-file=$D/out.$1.$2 $D/cost $1 $2 2>$D/log.$1.$2 && s=sounds || s=silent
	echo "$1 $2 $(grep 'refs:' $D/log.$1.$2 | head -1 | tr -d , | awk '{print int($4/160)}') $(grep 'I1  misses' $D/log.$1.$2 | tr -d , | awk '{print int($4/160)}') $(grep 'D1  misses' $D/log.$1.$2 | tr -d , | awk '{print int($4/160)}') $s"; }
export -f run; export D T
{ for e in 12 0 1 2 3 4 5 6 8 9 10 14 -1; do echo "$e -"; done; for w in fx1 fx2 fx3 fx4 fx5 reverb comp tape eq dj; do echo "12 $w"; echo "10 $w"; done; } | xargs -P6 -L1 bash -c 'run $0 $1'
