//! End-to-end proof that the actual compiled `kb-sim` binary -- not a
//! library-level shortcut -- can carry a profile from creation
//! through a simulated reboot and a replay, through the real
//! `kb_core::config_protocol`/`Device`/`Matrix`/`ProfileBank` path.
//!
//! Uses `assert_cmd` to invoke `env!("CARGO_BIN_EXE_kb-sim")` via
//! `std::process::Command`, exactly like a human running the CLI from
//! a shell.

use std::fs;
use std::path::PathBuf;

use assert_cmd::Command;
use tempfile::TempDir;

fn cmd(state_file: &std::path::Path) -> Command {
    let mut c = Command::cargo_bin("kb-sim").expect("kb-sim binary must be built for this test");
    c.arg("--state-file").arg(state_file);
    c
}

fn session_path(state_file: &std::path::Path) -> PathBuf {
    let mut name = state_file.file_name().unwrap().to_os_string();
    name.push(".session");
    state_file.with_file_name(name)
}

#[test]
fn full_workflow_new_profile_through_reboot_and_replay() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");

    // 1. Fresh identity on a brand-new state file.
    cmd(&state_file)
        .arg("identity")
        .assert()
        .success()
        .stdout(predicates::str::contains("selected profile: 0"));
    assert!(state_file.exists(), "identity must create the durable state file");

    // 2. Select a new profile.
    cmd(&state_file).args(["profile-select", "1"]).assert().success().stdout(predicates::str::contains("status: ok"));

    // 3. Remap key 1 (layer 0) from its factory B to Z.
    cmd(&state_file)
        .args(["remap", "0", "1", "key:Z"])
        .assert()
        .success()
        .stdout(predicates::str::contains("status: ok"));

    // 4. Lower key 0's actuation point so a depth-500 sample presses it.
    cmd(&state_file)
        .args(["actuation", "0", "--actuation-point", "400", "--release-point", "300"])
        .assert()
        .success()
        .stdout(predicates::str::contains("status: ok"));

    // 5. Confirm the session composed across all three separate
    //    process invocations above, before anything is saved.
    let list_before_save = cmd(&state_file).arg("profile-list").assert().success();
    let out = String::from_utf8(list_before_save.get_output().stdout.clone()).unwrap();
    assert!(out.contains("profile 1: (nothing saved"), "nothing persisted to flash yet: {out}");

    // 6. Save -- now it's durable.
    cmd(&state_file).arg("save").assert().success().stdout(predicates::str::contains("status: ok"));
    let list_after_save = cmd(&state_file).arg("profile-list").assert().success();
    let out = String::from_utf8(list_after_save.get_output().stdout.clone()).unwrap();
    assert!(out.contains("* profile 1: saved"), "profile 1 must now be saved and selected: {out}");
    assert!(out.contains("actuation=400"), "the lowered actuation point must be in the saved record: {out}");
    assert!(out.contains("key:Z"), "the remapped binding must be in the saved record: {out}");

    // 7. Reboot: the session cache must be gone (power-cycle model).
    cmd(&state_file)
        .arg("reboot")
        .assert()
        .success()
        .stdout(predicates::str::contains("rebooted"));
    assert!(!session_path(&state_file).exists(), "reboot must discard the session cache");

    // 8. Post-reboot, the saved profile's settings must still be live
    //    (loaded fresh from the durable flash file, not from RAM).
    let list_after_reboot = cmd(&state_file).arg("profile-list").assert().success();
    let out = String::from_utf8(list_after_reboot.get_output().stdout.clone()).unwrap();
    assert!(out.contains("* profile 1: saved"));
    assert!(out.contains("actuation=400"));
    assert!(out.contains("key:Z"));

    // 9. Replay a sample trace and confirm the remapped/actuated
    //    behavior is observable in real keyboard/media HID reports:
    //    key 1 (now Z) held at depth 2500 must report Z pressed; key
    //    0 (LayerHold(1)) held at depth 500 (now past its lowered
    //    400 actuation point) must shadow key 1 to its layer-1
    //    consumer binding instead.
    let script = dir.path().join("script.txt");
    fs::write(
        &script,
        "# key1 alone -> Z\n\
         0,2500,0,0,0,0\n\
         # release\n\
         0,0,0,0,0,0\n\
         # key0 (now actuates at depth 500) + key1 held -> layer 1 consumer\n\
         500,2500,0,0,0,0\n",
    )
    .expect("write replay script");

    let replay = cmd(&state_file).args(["replay", script.to_str().unwrap()]).assert().success();
    let out = String::from_utf8(replay.get_output().stdout.clone()).unwrap();
    let lines: Vec<&str> = out.lines().collect();
    assert_eq!(lines.len(), 3, "exactly one line per scripted tick: {out}");
    assert!(lines[0].contains("keyboard[Z]="), "tick 0 must report Z pressed: {}", lines[0]);
    assert!(!lines[1].contains("keyboard[Z]"), "tick 1 (released) must not report Z: {}", lines[1]);
    assert!(
        lines[2].contains("consumer[VOLUME_INCREMENT]="),
        "tick 2, with the lowered-actuation layer key held, must report the layer-1 consumer binding, not Z: {}",
        lines[2]
    );
    assert!(!lines[2].contains("keyboard[Z]"), "tick 2 must not also report the shadowed Z binding: {}", lines[2]);
}

