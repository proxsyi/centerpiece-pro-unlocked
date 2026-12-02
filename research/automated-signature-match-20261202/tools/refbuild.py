"""Compile reference-library sources for Cortex-M33 Thumb and dump per-function disassembly."""
import os, subprocess, sys, json, hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
REFS = os.path.join(ROOT, "refs")
WORK = os.path.join(ROOT, "report", "work")
SHIM = os.path.join(HERE, "shim")
OPTS = {"O1": ["-O1"], "O2": ["-O2"], "Os": ["-Os"], "O2ni": ["-O2", "-fno-inline-small-functions"]}
BASE = ["arm-none-eabi-gcc", "-mcpu=cortex-m33", "-mthumb", "-ffunction-sections", "-fdata-sections",
        "-fno-common", "-ffreestanding", "-w", "-c"]

M = os.path.join(REFS, "mcux-sdk")
MINC = [SHIM] + [os.path.join(M, p) for p in (
    "devices/LPC55S69", "devices/LPC55S69/drivers", "drivers/common", "drivers/flexcomm",
    "drivers/flexcomm/usart", "drivers/flexcomm/spi", "drivers/flexcomm/i2c", "drivers/sctimer",
    "drivers/lpc_gpio", "drivers/lpadc", "drivers/flashiap", "drivers/syscon", "drivers/lpc_iocon")]
MDEF = ["-DCPU_LPC55S69JBD100_cm33_core0", "-DNDEBUG", "-DFSL_FEATURE_SYSCON_IAP_ENTRY_LOCATION=0x1300204"]
FR = os.path.join(REFS, "freertos-kernel")
FRINC = [SHIM, os.path.join(FR, "include"), os.path.join(FR, "portable/GCC/ARM_CM33_NTZ/non_secure")]
LFS = os.path.join(REFS, "littlefs")
LFSDEF = ["-DLFS_NO_ASSERT", "-DLFS_NO_DEBUG", "-DLFS_NO_WARN", "-DLFS_NO_ERROR"]


def mcux(lib, *rels):
    return [dict(lib=lib, src=os.path.join(M, r), inc=MINC, defs=MDEF) for r in rels]


UNITS = (
    [dict(lib="littlefs", src=os.path.join(LFS, f), inc=[LFS], defs=LFSDEF) for f in ("lfs.c", "lfs_util.c")]
    + mcux("mcux-sdk", "devices/LPC55S69/drivers/fsl_clock.c", "devices/LPC55S69/drivers/fsl_power.c",
           "devices/LPC55S69/drivers/fsl_reset.c", "devices/LPC55S69/system_LPC55S69_cm33_core0.c",
           "drivers/common/fsl_common.c", "drivers/common/fsl_common_arm.c",
           "drivers/flexcomm/fsl_flexcomm.c", "drivers/flexcomm/usart/fsl_usart.c",
           "drivers/flexcomm/spi/fsl_spi.c", "drivers/flexcomm/i2c/fsl_i2c.c",
           "drivers/lpc_gpio/fsl_gpio.c", "drivers/sctimer/fsl_sctimer.c", "drivers/lpadc/fsl_lpadc.c",
           "drivers/flashiap/fsl_flashiap.c")
    + [dict(lib="freertos-kernel", src=os.path.join(FR, f), inc=FRINC, defs=[])
       for f in ("tasks.c", "queue.c", "list.c", "timers.c", "event_groups.c", "stream_buffer.c",
                 "portable/GCC/ARM_CM33_NTZ/non_secure/port.c", "portable/GCC/ARM_CM33_NTZ/non_secure/portasm.c")]
)


def compile_unit(u, optname, outdir, log):
    name = os.path.basename(u["src"])[:-2]
    obj = os.path.join(outdir, f"{u['lib']}__{name}__{optname}.o")
    cmd = BASE + OPTS[optname] + u["defs"] + [f"-I{i}" for i in u["inc"]] + [f"-isystem{SHIM}"] + [u["src"], "-o", obj]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        log.append(dict(unit=u["src"].replace(ROOT + "/", ""), opt=optname, ok=False, err=r.stderr[-600:]))
        return None
    log.append(dict(unit=u["src"].replace(ROOT + "/", ""), opt=optname, ok=True))
    return obj


def build_all(optnames=None):
    outdir = os.path.join(WORK, "objs")
    os.makedirs(outdir, exist_ok=True)
    log, objs = [], []
    for u in UNITS:
        for o in (optnames or OPTS):
            obj = compile_unit(u, o, outdir, log)
            if obj:
                objs.append((u["lib"], os.path.basename(u["src"]), o, obj))
    json.dump(log, open(os.path.join(WORK, "build_log.json"), "w"), indent=1)
    return objs, log


if __name__ == "__main__":
    objs, log = build_all()
    ok = sum(1 for l in log if l["ok"])
    print(f"{ok}/{len(log)} compiles ok")
    for l in log:
        if not l["ok"] and l["opt"] == "O2":
            print("FAIL", l["unit"], l["err"][-300:].replace("\n", " | "))
