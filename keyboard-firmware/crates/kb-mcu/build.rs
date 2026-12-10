//! Copies `memory.x` into the linker's search path, following the
//! standard `cortex-m-rt` build-script pattern. Nothing device-specific
//! happens at build time; see `memory.x` for why its contents are a
//! placeholder, not a confirmed memory map.
use std::env;
use std::fs::File;
use std::io::Write;
use std::path::PathBuf;

fn main() {
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    File::create(out.join("memory.x"))
        .unwrap()
        .write_all(include_bytes!("memory.x"))
        .unwrap();
    println!("cargo:rustc-link-search={}", out.display());
    println!("cargo:rerun-if-changed=memory.x");
}
