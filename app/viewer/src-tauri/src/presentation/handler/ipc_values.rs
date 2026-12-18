use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::record::{
    CriteriaStatus, CriteriaType, StepStatus, TestKind, TestStatus,
};
use crate::domain::entity::settings::{ColumnSetting, SettingsKind};
use crate::domain::entity::test_run::FileState;
use serde::Serialize;

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Tree {
    pub directories: Vec<DirectoryValue>,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct DirectoryValue {
    pub location: String,
    pub display_name: String,
    pub is_expanded: bool,
    pub error: Option<ErrorCode>,
    pub files: Vec<FileValue>,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct FileValue {
    pub location: String,
    pub name: String,
    pub size: u64,
    pub modified_milliseconds: i64,
    pub state: FileState,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(tag = "result", rename_all = "SCREAMING_SNAKE_CASE")]
pub enum AddValue {
    Added { index: usize },
    Duplicate { index: usize },
    Cancelled,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct SummaryValue {
    pub total: u32,
    pub passed: u32,
    pub failed: u32,
    pub running: u32,
    pub not_run: u32,
    pub started_at_milliseconds: Option<u64>,
    pub is_ended: bool,
    pub state: FileState,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct TestRow {
    pub index: u32,
    pub id: String,
    pub summary: String,
    pub kind: TestKind,
    pub suites: Vec<String>,
    pub status: TestStatus,
    pub file: String,
    pub line: u32,
    pub case_group: Option<u32>,
    pub axis_values: Vec<u16>,
    pub pre_conditions: Vec<PreConditionRow>,
    pub steps: Vec<StepRow>,
    pub criteria: Vec<CriteriaRow>,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct PreConditionRow {
    pub number: Vec<u32>,
    pub target_id: String,
    pub status: CriteriaStatus,
    pub scenario: Option<ScenarioValue>,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct StepRow {
    pub number: Vec<u32>,
    pub description: String,
    pub line: u32,
    pub status: StepStatus,
    pub scenario: Option<ScenarioValue>,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct CriteriaRow {
    pub number: Vec<u32>,
    pub description: String,
    pub line: u32,
    #[serde(rename = "type")]
    pub criteria_type: CriteriaType,
    pub status: CriteriaStatus,
    pub actual: String,
    pub expected: String,
    pub expected2: String,
    pub delta: String,
    pub scenario: Option<ScenarioValue>,
}

/// CR-017: the scenario call a line belongs to; the frontend draws one header per call (DSN-58).
#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct ScenarioValue {
    pub number: u32,
    pub name: String,
    pub line: u32,
    pub call_line: u32,
    pub status: StepStatus,
}

/// CR-017: one KT_TEST_CASES table; its cases are rows with `case_group` set (DSN-58).
#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct CaseGroupValue {
    pub index: u32,
    pub id: String,
    pub summary: String,
    pub file: String,
    pub line: u32,
    pub axis_names: Vec<String>,
    pub axis_values: Vec<Vec<String>>,
    pub first_test: u32,
    pub case_count: u32,
    pub excluded_count: u32,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct RunSnapshot {
    pub location: String,
    pub case_groups: Vec<CaseGroupValue>,
    pub rows: Vec<TestRow>,
    pub summary: SummaryValue,
    pub error: Option<ErrorCode>,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct RunChanged {
    pub location: String,
    pub case_groups: Vec<CaseGroupValue>,
    pub rows: Vec<TestRow>,
    pub summary: SummaryValue,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct RunFailed {
    pub location: String,
    pub error: ErrorCode,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct FileGone {
    pub location: String,
}

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct ColumnsValue {
    pub columns: Vec<ColumnSetting>,
    pub place: SettingsKind,
}
