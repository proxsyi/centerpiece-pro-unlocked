#!/bin/sh
# usage: try.sh <zephyr-relative .c> [out.o]  -- compile one Zephyr kernel unit against the stub config
R=/Users/cashm/.hermes/cache/scratch/cpro-sigmatch2; Z=$R/refs/zephyr; T=$R/report/tools_v2
arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -O2 -w -c -ffreestanding -ffunction-sections -fno-common -imacros $T/zgen/autoconf.h \
 -I$T/zgen -I$R/report/tools_v1/shim -I$Z/include -I$Z/kernel/include -I$Z/arch/arm/include -I$Z/soc/nxp/lpc -isystem $Z/lib/libc/minimal/include -DKERNEL -D__ZEPHYR__=1 \
 $Z/$1 -o ${2:-/tmp/z.o} 2>&1 | grep -E 'error' | head -${N:-8}