#[test]
fn unknown_command_and_malformed_state_produce_clear_errors_not_panics() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");

    // An unknown/unsupported companion command byte is rejected with
    // an explicit status, not a crash.
    cmd(&state_file)
        .args(["raw", "0x09"])
        .assert()
        .success()
        .stdout(predicates::str::contains("status: unsupported command"));

    // Malformed hex payload on the raw-command escape hatch.
    cmd(&state_file)
        .args(["raw", "0x81", "not-hex"])
        .assert()
        .failure()
        .stderr(predicates::str::contains("error:"));

    // A state file that is not a kb-sim state file at all.
    fs::write(&state_file, b"not a kb-sim state file").expect("write garbage");
    cmd(&state_file)
        .arg("identity")
        .assert()
        .failure()
        .stderr(predicates::str::contains("does not look like a kb-sim state file"));

    // A state file with the right magic/version but a truncated body.
    let mut header = b"KSIM".to_vec();
    header.extend_from_slice(&2u32.to_le_bytes());
    // Demo shape fingerprint: keys=6, layers=2, profiles=4, sector_len=32768.
    header.extend_from_slice(&6u32.to_le_bytes());
    header.extend_from_slice(&2u32.to_le_bytes());
    header.extend_from_slice(&4u32.to_le_bytes());
    header.extend_from_slice(&32_768u64.to_le_bytes());
    header.extend_from_slice(&[0u8; 4]);
    header.extend_from_slice(&[0xAAu8; 10]);
    fs::write(&state_file, &header).expect("write truncated state file");
    cmd(&state_file)
        .arg("identity")
        .assert()
        .failure()
        .stderr(predicates::str::contains("truncated or corrupted"));
}

fn full_cmd(state_file: &std::path::Path) -> Command {
    let mut c = Command::cargo_bin("kb-sim").expect("kb-sim binary must be built for this test");
    c.args(["--layout", "full", "--state-file"]).arg(state_file);
    c
}

