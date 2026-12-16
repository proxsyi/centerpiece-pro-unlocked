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
use predicates::prelude::PredicateBooleanExt;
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

/// Proves `calibrate` surfaces real per-key raw sample/calibrated
/// depth/press-release data through the actual compiled binary --
/// not just the final keyboard/media report `replay` shows -- for a
/// plain (non-rapid-trigger) key.
#[test]
fn calibrate_reports_per_key_raw_sample_depth_and_press_release_events() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");
    let script = dir.path().join("cal.txt");
    fs::write(&script, "0,0,0,0,0,0\n2500,0,0,0,0,0\n0,0,0,0,0,0\n").expect("write calibration script");

    let out = cmd(&state_file).args(["calibrate", script.to_str().unwrap(), "--keys", "0"]).assert().success();
    let text = String::from_utf8(out.get_output().stdout.clone()).unwrap();
    let lines: Vec<&str> = text.lines().filter(|l| l.contains("depth=")).collect();
    assert_eq!(lines.len(), 3, "one diagnostic line per tick for the one selected key: {text}");
    assert!(
        lines[0].contains("raw=    0 depth=    0 pressed=false event=-"),
        "tick 0 (released) diagnostic: {}",
        lines[0]
    );
    assert!(
        lines[1].contains("raw= 2500 depth= 2500 pressed=true  event=Pressed"),
        "tick 1 (actuates) diagnostic: {}",
        lines[1]
    );
    assert!(
        lines[2].contains("raw=    0 depth=    0 pressed=false event=Released"),
        "tick 2 (releases) diagnostic: {}",
        lines[2]
    );
    assert!(text.contains("rapid_trigger=false"), "key 0 is not rapid-trigger by default: {text}");
}

/// Proves `calibrate` confirms the core's already-implemented
/// rapid-trigger reversal behavior through the actual compiled
/// binary and a real `actuation --rapid-trigger` configuration --
/// not a re-derivation of `actuation.rs`'s logic. Releases at a
/// sample depth (1199) that never comes close to the configured
/// release point (0), proving the release came from the reversal,
/// not a fixed threshold.
#[test]
fn calibrate_confirms_rapid_trigger_reversal_behavior() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("full-state.bin");
    let script = dir.path().join("cal.txt");

    let frame = |depth44: u16| -> String {
        let mut samples = vec!["0".to_string(); 104];
        samples[44] = depth44.to_string();
        samples.join(",")
    };
    let text = format!("{}\n{}\n{}\n{}\n", frame(0), frame(1000), frame(1500), frame(1199));
    fs::write(&script, text).expect("write calibration script");

    full_cmd(&state_file)
        .args(["actuation", "44", "--actuation-point", "500", "--release-point", "0", "--rapid-trigger", "--rt-sensitivity", "300"])
        .assert()
        .success()
        .stdout(predicates::str::contains("status: ok"));

    let out = full_cmd(&state_file).args(["calibrate", script.to_str().unwrap(), "--keys", "44"]).assert().success();
    let text = String::from_utf8(out.get_output().stdout.clone()).unwrap();
    let lines: Vec<&str> = text.lines().filter(|l| l.contains("depth=")).collect();
    assert_eq!(lines.len(), 4, "{text}");
    assert!(lines[0].contains("event=-"), "baseline tick: {}", lines[0]);
    assert!(lines[1].contains("raw= 1000") && lines[1].contains("event=Pressed"), "press tick: {}", lines[1]);
    assert!(lines[2].contains("raw= 1500") && lines[2].contains("event=-"), "deepen tick: {}", lines[2]);
    assert!(
        lines[3].contains("raw= 1199") && lines[3].contains("pressed=false") && lines[3].contains("event=Released"),
        "reversal release tick, at a depth nowhere near release_point=0: {}",
        lines[3]
    );
    assert!(lines.iter().all(|l| l.contains("rapid_trigger=true")), "every line must reflect the RT config: {text}");
}

