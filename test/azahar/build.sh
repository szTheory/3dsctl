#!/bin/sh
set -eu
export PATH="$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH"
for name in probe fixture; do
    arm-none-eabi-gcc -Wall -Werror -O2 -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft \
        -D__3DS__ -I"$DEVKITPRO/libctru/include" -L"$DEVKITPRO/libctru/lib" \
        -specs=3dsx.specs "$name.c" -lctru -lm -o "$name.elf"
done
3dsxtool probe.elf probe.3dsx
arm-none-eabi-gcc -Wall -Werror -O2 -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft \
    -D__3DS__ -I"$DEVKITPRO/libctru/include" -L"$DEVKITPRO/libctru/lib" \
    -I"$DEVKITPRO/portlibs/3ds/include" -L"$DEVKITPRO/portlibs/3ds/lib" \
    -specs=3dsx.specs app/core.c app/device.c -lmbedcrypto -lctru -lm -o receiver.elf
3dsxtool receiver.elf receiver.3dsx
