"""Round-2 reference units: Zephyr kernel + Cortex-M arch C, ThreadX kernel C, (optionally) CMSIS-RTX.

Same compile matrix as tools_v1 (cortex-m33 thumb, O1/O2/Os/O2ni); Zephyr is built against hand-written stand-ins for the
build-generated headers in tools_v2/zgen (autoconf.h, devicetree, syscalls, kobject enum, cmsis_core.h)."""
import os, sys, subprocess, json, glob

HERE = os.path.dirname(os.path.abspath(__file__))
V1 = os.path.join(os.path.dirname(HERE), "tools_v1")
sys.path.insert(0, V1)
import refbuild as R

ROOT, REFS = R.ROOT, R.REFS
WORK = os.path.join(ROOT, "report", "work2")
ZG = os.path.join(HERE, "zgen")
Z = os.path.join(REFS, "zephyr")
TX = os.path.join(REFS, "threadx")
RX = os.path.join(REFS, "cmsis-rtx")

ZINC = [ZG, R.SHIM, os.path.join(Z, "include"), os.path.join(Z, "kernel/include"), os.path.join(Z, "arch/arm/include")]
ZFLAGS = ["-imacros", os.path.join(ZG, "autoconf.h"), "-isystem", os.path.join(Z, "lib/libc/minimal/include"),
          "-DKERNEL", "-D__ZEPHYR__=1", "-fno-strict-aliasing", "-fno-delete-null-pointer-checks"]
ZKERNEL = ["sched", "queue", "work", "mutex", "sem", "condvar", "events", "msg_q", "mailbox", "pipe", "mem_slab", "timeout",
           "timer", "thread", "stack", "poll", "idle", "system_work_q", "kheap", "mempool", "fatal", "device", "busy_wait"]
ZARCH = ["thread.c", "irq_manage.c", "exc_exit.c", "thread_abort.c", "fault.c", "isr_wrapper.c", "cpu_idle.c", "scb.c",
         "swap_helper.S", "svc.S", "fault_s.S", "irq_init.c", "prep_c.c"]
TXINC = [R.SHIM, os.path.join(TX, "common/inc"), os.path.join(TX, "ports/cortex_m33/gnu/inc")]
TXC = [os.path.basename(p) for p in sorted(glob.glob(os.path.join(TX, "common/src/tx*.c")))]


def units():
    u = []
    for n in ZKERNEL:
        p = os.path.join(Z, "kernel", n + ".c")
        if os.path.exists(p):
            u.append(dict(lib="zephyr", label=f"kernel/{n}.c", src=p, inc=ZINC, defs=[], flags=ZFLAGS))
    ainc = ZINC + [os.path.join(Z, "arch/arm/core/cortex_m")]
    for n in ZARCH:
        p = os.path.join(Z, "arch/arm/core/cortex_m", n)
        if os.path.exists(p):
            u.append(dict(lib="zephyr", label=f"arch_cortex_m/{n}", src=p, inc=ainc, defs=[], flags=ZFLAGS))
    # newer C-implemented switch (CONFIG_USE_SWITCH) as a second configuration
    u.append(dict(lib="zephyr", label="arch_cortex_m/arm-m-switch.c", src=os.path.join(Z, "arch/arm/core/cortex_m/arm-m-switch.c"),
                  inc=ainc, defs=["-DCONFIG_USE_SWITCH=1"], flags=ZFLAGS))
    for n in TXC:
        u.append(dict(lib="threadx", label=f"common/{n}", src=os.path.join(TX, "common/src", n), inc=TXINC, defs=[],
                      flags=["-isystem", R.SHIM]))
    for p_ in sorted(glob.glob(os.path.join(TX, "ports/cortex_m33/gnu/src/*.[Sc]"))):
        u.append(dict(lib="threadx", label="ports/cortex_m33/" + os.path.basename(p_), src=p_, inc=TXINC, defs=[], flags=["-isystem", R.SHIM]))
    # Goal B: mcux-sdk .c files v1 did not compile (header-only/absent drivers cannot be added: see SUMMARY_ROUND2)
    M = R.M
    extra = ["drivers/syscon/fsl_syscon.c", "drivers/flexcomm/i2s/fsl_i2s.c", "drivers/flexcomm/i2s/fsl_i2s_dma.c",
             "drivers/flexcomm/usart/fsl_usart_dma.c", "drivers/flexcomm/spi/fsl_spi_dma.c", "drivers/flexcomm/i2c/fsl_i2c_dma.c",
             "drivers/flexcomm/usart/fsl_usart_freertos.c", "drivers/flexcomm/spi/fsl_spi_freertos.c",
             "drivers/flexcomm/i2c/fsl_i2c_freertos.c", "devices/LPC55S69/utilities/fsl_notifier.c",
             "devices/LPC55S69/utilities/fsl_shell.c"]
    minc = R.MINC + [os.path.join(M, d) for d in ("drivers/flexcomm/i2s", "devices/LPC55S69/utilities")] + R.FRINC[1:]
    for e in extra:
        u.append(dict(lib="mcux-sdk", label=e, src=os.path.join(M, e), inc=minc, defs=R.MDEF, flags=["-isystem", R.SHIM]))
    try:
        import rtxunits
        u += rtxunits.units()
    except ImportError:
        pass
    return u


def compile_unit(u, optname, outdir, log):
    stem = u["label"].replace("/", "__")[:-2]  # strips .c/.S
    obj = os.path.join(outdir, f"{u['lib']}__{stem}__{optname}.o")
    asm = ["-D_ASMLANGUAGE"] if u["src"].endswith(".S") else []
    cmd = R.BASE + R.OPTS[optname] + u["defs"] + asm + u["flags"] + [f"-I{i}" for i in u["inc"]] + [u["src"], "-o", obj]
    r = subprocess.run(cmd, capture_output=True, text=True)
    ok = r.returncode == 0
    log.append(dict(unit=u["label"], lib=u["lib"], opt=optname, ok=ok, err="" if ok else r.stderr[-500:]))
    return obj if ok else None


def build_all():
    outdir = os.path.join(WORK, "objs")
    os.makedirs(outdir, exist_ok=True)
    log, objs = [], []
    for u in units():
        for o in R.OPTS:
            obj = compile_unit(u, o, outdir, log)
            if obj:
                objs.append((u["lib"], u["label"], o, obj))
    json.dump(log, open(os.path.join(WORK, "build_log.json"), "w"), indent=1)
    return objs, log


if __name__ == "__main__":
    objs, log = build_all()
    print(sum(l["ok"] for l in log), "/", len(log), "compiles ok")
    seen = set()
    for l in log:
        if not l["ok"] and l["unit"] not in seen:
            seen.add(l["unit"])
            print("FAIL", l["lib"], l["unit"], l["err"][-200:].replace("\n", " | "))