/// Proves "unusable endpoints" (out-of-range/unparseable `--keys`
/// indices) and "noisy/partial sample data" (malformed/incomplete
/// script lines, reusing `replay`'s own all-problems parser) are
/// both rejected with clear errors before any tick runs -- and that
/// a bad `--keys` filter never produces any output at all, not even
/// for the keys that would have been valid.
#[test]
fn calibrate_rejects_unusable_endpoints_and_noisy_or_partial_sample_data() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");
    let script = dir.path().join("cal.txt");
    fs::write(&script, "0,0,0,0,0,0\n").expect("write calibration script");

    // Out-of-range key index.
    cmd(&state_file)
        .args(["calibrate", script.to_str().unwrap(), "--keys", "0,99"])
        .assert()
        .failure()
        .stderr(predicates::str::contains("key index 99 is not a usable endpoint"));

    // Unparseable key index.
    cmd(&state_file)
        .args(["calibrate", script.to_str().unwrap(), "--keys", "not-a-number"])
        .assert()
        .failure()
        .stderr(predicates::str::contains("is not a valid key index"));

    // Partial/malformed sample line (wrong field count -- a key
    // "endpoint" missing a sample this tick) must be rejected with
    // every line's problem listed, not just the first, and nothing
    // printed.
    let noisy_script = dir.path().join("noisy.txt");
    fs::write(&noisy_script, "0,0,0,0,0,0\n0,0,0\ngarbage,0,0,0,0,0\n").expect("write noisy script");
    let result = cmd(&state_file).args(["calibrate", noisy_script.to_str().unwrap()]).assert().failure();
    let stderr = String::from_utf8(result.get_output().stderr.clone()).unwrap();
    assert!(stderr.contains("2 error(s)"), "both bad lines must be reported, not just the first: {stderr}");
    assert!(stderr.contains("expected exactly 6 comma-separated sample"), "{stderr}");
    assert!(stderr.contains("is not a valid u16 sample value"), "{stderr}");

    // Nothing should have been persisted/changed by any of the
    // rejected runs.
    assert!(!state_file.exists(), "a rejected calibrate run must not create or touch the state file");
}

/// Proves a legacy v1 state file (the exact historical format
/// `4bfb377` wrote, before the shape fingerprint existed) is still
/// readable without guessing, and that the original bytes are
/// preserved before this run's save overwrites the file in the
/// current v2 format.
#[test]
fn legacy_v1_demo_state_file_is_migrated_with_the_original_preserved() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");
    let backup_file = dir.path().join("state.bin.v1.bak");

    // Hand-build the exact v1 container: magic(4) + version(4)=1 +
    // 8 reserved zero bytes, then an all-erased (0xFF) body of the
    // size v1's only-ever shape (demo: keys=6 layers=2 profiles=4
    // sector_len=32768) requires.
    let mut v1_bytes = b"KSIM".to_vec();
    v1_bytes.extend_from_slice(&1u32.to_le_bytes());
    v1_bytes.extend_from_slice(&[0u8; 8]);
    let body_len = 4 * 2 * 32_768 + 2 * 16;
    v1_bytes.extend(std::iter::repeat_n(0xFFu8, body_len));
    fs::write(&state_file, &v1_bytes).expect("write legacy v1 state file");

    // First run: migrates, backs up the original, and still behaves
    // like a normal (blank-profile) load.
    cmd(&state_file)
        .arg("identity")
        .assert()
        .success()
        .stderr(predicates::str::contains("migrated state file"))
        .stderr(predicates::str::contains("preserved at"))
        .stdout(predicates::str::contains("selected profile: 0"));

    assert!(backup_file.exists(), "the original v1 bytes must be preserved before being overwritten");
    let backed_up = fs::read(&backup_file).expect("read backup");
    assert_eq!(backed_up, v1_bytes, "the backup must be byte-for-byte identical to the original v1 file");

    // The main file is now in the current v2 format (identity's own
    // internal `persistence::save` already overwrote it after the
    // first command completed).
    let main_bytes = fs::read(&state_file).expect("read migrated state file");
    assert_eq!(&main_bytes[4..8], &2u32.to_le_bytes(), "the main file must now be format version 2");

    // Second run: no further migration note (it's a v2 file now),
    // and the backup is untouched (not clobbered by a second
    // migration attempt, since there isn't one).
    cmd(&state_file)
        .arg("identity")
        .assert()
        .success()
        .stderr(predicates::str::contains("migrated state file").not());
    let backed_up_again = fs::read(&backup_file).expect("read backup again");
    assert_eq!(backed_up_again, v1_bytes, "the preserved backup must never be overwritten by a later run");
}

