use offline_update_model::{
    ArtifactEvidence, Gate, GateStatus, Identity, Model, Phase, TerminalStatus,
};

fn complete_evidence() -> (Identity, ArtifactEvidence) {
    let identity = Identity::synthetic("fixture-target-1");
    let artifact = ArtifactEvidence::synthetic("fixture-sha256-a");
    (identity, artifact)
}

fn pass_prewrite(model: &mut Model) {
    for gate in Gate::ALL
        .into_iter()
        .filter(|gate| *gate != Gate::PostWriteEvidence)
    {
        model.set_gate(gate, GateStatus::Passed);
    }
}

#[test]
fn default_is_fail_closed() {
    let model = Model::default();
    assert_eq!(model.phase(), Phase::Blocked);
    assert!(Gate::ALL
        .into_iter()
        .all(|gate| model.gate(gate) == GateStatus::Unknown));
}

#[test]
fn first_eight_gates_plus_binding_are_sufficient_for_prewrite_readiness() {
    let mut model = Model::default();
    pass_prewrite(&mut model);
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity, artifact);
    assert_eq!(model.phase(), Phase::Ready);
    assert!(model.authorize_fresh(true));
    assert!(model.enter_simulated_write_phase());
}

#[test]
fn simulated_phase_requires_expected_identity_and_artifact() {
    let mut model = Model::default();
    pass_prewrite(&mut model);
    assert_eq!(model.phase(), Phase::Ready);
    assert!(!model.authorize_fresh(true));
    assert!(!model.enter_simulated_write_phase());
}

#[test]
fn entering_simulated_write_phase_requires_separate_fresh_authorization() {
    let mut model = Model::default();
    pass_prewrite(&mut model);
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity, artifact);
    assert!(!model.enter_simulated_write_phase());
    assert_eq!(model.phase(), Phase::Ready);
    assert!(model.authorize_fresh(true));
    assert!(model.enter_simulated_write_phase());
    assert_eq!(model.phase(), Phase::SimulatedWrite);
}

#[test]
fn authorization_must_be_fresh() {
    let mut model = Model::default();
    pass_prewrite(&mut model);
    assert!(!model.authorize_fresh(false));
    assert!(!model.enter_simulated_write_phase());
}

#[test]
fn progress_is_not_success() {
    let mut model = Model::default();
    pass_prewrite(&mut model);
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity, artifact);
    model.authorize_fresh(true);
    model.enter_simulated_write_phase();
    model.record_progress(100);
    assert_eq!(model.phase(), Phase::SimulatedWrite);
}

#[test]
fn mismatched_hash_or_identity_does_not_complete() {
    let mut model = Model::default();
    let (identity, artifact) = complete_evidence();
    pass_prewrite(&mut model);
    model.set_expected_evidence(identity.clone(), artifact.clone());
    model.authorize_fresh(true);
    model.enter_simulated_write_phase();
    model.record_terminal(TerminalStatus::Succeeded, &identity, &artifact);
    assert_ne!(model.phase(), Phase::Complete);

    let mut model = ready_authorized_model();
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity.clone(), artifact.clone());
    model.record_terminal(TerminalStatus::Succeeded, &identity, &artifact);
    assert_eq!(model.phase(), Phase::Complete);

    let mut model = ready_authorized_model();
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity.clone(), artifact.clone());
    model.record_terminal(
        TerminalStatus::Succeeded,
        &identity,
        &ArtifactEvidence::synthetic("other-hash"),
    );
    assert_ne!(model.phase(), Phase::Complete);

    let mut model = ready_authorized_model();
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity, artifact.clone());
    model.record_terminal(
        TerminalStatus::Succeeded,
        &Identity::synthetic("other-target"),
        &artifact,
    );
    assert_ne!(model.phase(), Phase::Complete);
}

fn ready_authorized_model() -> Model {
    let mut model = Model::default();
    pass_prewrite(&mut model);
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity, artifact);
    model.authorize_fresh(true);
    model.enter_simulated_write_phase();
    model.set_gate(Gate::PostWriteEvidence, GateStatus::Passed);
    model
}

#[test]
fn changing_expected_target_or_artifact_invalidates_fresh_authorization() {
    for change_target in [true, false] {
        let mut model = Model::default();
        pass_prewrite(&mut model);
        let (identity, artifact) = complete_evidence();
        model.set_expected_evidence(identity.clone(), artifact.clone());
        assert!(model.authorize_fresh(true));

        let changed_identity = if change_target {
            Identity::synthetic("fixture-target-2")
        } else {
            identity
        };
        let changed_artifact = if change_target {
            artifact
        } else {
            ArtifactEvidence::synthetic("fixture-sha256-b")
        };
        model.set_expected_evidence(changed_identity, changed_artifact);
        assert_eq!(model.phase(), Phase::Ready);
        assert!(!model.enter_simulated_write_phase());
        assert!(model.authorize_fresh(true));
        assert!(model.enter_simulated_write_phase());
    }
}

#[test]
fn postwrite_evidence_is_required_for_completion() {
    let mut model = Model::default();
    let (identity, artifact) = complete_evidence();
    pass_prewrite(&mut model);
    model.set_expected_evidence(identity.clone(), artifact.clone());
    model.authorize_fresh(true);
    model.enter_simulated_write_phase();
    model.record_terminal(TerminalStatus::Succeeded, &identity, &artifact);
    assert_eq!(model.phase(), Phase::UnknownOutcome);
}

#[test]
fn terminal_failure_stays_failed_and_cannot_auto_retry() {
    let mut model = ready_authorized_model();
    let (identity, artifact) = complete_evidence();
    model.record_terminal(TerminalStatus::Failed, &identity, &artifact);
    assert_eq!(model.phase(), Phase::Failed);
    model.record_progress(100);
    assert_eq!(model.phase(), Phase::Failed);
    assert!(!model.retry());
    assert_eq!(model.phase(), Phase::Failed);

    let mut unknown = ready_authorized_model();
    unknown.record_terminal(TerminalStatus::Unknown, &identity, &artifact);
    assert_eq!(unknown.phase(), Phase::UnknownOutcome);
    assert!(!unknown.retry());
}

#[test]
fn successful_synthetic_scenario_requires_terminal_identity_and_hash_match() {
    let mut model = ready_authorized_model();
    let (identity, artifact) = complete_evidence();
    model.set_expected_evidence(identity.clone(), artifact.clone());
    model.record_terminal(TerminalStatus::Succeeded, &identity, &artifact);
    assert_eq!(model.phase(), Phase::Complete);
}
