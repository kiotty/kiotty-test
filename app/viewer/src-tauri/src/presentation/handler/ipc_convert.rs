use super::ipc_values::{
    CriteriaRow, DirectoryValue, FileValue, PreConditionRow, RunSnapshot, StepRow, SummaryValue,
    TestRow, Tree,
};
use crate::core::indexed::select;
use crate::domain::entity::record::Number;
use crate::domain::entity::test_run::{
    CriteriaEntry, PreConditionEntry, StepEntry, TestEntry, TestRun, file_state, summarize,
};
use crate::domain::states::app_state::{AppState, DirectoryState, FileSummary};

pub fn tree_of(state: &AppState) -> Tree {
    Tree { directories: state.directories.iter().map(directory_value).collect() }
}

fn directory_value(directory: &DirectoryState) -> DirectoryValue {
    DirectoryValue {
        location: directory.setting.location.0.clone(),
        display_name: directory.setting.display_name.clone(),
        is_expanded: directory.setting.is_expanded,
        error: directory.error,
        files: directory.files.iter().map(file_value).collect(),
    }
}

fn file_value(summary: &FileSummary) -> FileValue {
    FileValue {
        location: summary.entry.location.0.clone(),
        name: summary.entry.name.clone(),
        size: summary.entry.size,
        modified_milliseconds: summary.entry.modified_milliseconds,
        state: summary.state,
    }
}

pub fn snapshot_of(state: &AppState) -> Option<RunSnapshot> {
    let active = state.active.as_ref()?;
    let run = active.reader.run();
    let rows = run.tests.iter().map(|test| test_row(run, test)).collect();
    let location = active.location.0.clone();
    Some(RunSnapshot { location, rows, summary: summary_value(run), error: active.error })
}

pub fn rows_of(run: &TestRun, indexes: &[u32]) -> Vec<TestRow> {
    select(&run.tests, indexes).map(|test| test_row(run, test)).collect()
}

pub fn summary_value(run: &TestRun) -> SummaryValue {
    let summary = summarize(run);
    SummaryValue {
        total: summary.total,
        passed: summary.passed,
        failed: summary.failed,
        running: summary.running,
        not_run: summary.not_run,
        started_at_milliseconds: summary.started_at_milliseconds,
        is_ended: summary.is_ended,
        state: file_state(&summary),
    }
}

fn test_row(run: &TestRun, test: &TestEntry) -> TestRow {
    let definition = &test.definition;
    TestRow {
        index: definition.test_index,
        id: definition.id.clone(),
        summary: definition.summary.clone(),
        kind: definition.kind,
        suites: suites_of(run, definition.suite_mask),
        status: test.status,
        file: definition.file.clone(),
        line: definition.line,
        pre_conditions: select(&run.pre_conditions, &test.pre_conditions)
            .map(|entry| pre_condition_row(run, entry))
            .collect(),
        steps: select(&run.steps, &test.steps).map(step_row).collect(),
        criteria: select(&run.criteria, &test.criteria).map(criteria_row).collect(),
    }
}

fn suites_of(run: &TestRun, mask: u64) -> Vec<String> {
    let selected = run.suites.iter().enumerate().filter(|(index, _)| {
        u32::try_from(*index).ok().and_then(|bit| mask.checked_shr(bit)).unwrap_or(0) & 1 == 1
    });
    selected.map(|(_, name)| name.clone()).collect()
}

fn number_of(number: &Number) -> Vec<u32> {
    number.values.iter().take(usize::from(number.depth)).copied().collect()
}

fn pre_condition_row(run: &TestRun, entry: &PreConditionEntry) -> PreConditionRow {
    let target = usize::try_from(entry.definition.target_test_index).ok();
    let target_test = target.and_then(|index| run.tests.get(index));
    PreConditionRow {
        number: number_of(&entry.definition.number),
        target_id: target_test.map(|test| test.definition.id.clone()).unwrap_or_default(),
        status: entry.status,
    }
}

fn step_row(entry: &StepEntry) -> StepRow {
    StepRow {
        number: number_of(&entry.definition.number),
        description: entry.definition.description.clone(),
        line: entry.definition.line,
        status: entry.status,
    }
}

fn criteria_row(entry: &CriteriaEntry) -> CriteriaRow {
    let result = &entry.result;
    CriteriaRow {
        number: number_of(&entry.definition.number),
        description: entry.definition.description.clone(),
        line: entry.definition.line,
        criteria_type: entry.definition.criteria_type,
        status: result.status,
        actual: ipc_value(&result.actual),
        expected: ipc_value(&result.expected),
        expected2: ipc_value(&result.expected2),
        delta: ipc_value(&result.delta),
    }
}

/// Bytes of one value sent over IPC (DSN-58). The frontend accepts strings up to 65536 and a table cell
/// shows far less; the whole value stays in the test file.
pub const MAX_IPC_VALUE_BYTES: usize = 4096;

/// Cuts a value longer than `MAX_IPC_VALUE_BYTES` at a UTF-8 character boundary and appends `...`.
pub fn ipc_value(value: &str) -> String {
    if value.len() <= MAX_IPC_VALUE_BYTES {
        return value.to_string();
    }
    let mut end = MAX_IPC_VALUE_BYTES;
    while !value.is_char_boundary(end) {
        end -= 1;
    }
    format!("{}...", &value[..end])
}