/// Proves a genuine legacy v1 file is never silently misread under a
/// `--layout` whose shape does not match the one shape v1 ever had --
/// `shapes::full` did not exist in v1, so no v1 file can legitimately
/// be a `full104` file, and this must be a clear, specific rejection,
/// not a guess.
#[test]
fn legacy_v1_file_is_rejected_under_an_incompatible_layout_not_silently_misread() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");

    let mut v1_bytes = b"KSIM".to_vec();
    v1_bytes.extend_from_slice(&1u32.to_le_bytes());
    v1_bytes.extend_from_slice(&[0u8; 8]);
    let body_len = 4 * 2 * 32_768 + 2 * 16;
    v1_bytes.extend(std::iter::repeat_n(0xFFu8, body_len));
    fs::write(&state_file, &v1_bytes).expect("write legacy v1 state file");

    full_cmd(&state_file)
        .arg("identity")
        .assert()
        .failure()
        .stderr(predicates::str::contains("retired v1 format"))
        .stderr(predicates::str::contains("does not match"));

    // Nothing was migrated, backed up, or modified.
    assert!(!dir.path().join("state.bin.v1.bak").exists());
    let unchanged = fs::read(&state_file).expect("read state file");
    assert_eq!(unchanged, v1_bytes, "a rejected legacy load must leave the original file untouched");
}

/// The milestone's comprehensive proof: a full profile taken through
/// calibration (read-only diagnosis, confirming rapid trigger),
/// remap, actuation, save, a simulated power cycle, and a replay
/// that is run twice and produces byte-identical output both times
/// (reproducibility) -- all through the actual compiled binary.
#[test]
fn full_profile_through_calibration_remap_save_power_cycle_and_reproducible_replay() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("full-state.bin");

    // 1. Calibrate (read-only diagnosis) key 44 before touching
    //    anything -- confirms the factory-default analog response
    //    (no rapid trigger, actuates/releases at the compiled-in
    //    default points) before any edits.
    let cal_script = dir.path().join("cal_before.txt");
    let frame = |depth44: u16| -> String {
        let mut samples = vec!["0".to_string(); 104];
        samples[44] = depth44.to_string();
        samples.join(",")
    };
    fs::write(&cal_script, format!("{}\n{}\n", frame(0), frame(2500))).expect("write script");
    let before = full_cmd(&state_file).args(["calibrate", cal_script.to_str().unwrap(), "--keys", "44"]).assert().success();
    let before_text = String::from_utf8(before.get_output().stdout.clone()).unwrap();
    assert!(before_text.contains("rapid_trigger=false"), "{before_text}");
    assert!(before_text.contains("raw= 2500") && before_text.contains("event=Pressed"), "{before_text}");

    // 2. Remap key 44 (D) to Q, and give it rapid-trigger actuation.
    full_cmd(&state_file).args(["remap", "0", "44", "key:Q"]).assert().success().stdout(predicates::str::contains("status: ok"));
    full_cmd(&state_file)
        .args(["actuation", "44", "--actuation-point", "500", "--release-point", "0", "--rapid-trigger", "--rt-sensitivity", "300"])
        .assert()
        .success()
        .stdout(predicates::str::contains("status: ok"));

    // 3. Calibrate again (still session-live, not yet saved) to
    //    confirm the new rapid-trigger config is already live.
    let after_cfg = full_cmd(&state_file).args(["calibrate", cal_script.to_str().unwrap(), "--keys", "44"]).assert().success();
    let after_cfg_text = String::from_utf8(after_cfg.get_output().stdout.clone()).unwrap();
    assert!(after_cfg_text.contains("rapid_trigger=true"), "{after_cfg_text}");

    // 4. Save, then simulate a power cycle.
    full_cmd(&state_file).arg("save").assert().success().stdout(predicates::str::contains("status: ok"));
    full_cmd(&state_file).arg("reboot").assert().success();

    // 5. Post-reboot, the remap and actuation config must still be
    //    live, loaded from durable flash.
    let list = full_cmd(&state_file).arg("profile-list").assert().success();
    let out = String::from_utf8(list.get_output().stdout.clone()).unwrap();
    assert!(out.contains("key 44: actuation=500 release=0 rapid_trigger=true rt_sensitivity=300"), "{out}");
    assert!(out.contains("key:Q"), "{out}");

    // 6. Reproducible keyboard replay: a script exercising the
    //    remapped, now-rapid-trigger key, run twice independently
    //    (fresh process, same durable state each time) must produce
    //    byte-identical output both times.
    let replay_script = dir.path().join("replay.txt");
    fs::write(
        &replay_script,
        format!("{}\n{}\n{}\n{}\n", frame(0), frame(1000), frame(1500), frame(1199)),
    )
    .expect("write replay script");

    let run_replay = || -> String {
        let r = full_cmd(&state_file).args(["replay", replay_script.to_str().unwrap()]).assert().success();
        String::from_utf8(r.get_output().stdout.clone()).unwrap()
    };
    let replay1 = run_replay();
    let replay2 = run_replay();
    assert_eq!(replay1, replay2, "replaying the same script against the same saved profile must be reproducible");
    assert!(replay1.contains("keyboard[Q]="), "the remapped Q binding must appear in the replay: {replay1}");
    let lines: Vec<&str> = replay1.lines().collect();
    assert!(lines[1].contains("keyboard[Q]=") && lines[1].contains("submitted=true"), "press tick: {}", lines[1]);
    assert!(
        lines[3].contains("submitted=true") && !lines[3].contains("keyboard[Q]"),
        "reversal-release tick (depth 1199, nowhere near release_point=0) must release Q: {}",
        lines[3]
    );
}

