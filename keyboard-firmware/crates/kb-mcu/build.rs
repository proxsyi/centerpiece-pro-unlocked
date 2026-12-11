//! Copies `memory.x` into the linker's search path, following the
//! standard `cortex-m-rt` build-script pattern (memory map is now
//! confirmed for the exact part `LPC5526JBD100`; see `memory.x` for
//! sourcing). Also compiles the vendored NXP `fsl_clock.c` driver
//! (see `vendor/README.md` for exact provenance/license) into a
//! static library linked into `kb-mcu` -- the "board-supported C
//! where it makes sense" exception to this project's otherwise
//! all-Rust policy: clock-tree register math, not any part of the
//! keyboard application logic this project independently rebuilds in
//! Rust.
use std::env;
use std::fs::File;
use std::io::Write;
use std::path::{Path, PathBuf};

fn main() {
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    File::create(out.join("memory.x"))
        .unwrap()
        .write_all(include_bytes!("memory.x"))
        .unwrap();
    println!("cargo:rustc-link-search={}", out.display());
    println!("cargo:rerun-if-changed=memory.x");

    compile_vendor_nxp_clock_driver();
}

/// Locate a `gcc` for `arm-none-eabi` that actually bundles newlib
/// headers (`assert.h`/`stdlib.h`/etc. -- NXP's driver sources
/// `#include` these). The Homebrew `arm-none-eabi-gcc` formula this
/// project otherwise uses for linking is compiler-only (no bundled
/// libc headers at all: `arm-none-eabi-gcc -print-search-dirs` shows
/// no `arm-none-eabi/include` with libc headers), so compiling real
/// NXP C against it fails on `#include <assert.h>` before anything
/// device-specific is even reached.
///
/// Checked in order: `CPRO_ARM_GCC_WITH_NEWLIB` env var (explicit
/// override, e.g. for CI), then the fixed path this project's
/// `vendor/README.md` documents installing the xPack ARM GNU Toolchain
/// (which does bundle newlib) to. Panics with an actionable message
/// naming both if neither exists, rather than silently falling back
/// to a compiler that will fail the same way.
fn find_arm_gcc_with_newlib() -> PathBuf {
    if let Some(p) = env::var_os("CPRO_ARM_GCC_WITH_NEWLIB") {
        let p = PathBuf::from(p);
        if p.exists() {
            return p;
        }
    }
    let default = dirs_local_share().join("xpack-arm-none-eabi-gcc/bin/arm-none-eabi-gcc");
    if default.exists() {
        return default;
    }
    panic!(
        "no arm-none-eabi-gcc with bundled newlib found.\n\
         Checked $CPRO_ARM_GCC_WITH_NEWLIB and {default:?}.\n\
         See vendor/README.md's \"Toolchain requirement\" section: \
         download the xPack ARM GNU Toolchain release for this host \
         (https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases) \
         and extract it to ~/.local/share/xpack-arm-none-eabi-gcc, or set \
         CPRO_ARM_GCC_WITH_NEWLIB to point at its arm-none-eabi-gcc binary."
    );
}

fn dirs_local_share() -> PathBuf {
    PathBuf::from(env::var_os("HOME").expect("HOME must be set")).join(".local/share")
}

fn compile_vendor_nxp_clock_driver() {
    let vendor = Path::new(env!("CARGO_MANIFEST_DIR")).join("vendor");
    let cmsis = vendor.join("nxp-lpc5526-sdk/cmsis");
    let drivers = vendor.join("nxp-lpc5526-sdk/drivers");
    let arm_cmsis_core = vendor.join("arm-cmsis-core");
    let clock_c = drivers.join("fsl_clock.c");

    cc::Build::new()
        .compiler(find_arm_gcc_with_newlib())
        .file(&clock_c)
        .include(&cmsis)
        .include(cmsis.join("periph"))
        .include(&drivers)
        .include(&arm_cmsis_core)
        // Matches the device header's own expectation of which exact
        // part this peripheral-access layer is being built for.
        .define("CPU_LPC5526JBD100", None)
        // NDEBUG turns every assert() in this file into a no-op
        // (standard C semantics) rather than needing a working
        // abort()/stderr; this file is only ever called read-only
        // from this project (see src/nxp_clock.rs's doc comment), so
        // there is nothing an assertion failure here would be
        // protecting against that Rust's own type system didn't
        // already guarantee (no parameters are passed at all).
        .define("NDEBUG", None)
        .flag_if_supported("-mthumb")
        .flag_if_supported("-mcpu=cortex-m33")
        .flag_if_supported("-mfloat-abi=hard")
        .flag_if_supported("-mfpu=fpv5-sp-d16")
        .warnings(false) // vendor code; not this project's lint surface
        .compile("nxp_lpc5526_clock");

    println!("cargo:rerun-if-changed={}", clock_c.display());
    for file in ["fsl_clock.h", "fsl_power.h", "fsl_common.h"] {
        println!("cargo:rerun-if-changed={}", drivers.join(file).display());
    }
    println!("cargo:rerun-if-changed={}", cmsis.join("LPC5526.h").display());
}
