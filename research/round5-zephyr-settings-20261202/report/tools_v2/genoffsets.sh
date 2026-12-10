#!/bin/sh
# Build zgen/zephyr/offsets.h from the absolute symbols emitted by Zephyr's own arch offsets.c (same data gen_offset_header.py extracts; pyelftools is not available).
R=/Users/cashm/.hermes/cache/scratch/cpro-sigmatch2; Z=$R/refs/zephyr; T=$R/report/tools_v2
echo '#ifndef ZOFF_STUB
#define ZOFF_STUB
#endif' > $T/zgen/zephyr/offsets.h
arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -O0 -w -c -ffreestanding -imacros $T/zgen/autoconf.h -I$T/zgen -I$R/report/tools_v1/shim -I$Z/include -I$Z/kernel/include -I$Z/arch/arm/include -isystem $Z/lib/libc/minimal/include -DKERNEL -D__ZEPHYR__=1 -I$Z/arch/arm/core/offsets -I$Z/arch/common/include $Z/arch/arm/core/offsets/offsets.c -o /tmp/offsets.o || exit 1
{ echo '#ifndef __GEN_OFFSETS_H__'; echo '#define __GEN_OFFSETS_H__'
  arm-none-eabi-nm -g /tmp/offsets.o | awk '$2=="A" && ($3 ~ /_OFFSET$/ || $3 ~ /_SIZEOF$/) {printf "#define %s 0x%s\n",$3,$1}'
  echo '#endif'; } > $T/zgen/zephyr/offsets.h