/// Writes a rest/pressed capture batch pair for `keys` keys, three
/// repeated samples per key (for the noise check), robust median
/// rest=105, pressed=2500 -- the exact values this module's demo-
/// layout manual smoke test already confirmed produce the curve
/// `[105, 1302, 2500] -> [0, 2000, 4000]`. Explicitly synthetic,
/// disclosed capture data, not any captured real-hardware response.
fn write_clean_capture_batches(dir: &std::path::Path, keys: usize) -> (PathBuf, PathBuf) {
    let rest = dir.join("rest.txt");
    let pressed = dir.join("pressed.txt");
    let mut rest_text = String::from("# synthetic rest (released) capture fixture\n");
    let mut pressed_text = String::from("# synthetic pressed (bottomed-out) capture fixture\n");
    for key in 0..keys {
        for raw in [100, 110, 105] {
            rest_text.push_str(&format!("{key} {raw}\n"));
        }
        for raw in [2500, 2480, 2510] {
            pressed_text.push_str(&format!("{key} {raw}\n"));
        }
    }
    fs::write(&rest, rest_text).expect("write rest batch");
    fs::write(&pressed, pressed_text).expect("write pressed batch");
    (rest, pressed)
}

fn one_key_script(dir: &std::path::Path, name: &str, keys: usize, key: usize, depth: u16) -> PathBuf {
    let path = dir.join(name);
    let mut samples = vec!["0".to_string(); keys];
    samples[key] = depth.to_string();
    fs::write(&path, samples.join(",")).expect("write one-key script");
    path
}

