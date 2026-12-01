//! Synthetic-only, offline update-state model. This crate has no transport or write API.

pub mod checksum;
pub mod command_shape;
pub mod framing;
pub mod image_header;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Gate {
    ExactTargetCompatibility,
    ArtifactTrustPolicy,
    RecoveryBaseline,
    ProtectionAndEffects,
    ProtocolImplementation,
    WriteFailureModel,
    RestoreRecoveryPath,
    LaterAuthorizationRunbook,
    PostWriteEvidence,
}

impl Gate {
    pub const ALL: [Self; 9] = [
        Self::ExactTargetCompatibility,
        Self::ArtifactTrustPolicy,
        Self::RecoveryBaseline,
        Self::ProtectionAndEffects,
        Self::ProtocolImplementation,
        Self::WriteFailureModel,
        Self::RestoreRecoveryPath,
        Self::LaterAuthorizationRunbook,
        Self::PostWriteEvidence,
    ];

    const fn index(self) -> usize {
        match self {
            Self::ExactTargetCompatibility => 0,
            Self::ArtifactTrustPolicy => 1,
            Self::RecoveryBaseline => 2,
            Self::ProtectionAndEffects => 3,
            Self::ProtocolImplementation => 4,
            Self::WriteFailureModel => 5,
            Self::RestoreRecoveryPath => 6,
            Self::LaterAuthorizationRunbook => 7,
            Self::PostWriteEvidence => 8,
        }
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum GateStatus {
    Unknown,
    Passed,
    Failed,
}

#[derive(Clone, Debug, Eq, PartialEq)]
pub struct Identity(String);

impl Identity {
    /// Creates a synthetic identity label; this is not a physical device identifier.
    pub fn synthetic(label: impl Into<String>) -> Self {
        Self(label.into())
    }
}

#[derive(Clone, Debug, Eq, PartialEq)]
pub struct ArtifactEvidence(String);

impl ArtifactEvidence {
    /// Creates a synthetic artifact-hash label; this does not validate an artifact.
    pub fn synthetic(hash_label: impl Into<String>) -> Self {
        Self(hash_label.into())
    }
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Phase {
    Blocked,
    Ready,
    SimulatedWrite,
    Complete,
    Failed,
    UnknownOutcome,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum TerminalStatus {
    Succeeded,
    Failed,
    Unknown,
}

#[derive(Debug)]
pub struct Model {
    gates: [GateStatus; 9],
    expected: Option<(Identity, ArtifactEvidence)>,
    authorization: bool,
    phase: Phase,
    progress: u8,
}

impl Default for Model {
    fn default() -> Self {
        Self {
            gates: [GateStatus::Unknown; 9],
            expected: None,
            authorization: false,
            phase: Phase::Blocked,
            progress: 0,
        }
    }
}

impl Model {
    pub fn gate(&self, gate: Gate) -> GateStatus {
        self.gates[gate.index()]
    }

    pub fn set_gate(&mut self, gate: Gate, status: GateStatus) {
        match self.phase {
            Phase::Blocked | Phase::Ready if gate != Gate::PostWriteEvidence => {
                self.gates[gate.index()] = status;
                self.authorization = false;
                self.phase = if self.prewrite_gates_passed() {
                    Phase::Ready
                } else {
                    Phase::Blocked
                };
            }
            Phase::SimulatedWrite if gate == Gate::PostWriteEvidence => {
                self.gates[gate.index()] = status;
            }
            _ => {}
        }
    }

    /// Records expected synthetic evidence and invalidates any prior authorization.
    pub fn set_expected_evidence(&mut self, identity: Identity, artifact: ArtifactEvidence) {
        if matches!(self.phase, Phase::Blocked | Phase::Ready) {
            self.expected = Some((identity, artifact));
            self.authorization = false;
        }
    }

    /// Records separate fresh synthetic authorization after gates and evidence binding pass.
    pub fn authorize_fresh(&mut self, fresh: bool) -> bool {
        if self.phase == Phase::Ready
            && fresh
            && self.prewrite_gates_passed()
            && self.expected.is_some()
        {
            self.authorization = true;
            true
        } else {
            self.authorization = false;
            false
        }
    }

    /// Enters a simulated state only; it performs no write or external operation.
    pub fn enter_simulated_write_phase(&mut self) -> bool {
        if self.phase == Phase::Ready
            && self.authorization
            && self.prewrite_gates_passed()
            && self.expected.is_some()
        {
            self.authorization = false;
            self.phase = Phase::SimulatedWrite;
            true
        } else {
            false
        }
    }

    /// Progress is informational and cannot establish completion.
    pub fn record_progress(&mut self, percent: u8) {
        if self.phase == Phase::SimulatedWrite {
            self.progress = percent.min(100);
        }
    }

    /// Accepts terminal evidence only as synthetic state data, never as an operation.
    pub fn record_terminal(
        &mut self,
        status: TerminalStatus,
        identity: &Identity,
        artifact: &ArtifactEvidence,
    ) {
        if self.phase != Phase::SimulatedWrite {
            return;
        }
        self.phase = match status {
            TerminalStatus::Failed => Phase::Failed,
            TerminalStatus::Unknown => Phase::UnknownOutcome,
            TerminalStatus::Succeeded => match self.expected.as_ref() {
                Some((expected_identity, expected_artifact))
                    if identity == expected_identity
                        && artifact == expected_artifact
                        && self.gate(Gate::PostWriteEvidence) == GateStatus::Passed =>
                {
                    Phase::Complete
                }
                _ => Phase::UnknownOutcome,
            },
        };
    }

    /// Automatic retry is never modeled.
    pub fn retry(&mut self) -> bool {
        false
    }

    pub fn phase(&self) -> Phase {
        self.phase
    }

    fn prewrite_gates_passed(&self) -> bool {
        Gate::ALL[..8]
            .iter()
            .all(|gate| self.gates[gate.index()] == GateStatus::Passed)
    }
}
