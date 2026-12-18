use serde::Serialize;

pub const MAX_NUMBER_DEPTH: usize = 4;
pub const INVALID_INDEX: u32 = u32::MAX;
pub const MAX_CASE_AXIS_COUNT: usize = 4;
pub const INVALID_ROW: u16 = u16::MAX;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct Number {
    pub values: [u32; MAX_NUMBER_DEPTH],
    pub depth: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum TestKind {
    Test,
    PostCondition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum TestStatus {
    NotRun,
    Running,
    Success,
    Fail,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum StepStatus {
    ToDo,
    Doing,
    Success,
    Fail,
    // CR-017: never in a file; the run model computes it for a passed test (DSN-68).
    NotApplicable,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum CriteriaStatus {
    Pending,
    Success,
    Fail,
    // CR-017: never in a file; the run model computes it for a passed test (DSN-68).
    NotApplicable,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum CriteriaType {
    IsTrue,
    IsFalse,
    IsEqual,
    IsNotEqual,
    IsLargerThan,
    IsSmallerThan,
    IsNoLessThan,
    IsNoMoreThan,
    InOpenRange,
    InClosedRange,
    InHalfOpenRange,
    InHalfClosedRange,
    IsNear,
    IsStrictlyNear,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ExitCode {
    AllPassed,
    SomeFailed,
    NotRun,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct FileHeader {
    pub format_version: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BeginRun {
    pub started_at_milliseconds: u64,
    pub test_count: u32,
    pub suite_count: u32,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DefineTest {
    pub suite_mask: u64,
    pub test_index: u32,
    pub target_test_index: u32,
    pub line: u32,
    pub kind: TestKind,
    pub case_group_index: u32,
    pub axis_value_indices: [u16; MAX_CASE_AXIS_COUNT],
    pub id: String,
    pub summary: String,
    pub file: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DefinePreCondition {
    pub number: Number,
    pub pre_condition_index: u32,
    pub test_index: u32,
    pub target_test_index: u32,
    pub parent_index: u32,
    pub scenario_index: u32,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DefineStep {
    pub number: Number,
    pub step_index: u32,
    pub test_index: u32,
    pub parent_index: u32,
    pub line: u32,
    pub scenario_index: u32,
    pub description: String,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DefineCriteria {
    pub number: Number,
    pub criteria_index: u32,
    pub test_index: u32,
    pub parent_index: u32,
    pub line: u32,
    pub criteria_type: CriteriaType,
    pub scenario_index: u32,
    pub description: String,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DefineCaseGroup {
    pub case_group_index: u32,
    pub first_test_index: u32,
    pub case_count: u32,
    pub excluded_count: u32,
    pub line: u32,
    pub id: String,
    pub summary: String,
    pub file: String,
    pub axis_names: Vec<String>,
    pub axis_values: Vec<Vec<String>>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DefineScenario {
    pub scenario_index: u32,
    pub test_index: u32,
    pub number: u32,
    pub line: u32,
    pub call_line: u32,
    pub name: String,
    pub file: String,
    pub call_file: String,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DefineSuite {
    pub suite_index: u32,
    pub name: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ChangeStatus<Status> {
    pub index: u32,
    pub status: Status,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ChangeCriteriaStatus {
    pub criteria_index: u32,
    pub step_index: u32,
    pub status: CriteriaStatus,
    pub actual: String,
    pub expected: String,
    pub expected2: String,
    pub delta: String,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EndRun {
    pub passed_count: u32,
    pub failed_count: u32,
    pub exit_code: ExitCode,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Record {
    BeginRun(BeginRun),
    DefineSuite(DefineSuite),
    DefineTest(DefineTest),
    DefinePreCondition(DefinePreCondition),
    DefineStep(DefineStep),
    DefineCriteria(DefineCriteria),
    ChangeTestStatus(ChangeStatus<TestStatus>),
    ChangePreConditionStatus(ChangeStatus<CriteriaStatus>),
    ChangeStepStatus(ChangeStatus<StepStatus>),
    ChangeCriteriaStatus(ChangeCriteriaStatus),
    EndRun(EndRun),
    DefineCaseGroup(DefineCaseGroup),
    DefineScenario(DefineScenario),
    Unknown { kind: u16 },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Parsed<Value> {
    Complete(Value, usize),
    Incomplete,
}