/// Proves `capture-calibration` applies a real, validated calibration
/// curve through the actual `KeyLut`/`Matrix` path -- not a shadow
/// calculation -- by showing the *same* raw sample produces a
/// different HID press outcome before vs. after capture, and that
/// an invalid capture leaves the original (default) behavior
/// completely untouched.
#[test]
fn capture_calibration_changes_the_expected_hid_transition_and_rejects_invalid_batches_untouched() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");
    let script = one_key_script(dir.path(), "probe.txt", 6, 0, 1302);

    // Baseline: raw 1302 on the factory-default demo curve
    // (actuation_point 2000; 1302 maps 1:1 to distance 1302) must
    // NOT press.
    let baseline = cmd(&state_file).args(["calibrate", script.to_str().unwrap(), "--keys", "0"]).assert().success();
    let baseline_text = String::from_utf8(baseline.get_output().stdout.clone()).unwrap();
    assert!(baseline_text.contains("depth= 1302") && baseline_text.contains("pressed=false"), "{baseline_text}");

    let calibration_sidecar = {
        let mut name = state_file.file_name().unwrap().to_os_string();
        name.push(".calibration");
        state_file.with_file_name(name)
    };

    // Invalid capture (a key missing from the rest batch) must be
    // rejected with every problem listed and must create no
    // calibration sidecar -- the original (default) state survives.
    let bad_rest = dir.path().join("bad_rest.txt");
    fs::write(&bad_rest, "1 100\n2 100\n3 100\n4 100\n5 100\n").expect("write incomplete rest batch");
    let (_, pressed) = write_clean_capture_batches(dir.path(), 6);
    cmd(&state_file)
        .args(["capture-calibration", bad_rest.to_str().unwrap(), pressed.to_str().unwrap()])
        .assert()
        .failure()
        .stderr(predicates::str::contains("invalid, nothing was changed"))
        .stderr(predicates::str::contains("key 0: missing from the rest"));
    assert!(!calibration_sidecar.exists(), "a rejected capture must create no calibration sidecar");

    // Noisy batch: also rejected, also no sidecar.
    let noisy_rest = dir.path().join("noisy_rest.txt");
    let mut noisy_text = String::new();
    for key in 0..6 {
        noisy_text.push_str(&format!("{key} 100\n{key} 600\n"));
    }
    fs::write(&noisy_rest, noisy_text).expect("write noisy rest batch");
    cmd(&state_file)
        .args(["capture-calibration", noisy_rest.to_str().unwrap(), pressed.to_str().unwrap()])
        .assert()
        .failure()
        .stderr(predicates::str::contains("too noisy"));
    assert!(!calibration_sidecar.exists());

    // Wrong direction (rest/pressed swapped): rejected, also no sidecar.
    let (rest, pressed) = write_clean_capture_batches(dir.path(), 6);
    cmd(&state_file)
        .args(["capture-calibration", pressed.to_str().unwrap(), rest.to_str().unwrap()])
        .assert()
        .failure()
        .stderr(predicates::str::contains("unusable span"));
    assert!(!calibration_sidecar.exists());

    // Confirm the default behavior is still exactly what it was
    // before any of the rejected capture attempts.
    let still_default = cmd(&state_file).args(["calibrate", script.to_str().unwrap(), "--keys", "0"]).assert().success();
    let still_default_text = String::from_utf8(still_default.get_output().stdout.clone()).unwrap();
    assert_eq!(baseline_text, still_default_text, "rejected captures must leave calibration completely unchanged");

    // Now a clean capture succeeds and actually changes the HID
    // transition for the exact same raw sample (1302): the captured
    // curve's midpoint sample lands exactly at distance 2000 (this
    // build's actuation_point), so it now presses.
    cmd(&state_file)
        .args(["capture-calibration", rest.to_str().unwrap(), pressed.to_str().unwrap()])
        .assert()
        .success()
        .stdout(predicates::str::contains("captured and applied calibration for 6 key(s)"));
    assert!(calibration_sidecar.exists(), "a successful capture must persist the calibration sidecar");

    let after = cmd(&state_file).args(["calibrate", script.to_str().unwrap(), "--keys", "0"]).assert().success();
    let after_text = String::from_utf8(after.get_output().stdout.clone()).unwrap();
    assert!(
        after_text.contains("depth= 2000") && after_text.contains("pressed=true") && after_text.contains("event=Pressed"),
        "the same raw sample (1302) must now press under the captured curve: {after_text}"
    );
}

/// Proves calibration survives `reboot` (it models a physical
/// sensor's response, not a logical profile edit): capture on one
/// device, power-cycle it, and confirm the calibrated behavior is
/// still live -- without ever running `save` (which is unrelated to
/// calibration persistence entirely).
#[test]
fn captured_calibration_survives_a_simulated_power_cycle_without_being_saved() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");
    let (rest, pressed) = write_clean_capture_batches(dir.path(), 6);
    let script = one_key_script(dir.path(), "probe.txt", 6, 0, 1302);

    cmd(&state_file)
        .args(["capture-calibration", rest.to_str().unwrap(), pressed.to_str().unwrap()])
        .assert()
        .success();

    cmd(&state_file).arg("reboot").assert().success().stdout(predicates::str::contains("rebooted"));

    let after_reboot = cmd(&state_file).args(["calibrate", script.to_str().unwrap(), "--keys", "0"]).assert().success();
    let text = String::from_utf8(after_reboot.get_output().stdout.clone()).unwrap();
    assert!(
        text.contains("depth= 2000") && text.contains("pressed=true"),
        "the captured calibration must survive a power cycle without ever being saved: {text}"
    );
}

