#!/bin/sh
# Builds the browser version: build/olxr2-boris-fm1.html, one file that opens with a double click.
# Needs clang and wasm-ld 18, wasi-libc and libclang-rt-18-dev-wasm32 (Ubuntu packages), node.
set -e
cd "$(dirname "$0")/.."
L=lxr
OUT=build/obj
WASI=${WASI:-/usr/lib/wasm32-wasi}
RT=${RT:-/usr/lib/llvm-18/lib/clang/18/lib/wasi/libclang_rt.builtins-wasm32.a}
CLANG=${CLANG:-clang}
WASM_LD=${WASM_LD:-$(command -v wasm-ld-18 || command -v wasm-ld)}
mkdir -p $OUT

INC="-Isrc -I$L/Core/Inc -I$L/Drivers/CMSIS/Include -I$L/Drivers/CMSIS/Device/ST/STM32F7xx/Include
	-I$L/Drivers/STM32F7xx_HAL_Driver/Inc -I$L/Middlewares/JS/STM32_USB_Device_Library/Core/Inc
	-I$L/Middlewares/JS/STM32_USB_Device_Library/Class/CDC/Inc -I$L/USB_DEVICE_MIDI/Target -I$L/USB_DEVICE_MIDI/App
	-I$L/FATFS/App -I$L/FATFS/Target -I$L/Middlewares/Third_Party/FatFs/src -I$L/Middlewares/Third_Party/TinyUSB/src"
# -fno-common: clang 18 crashes without it. half arguments: the LXR passes __fp16 by value
FLAGS="--target=wasm32-wasi -O2 -DSTM32F765xx -DUSE_HAL_DRIVER -DMOVE_DETENT=1 -DFIRMWARE_NAME=\"OLXR2+boris\" -fno-strict-aliasing
	-ffp-contract=off -fno-common -Xclang -fnative-half-arguments-and-returns -include web/shim.h"

# the LXR's sources without its drivers; menu.c comes in through src/fm1_menu.c
find $L/Core/Src $L/Middlewares/Third_Party/FatFs/src $L/FATFS/App -name '*.c' | grep -vE \
	'/(main|crash|delay|syscall|syscalls|sysmem|lcd|DIO|encoder|menu|AudioCodecManager|cs4344_cs5343|flash_if|stm32f7xx_it|stm32f7xx_hal_msp|system_stm32f7xx)\.c$|/USB/' > $OUT/lxr.txt
printf '%s\n' src/*.c web/platform.c > $OUT/own.txt

compile() {	# list, warnings
	xargs -P"$(nproc)" -I{} sh -c '
		o='"$OUT"'/$(echo "{}" | tr / _).o
		if [ ! -e "$o" ] || [ -n "$(find lxr/Core src web -newer "$o" -name "*.[ch]" | head -1)" ]; then
			'"$CLANG $(echo $FLAGS | sed 's/"/\\"/g') $2 $(echo $INC)"' -c "{}" -o "$o" || exit 255
		fi' < "$1"
}
compile $OUT/lxr.txt -w
compile $OUT/own.txt "-Wall -Wextra -Wno-unused-parameter -Wno-incompatible-library-redeclaration -Wno-int-to-pointer-cast -Wno-deprecated-non-prototype"

OBJ=$(cat $OUT/lxr.txt $OUT/own.txt | tr / _ | sed "s|^|$OUT/|;s|$|.o|")
$WASM_LD --no-entry --gc-sections --strip-debug -z stack-size=262144 --export=__wasm_call_ctors $OBJ -L$WASI -lc -lm "$RT" --fatal-warnings -o build/fm1.wasm
node web/pack.js