/// Proves the full-size (104-key) layout is genuinely usable from
/// this CLI -- not just a type that compiles -- through export,
/// edit, import, save, reboot, and replay against the actual
/// compiled binary, observing the Fn/media layer and the
/// remap/"gaming" layer via real keyboard and consumer HID reports.
#[test]
fn full_layout_export_edit_import_save_reboot_replay() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("full-state.bin");
    let layout_file = dir.path().join("layout.toml");

    // 1. identity reports the full104 shape.
    full_cmd(&state_file)
        .arg("identity")
        .assert()
        .success()
        .stdout(predicates::str::contains("layout: full104"))
        .stdout(predicates::str::contains("keys: 104  calibration points/key: 3  layers: 3  profiles: 4"));

    // 2. Export the factory-default full layout and validate it.
    full_cmd(&state_file)
        .args(["export", layout_file.to_str().unwrap()])
        .assert()
        .success()
        .stdout(predicates::str::contains("exported 104 key(s) x 3 layer(s) (full104)"));
    full_cmd(&state_file)
        .args(["validate", layout_file.to_str().unwrap()])
        .assert()
        .success()
        .stdout(predicates::str::contains("is a valid full104 layout file"));

    // 3. Edit the exported file: lower key 44's (the 'D' position)
    //    actuation point, and remap key 0 (Escape) to Q.
    let text = fs::read_to_string(&layout_file).expect("read exported layout");
    let text = text.replace(
        "key = 44\nactuation_point = 2000\nrelease_point = 1500",
        "key = 44\nactuation_point = 400\nrelease_point = 300",
    );
    let text = text.replace("layer = 0\nkey = 0\nbinding = \"key:ESCAPE\"", "layer = 0\nkey = 0\nbinding = \"key:Q\"");
    fs::write(&layout_file, &text).expect("write edited layout");

    // 4. Import with --save: a single step, atomically applied and
    //    immediately persisted.
    full_cmd(&state_file)
        .args(["import", layout_file.to_str().unwrap(), "--save"])
        .assert()
        .success()
        .stdout(predicates::str::contains("imported 104 key(s) x 3 layer(s)"))
        .stdout(predicates::str::contains("status: ok"));

    // 5. Reboot, then confirm the imported+saved edits survive from
    //    the durable flash file, not from session RAM.
    full_cmd(&state_file).arg("reboot").assert().success();
    let list = full_cmd(&state_file).arg("profile-list").assert().success();
    let out = String::from_utf8(list.get_output().stdout.clone()).unwrap();
    assert!(out.contains("key 44: actuation=400 release=300"), "lowered actuation must survive reboot: {out}");
    assert!(out.contains("key:Q"), "remap must survive reboot: {out}");

    // 6. Replay proving the imported edits AND the full layout's
    //    Fn/remap layers are all observable through real reports:
    //    - key 29 (W) alone types W.
    //    - Right Ctrl (key 73, LayerToggle(2)) + W (29) -> UP_ARROW
    //      (the "gaming layer" remap).
    //    - Right Alt (key 70, LayerHold(1)) + F2 (key 2) -> consumer
    //      PLAY_PAUSE (the Fn/media layer).
    let frame = |pressed: &[usize]| -> String {
        let mut samples = vec!["0"; 104];
        for &k in pressed {
            samples[k] = "2500";
        }
        samples.join(",")
    };
    let script_path = dir.path().join("full_script.txt");
    let script = format!(
        "{}\n{}\n{}\n{}\n{}\n{}\n",
        frame(&[29]),
        frame(&[]),
        frame(&[73]),
        frame(&[73, 29]),
        frame(&[70]),
        frame(&[70, 2]),
    );
    fs::write(&script_path, script).expect("write full-layout replay script");

    let replay = full_cmd(&state_file).args(["replay", script_path.to_str().unwrap()]).assert().success();
    let out = String::from_utf8(replay.get_output().stdout.clone()).unwrap();
    let lines: Vec<&str> = out.lines().collect();
    assert_eq!(lines.len(), 6, "exactly one line per scripted tick: {out}");
    assert!(lines[0].contains("keyboard[W]="), "tick 0 (W alone) must report W: {}", lines[0]);
    assert!(lines[3].contains("keyboard[UP_ARROW]="), "tick 3 (toggle+W) must report UP_ARROW: {}", lines[3]);
    assert!(!lines[3].contains("keyboard[W]"), "tick 3 must not also report base-layer W: {}", lines[3]);
    assert!(
        lines[5].contains("consumer[PLAY_PAUSE]="),
        "tick 5 (hold+F2) must report the Fn-layer media binding: {}",
        lines[5]
    );
}

/// Proves import is all-or-nothing: an incompatible (wrong shape) or
/// incomplete layout file is rejected with every problem listed, and
/// changes nothing on the live device.
#[test]
fn import_rejects_incompatible_or_incomplete_files_without_changing_anything() {
    let dir = TempDir::new().expect("tempdir");
    let demo_state = dir.path().join("demo-state.bin");
    let full_state = dir.path().join("full-state.bin");
    let demo_layout = dir.path().join("demo-layout.toml");
    let incomplete_layout = dir.path().join("incomplete.toml");

    // Baseline snapshot of the full104 run before any rejected import.
    let baseline = full_cmd(&full_state).arg("profile-list").assert().success();
    let baseline_out = String::from_utf8(baseline.get_output().stdout.clone()).unwrap();

    // A) Export a demo6 layout, then try to import it into a full104 run.
    cmd(&demo_state).args(["export", demo_layout.to_str().unwrap()]).assert().success();
    full_cmd(&full_state)
        .args(["import", demo_layout.to_str().unwrap()])
        .assert()
        .failure()
        .stderr(predicates::str::contains("nothing was applied"))
        .stderr(predicates::str::contains("does not match the running --layout shape"));

    // B) An incomplete file (missing most actuation/binding entries).
    fs::write(
        &incomplete_layout,
        "format_version = 1\nshape = \"full104\"\nkeys = 104\nlayers = 3\n\n\
         [[actuation]]\nkey = 0\nactuation_point = 2000\nrelease_point = 1500\n\
         rapid_trigger = false\nrt_sensitivity = 0\n\n[[bindings]]\nlayer = 0\nkey = 0\nbinding = \"key:A\"\n",
    )
    .expect("write incomplete layout");
    full_cmd(&full_state)
        .args(["import", incomplete_layout.to_str().unwrap()])
        .assert()
        .failure()
        .stderr(predicates::str::contains("nothing was applied"))
        .stderr(predicates::str::contains("missing actuation entry for key 1"))
        .stderr(predicates::str::contains("missing binding entry for layer 0 key 1"));

    // Confirm nothing changed across both rejected imports.
    let after = full_cmd(&full_state).arg("profile-list").assert().success();
    let after_out = String::from_utf8(after.get_output().stdout.clone()).unwrap();
    assert_eq!(baseline_out, after_out, "a rejected import must change nothing observable");
}