/// The milestone's comprehensive proof, on the full-size (104-key)
/// synthetic fixture: capture import, calibration export, reload
/// onto a brand-new device, remap, rapid-trigger actuation, save,
/// a simulated power cycle, and a reproducible keyboard/media replay
/// -- all through the actual compiled binary, never a shadow
/// simulator.
#[test]
fn full_layout_capture_export_reload_remap_rapid_trigger_and_reproducible_replay() {
    let dir = TempDir::new().expect("tempdir");
    let state_a = dir.path().join("device-a.bin");
    let state_b = dir.path().join("device-b.bin");
    let exported = dir.path().join("exported-calibration.toml");
    let probe = one_key_script(dir.path(), "probe.txt", 104, 44, 1302);

    // 1. Capture-import calibration on device A (104 keys).
    let (rest, pressed) = write_clean_capture_batches(dir.path(), 104);
    full_cmd(&state_a)
        .args(["capture-calibration", rest.to_str().unwrap(), pressed.to_str().unwrap()])
        .assert()
        .success()
        .stdout(predicates::str::contains("captured and applied calibration for 104 key(s) (full104)"));

    // Same raw sample (1302) on key 44: must press on the newly
    // calibrated device A, confirming the captured curve really
    // changed the expected HID transition on the full-size fixture.
    let a_after = full_cmd(&state_a).args(["calibrate", probe.to_str().unwrap(), "--keys", "44"]).assert().success();
    let a_after_text = String::from_utf8(a_after.get_output().stdout.clone()).unwrap();
    assert!(a_after_text.contains("depth= 2000") && a_after_text.contains("pressed=true"), "{a_after_text}");

    // 2. Export calibration, then confirm a brand-new device B has
    //    the unchanged default behavior at the same raw sample.
    full_cmd(&state_a).args(["export-calibration", exported.to_str().unwrap()]).assert().success();
    let b_before = full_cmd(&state_b).args(["calibrate", probe.to_str().unwrap(), "--keys", "44"]).assert().success();
    let b_before_text = String::from_utf8(b_before.get_output().stdout.clone()).unwrap();
    assert!(
        b_before_text.contains("depth= 1302") && b_before_text.contains("pressed=false"),
        "a fresh device with no calibration profile must keep the unchanged default behavior: {b_before_text}"
    );

    // 3. Reload (import) the exported calibration onto device B:
    //    the same raw sample must now produce the same HID
    //    transition device A has.
    full_cmd(&state_b)
        .args(["import-calibration", exported.to_str().unwrap()])
        .assert()
        .success()
        .stdout(predicates::str::contains("imported and applied 104 key(s)"));
    let b_after = full_cmd(&state_b).args(["calibrate", probe.to_str().unwrap(), "--keys", "44"]).assert().success();
    let b_after_text = String::from_utf8(b_after.get_output().stdout.clone()).unwrap();
    assert!(b_after_text.contains("depth= 2000") && b_after_text.contains("pressed=true"), "{b_after_text}");

    // 4. Remap key 44 (D) to Q, give it rapid-trigger actuation, save.
    full_cmd(&state_b).args(["remap", "0", "44", "key:Q"]).assert().success().stdout(predicates::str::contains("status: ok"));
    full_cmd(&state_b)
        .args(["actuation", "44", "--actuation-point", "2000", "--release-point", "0", "--rapid-trigger", "--rt-sensitivity", "300"])
        .assert()
        .success()
        .stdout(predicates::str::contains("status: ok"));
    full_cmd(&state_b).arg("save").assert().success().stdout(predicates::str::contains("status: ok"));

    // 5. Simulated power cycle: both the saved profile edits AND the
    //    (never-saved, hardware-level) calibration must still be live.
    full_cmd(&state_b).arg("reboot").assert().success();
    let list = full_cmd(&state_b).arg("profile-list").assert().success();
    let list_text = String::from_utf8(list.get_output().stdout.clone()).unwrap();
    assert!(list_text.contains("key:Q"), "{list_text}");
    assert!(list_text.contains("key 44: actuation=2000 release=0 rapid_trigger=true rt_sensitivity=300"), "{list_text}");

    // 6. Reproducible keyboard/media replay of the remapped,
    //    rapid-trigger, re-calibrated key: press, push to a new
    //    local max, then reverse by >= rt_sensitivity (not anywhere
    //    near release_point=0) -- run twice for byte-identical output.
    let frame = |depth: u16| -> String {
        let mut samples = vec!["0".to_string(); 104];
        samples[44] = depth.to_string();
        samples.join(",")
    };
    let replay_script = dir.path().join("replay.txt");
    fs::write(&replay_script, format!("{}\n{}\n{}\n{}\n", frame(0), frame(1500), frame(2490), frame(2189)))
        .expect("write replay script");
    let run_replay = || -> String {
        let r = full_cmd(&state_b).args(["replay", replay_script.to_str().unwrap()]).assert().success();
        String::from_utf8(r.get_output().stdout.clone()).unwrap()
    };
    let replay1 = run_replay();
    let replay2 = run_replay();
    assert_eq!(replay1, replay2, "replaying the same script against the same saved profile must be reproducible");
    let lines: Vec<&str> = replay1.lines().collect();
    assert_eq!(lines.len(), 4, "{replay1}");
    assert!(lines[1].contains("keyboard[Q]=") && lines[1].contains("submitted=true"), "press tick: {}", lines[1]);
    assert!(
        lines[3].contains("submitted=true") && !lines[3].contains("keyboard[Q]"),
        "reversal-release tick must release Q via rapid trigger, not release_point=0: {}",
        lines[3]
    );
}

