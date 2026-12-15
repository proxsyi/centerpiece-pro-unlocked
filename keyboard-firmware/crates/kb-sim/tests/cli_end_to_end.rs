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
    header.extend_from_slice(&1u32.to_le_bytes());
    header.extend_from_slice(&[0u8; 8]);
    header.extend_from_slice(&[0xAAu8; 10]);
    fs::write(&state_file, &header).expect("write truncated state file");
    cmd(&state_file)
        .arg("identity")
        .assert()
        .failure()
        .stderr(predicates::str::contains("truncated or corrupted"));
}
