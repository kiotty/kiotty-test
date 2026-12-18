use super::ipc_values::{
    CaseGroupValue, CriteriaRow, DirectoryValue, FileValue, PreConditionRow, RunSnapshot,
    ScenarioValue, StepRow, SummaryValue, TestRow, Tree,
};
use crate::core::indexed::select;
use crate::domain::entity::record::{DefineCaseGroup, INVALID_INDEX, Number};
use crate::domain::entity::test_run::{
    CriteriaEntry, PreConditionEntry, StepEntry, TestEntry, TestRun, criteria_state, file_state,
    pre_condition_state, scenario_state, step_state, summarize,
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
    let case_groups = case_groups_of(run);
    Some(RunSnapshot { location, case_groups, rows, summary: summary_value(run), error: active.error })
}

pub fn case_groups_of(run: &TestRun) -> Vec<CaseGroupValue> {
    run.case_groups.iter().map(case_group_value).collect()
}

fn case_group_value(group: &DefineCaseGroup) -> CaseGroupValue {
    CaseGroupValue {
        index: group.case_group_index,
        id: group.id.clone(),
        summary: group.summary.clone(),
        file: group.file.clone(),
        line: group.line,
        axis_names: group.axis_names.clone(),
        axis_values: group.axis_values.clone(),
        first_test: group.first_test_index,
        case_count: group.case_count,
        excluded_count: group.excluded_count,
    }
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

fn case_group_of(definition_index: u32) -> Option<u32> {
    (definition_index != INVALID_INDEX).then_some(definition_index)
}

fn axis_values_of(run: &TestRun, test: &TestEntry) -> Vec<u16> {
    let group = usize::try_from(test.definition.case_group_index).ok();
    let axis_count = group.and_then(|index| run.case_groups.get(index)).map_or(0, |group| group.axis_names.len());
    test.definition.axis_value_indices[..axis_count].to_vec()
}

fn scenario_of(run: &TestRun, test: &TestEntry, scenario_index: u32) -> Option<ScenarioValue> {
    let scenario = run.scenarios.get(usize::try_from(scenario_index).ok()?)?;
    Some(ScenarioValue {
        number: scenario.number,
        name: scenario.name.clone(),
        line: scenario.line,
        call_line: scenario.call_line,
        status: scenario_state(run, test, scenario_index),
    })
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
        case_group: case_group_of(definition.case_group_index),
        axis_values: axis_values_of(run, test),
        pre_conditions: select(&run.pre_conditions, &test.pre_conditions)
            .map(|entry| pre_condition_row(run, test, entry))
            .collect(),
        steps: select(&run.steps, &test.steps).map(|entry| step_row(run, test, entry)).collect(),
        criteria: select(&run.criteria, &test.criteria)
            .map(|entry| criteria_row(run, test, entry))
            .collect(),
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

fn pre_condition_row(run: &TestRun, test: &TestEntry, entry: &PreConditionEntry) -> PreConditionRow {
    let target = usize::try_from(entry.definition.target_test_index).ok();
    let target_test = target.and_then(|index| run.tests.get(index));
    PreConditionRow {
        number: number_of(&entry.definition.number),
        target_id: target_test.map(|target| target.definition.id.clone()).unwrap_or_default(),
        status: pre_condition_state(run, entry),
        scenario: scenario_of(run, test, entry.definition.scenario_index),
    }
}

fn step_row(run: &TestRun, test: &TestEntry, entry: &StepEntry) -> StepRow {
    StepRow {
        number: number_of(&entry.definition.number),
        description: entry.definition.description.clone(),
        line: entry.definition.line,
        status: step_state(run, entry),
        scenario: scenario_of(run, test, entry.definition.scenario_index),
    }
}

fn criteria_row(run: &TestRun, test: &TestEntry, entry: &CriteriaEntry) -> CriteriaRow {
    let result = &entry.result;
    CriteriaRow {
        number: number_of(&entry.definition.number),
        description: entry.definition.description.clone(),
        line: entry.definition.line,
        criteria_type: entry.definition.criteria_type,
        status: criteria_state(run, entry),
        actual: ipc_value(&result.actual),
        expected: ipc_value(&result.expected),
        expected2: ipc_value(&result.expected2),
        delta: ipc_value(&result.delta),
        scenario: scenario_of(run, test, entry.definition.scenario_index),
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