/// Proves `replay`'s new `RESET` directive actually drives
/// `kb_core::device::Device::reset` + re-enumeration through the real
/// compiled CLI -- before this, nothing in `kb-sim` ever triggered a
/// USB bus reset/reconnect at all (only a full `reboot`, which is a
/// process restart/power-cycle, a different real-world event). A
/// still-held key's report must be forcibly resubmitted on the first
/// tick after reconnect even though its sample value is byte-
/// identical to the already-delivered value from before the reset --
/// ordinary change-detected delivery would otherwise never resend it,
/// exactly the gap `kb_core::device::Device`'s own
/// `device_harness.rs` bus-reset-and-reconnect phase already proves
/// at the `kb-core` unit level but that no `kb-sim`-level test
/// reached until now.
#[test]
fn replay_reset_directive_forces_a_reconnect_resync_of_a_still_held_key() {
    let dir = TempDir::new().expect("tempdir");
    let state_file = dir.path().join("state.bin");

    // key 1 (B) on the demo layout's base layer; depth 2500 exceeds
    // the compiled-in demo actuation_point=2000 (identity LUT).
    let script = dir.path().join("reset_replay.txt");
    fs::write(
        &script,
        "0,0,0,0,0,0\n0,2500,0,0,0,0\nRESET\n0,2500,0,0,0,0\n",
    )
    .expect("write replay script");

    let out = cmd(&state_file)
        .args(["replay", script.to_str().unwrap()])
        .assert()
        .success();
    let text = String::from_utf8(out.get_output().stdout.clone()).unwrap();
    let lines: Vec<&str> = text.lines().collect();
    assert_eq!(lines.len(), 4, "one output line per script event (3 ticks would be wrong -- RESET is its own event): {text}");

    assert!(
        !lines[0].contains("keyboard[B]"),
        "tick 0: nothing held yet: {}",
        lines[0]
    );
    assert!(
        lines[1].contains("keyboard[B]=") && lines[1].contains("submitted=true"),
        "tick 1: B must press and deliver normally: {}",
        lines[1]
    );
    assert!(
        lines[2].to_lowercase().contains("reset"),
        "the RESET directive must produce its own, clearly-labeled output line: {}",
        lines[2]
    );
    assert!(
        lines[3].contains("configured=true"),
        "post-reconnect tick must show the (eagerly re-enumerated) simulator as configured again: {}",
        lines[3]
    );
    assert!(
        lines[3].contains("keyboard[B]=") && lines[3].contains("submitted=true"),
        "post-reconnect tick must force-resubmit the still-held key even though its sample is \
         unchanged from before the reset (ordinary change detection alone would not resend it): {}",
        lines[3]
    );
}

