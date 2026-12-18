use super::error_code::ErrorCode;
use super::record::{
    ChangeCriteriaStatus, ChangeStatus, CriteriaStatus, DefineCaseGroup, DefineCriteria,
    DefinePreCondition, DefineScenario, DefineStep, DefineTest, EndRun, INVALID_INDEX, INVALID_ROW,
    Record, StepStatus, TestStatus,
};
use serde::Serialize;

pub type Changed = Option<u32>;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TestEntry {
    pub definition: DefineTest,
    pub status: TestStatus,
    pub pre_conditions: Vec<u32>,
    pub steps: Vec<u32>,
    pub criteria: Vec<u32>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PreConditionEntry {
    pub definition: DefinePreCondition,
    pub status: CriteriaStatus,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct StepEntry {
    pub definition: DefineStep,
    pub status: StepStatus,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CriteriaEntry {
    pub definition: DefineCriteria,
    pub result: ChangeCriteriaStatus,
}

#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct TestRun {
    pub started_at_milliseconds: Option<u64>,
    pub suites: Vec<String>,
    pub tests: Vec<TestEntry>,
    pub pre_conditions: Vec<PreConditionEntry>,
    pub steps: Vec<StepEntry>,
    pub criteria: Vec<CriteriaEntry>,
    pub case_groups: Vec<DefineCaseGroup>,
    pub scenarios: Vec<DefineScenario>,
    pub ended: Option<EndRun>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RunSummary {
    pub total: u32,
    pub passed: u32,
    pub failed: u32,
    pub running: u32,
    pub not_run: u32,
    pub started_at_milliseconds: Option<u64>,
    pub is_ended: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum FileState {
    Running,
    HasFailure,
    AllPassed,
    Unknown,
}

pub fn apply(run: &mut TestRun, record: Record, offset: u64) -> Result<Changed, ErrorCode> {
    apply_record(run, record).ok_or(ErrorCode::CorruptedRecord { offset })
}

fn apply_record(run: &mut TestRun, record: Record) -> Option<Changed> {
    match record {
        Record::BeginRun(begin) => {
            run.started_at_milliseconds = Some(begin.started_at_milliseconds);
            Some(None)
        }
        Record::DefineSuite(suite) => {
            push_at(&mut run.suites, suite.suite_index, suite.name).map(|_| None)
        }
        Record::DefineTest(test) => define_test(run, test),
        Record::DefinePreCondition(pre_condition) => define_pre_condition(run, pre_condition),
        Record::DefineStep(step) => define_step(run, step),
        Record::DefineCriteria(criteria) => define_criteria(run, criteria),
        Record::ChangeTestStatus(change) => change_test(run, change),
        Record::ChangePreConditionStatus(change) => change_pre_condition(run, change),
        Record::ChangeStepStatus(change) => change_step(run, change),
        Record::ChangeCriteriaStatus(change) => change_criteria(run, change),
        Record::EndRun(end) => {
            run.ended = Some(end);
            Some(None)
        }
        Record::DefineCaseGroup(group) => {
            push_at(&mut run.case_groups, group.case_group_index, group).map(|_| None)
        }
        Record::DefineScenario(scenario) => define_scenario(run, scenario),
        Record::Unknown { .. } => Some(None),
    }
}

fn push_at<Value>(values: &mut Vec<Value>, index: u32, value: Value) -> Option<()> {
    if usize::try_from(index).ok()? != values.len() {
        return None;
    }
    values.push(value);
    Some(())
}

fn at<Value>(values: &mut [Value], index: u32) -> Option<&mut Value> {
    values.get_mut(usize::try_from(index).ok()?)
}

// CR-017: a case points at a group defined before it, and each axis value at a row of that axis (DSN-68).
fn is_valid_case(run: &TestRun, definition: &DefineTest) -> bool {
    let rows = &definition.axis_value_indices;
    if definition.case_group_index == INVALID_INDEX {
        return rows.iter().all(|&row| row == INVALID_ROW);
    }
    let Some(group) = usize::try_from(definition.case_group_index)
        .ok()
        .and_then(|index| run.case_groups.get(index))
    else {
        return false;
    };
    rows.iter().enumerate().all(|(axis, &row)| match group.axis_values.get(axis) {
        Some(values) => usize::from(row) < values.len(),
        None => row == INVALID_ROW,
    })
}

fn define_test(run: &mut TestRun, definition: DefineTest) -> Option<Changed> {
    if !is_valid_case(run, &definition) {
        return None;
    }
    let index = definition.test_index;
    let entry = TestEntry {
        definition,
        status: TestStatus::NotRun,
        pre_conditions: Vec::new(),
        steps: Vec::new(),
        criteria: Vec::new(),
    };
    push_at(&mut run.tests, index, entry)?;
    Some(Some(index))
}

fn define_scenario(run: &mut TestRun, definition: DefineScenario) -> Option<Changed> {
    let test_index = definition.test_index;
    at(&mut run.tests, test_index)?;
    push_at(&mut run.scenarios, definition.scenario_index, definition)?;
    Some(Some(test_index))
}

// An item inside a scenario points at a scenario of its own test.
fn is_valid_scenario(run: &TestRun, scenario_index: u32, test_index: u32) -> bool {
    if scenario_index == INVALID_INDEX {
        return true;
    }
    let scenario = usize::try_from(scenario_index).ok().and_then(|index| run.scenarios.get(index));
    scenario.is_some_and(|scenario| scenario.test_index == test_index)
}

fn define_pre_condition(run: &mut TestRun, definition: DefinePreCondition) -> Option<Changed> {
    let (index, test_index) = (definition.pre_condition_index, definition.test_index);
    at(&mut run.tests, test_index)?;
    if !is_valid_scenario(run, definition.scenario_index, test_index) {
        return None;
    }
    let entry = PreConditionEntry { definition, status: CriteriaStatus::Pending };
    push_at(&mut run.pre_conditions, index, entry)?;
    at(&mut run.tests, test_index)?.pre_conditions.push(index);
    Some(Some(test_index))
}

fn define_step(run: &mut TestRun, definition: DefineStep) -> Option<Changed> {
    let (index, test_index) = (definition.step_index, definition.test_index);
    at(&mut run.tests, test_index)?;
    if !is_valid_scenario(run, definition.scenario_index, test_index) {
        return None;
    }
    push_at(&mut run.steps, index, StepEntry { definition, status: StepStatus::ToDo })?;
    at(&mut run.tests, test_index)?.steps.push(index);
    Some(Some(test_index))
}

fn define_criteria(run: &mut TestRun, definition: DefineCriteria) -> Option<Changed> {
    let (index, test_index) = (definition.criteria_index, definition.test_index);
    at(&mut run.tests, test_index)?;
    if !is_valid_scenario(run, definition.scenario_index, test_index) {
        return None;
    }
    let result = ChangeCriteriaStatus {
        criteria_index: index,
        step_index: INVALID_INDEX,
        status: CriteriaStatus::Pending,
        actual: String::new(),
        expected: String::new(),
        expected2: String::new(),
        delta: String::new(),
    };
    push_at(&mut run.criteria, index, CriteriaEntry { definition, result })?;
    at(&mut run.tests, test_index)?.criteria.push(index);
    Some(Some(test_index))
}

fn change_test(run: &mut TestRun, change: ChangeStatus<TestStatus>) -> Option<Changed> {
    at(&mut run.tests, change.index)?.status = change.status;
    Some(Some(change.index))
}

fn change_pre_condition(
    run: &mut TestRun,
    change: ChangeStatus<CriteriaStatus>,
) -> Option<Changed> {
    let entry = at(&mut run.pre_conditions, change.index)?;
    entry.status = change.status;
    Some(Some(entry.definition.test_index))
}

fn change_step(run: &mut TestRun, change: ChangeStatus<StepStatus>) -> Option<Changed> {
    let entry = at(&mut run.steps, change.index)?;
    entry.status = change.status;
    Some(Some(entry.definition.test_index))
}

fn change_criteria(run: &mut TestRun, change: ChangeCriteriaStatus) -> Option<Changed> {
    let test_index = at(&mut run.criteria, change.criteria_index)?.definition.test_index;
    if change.step_index != INVALID_INDEX {
        let step = at(&mut run.steps, change.step_index)?;
        if change.status == CriteriaStatus::Fail {
            step.status = StepStatus::Fail;
        }
    }
    let index = change.criteria_index;
    at(&mut run.criteria, index)?.result = change;
    Some(Some(test_index))
}

fn pick<'a, Value>(values: &'a [Value], indexes: &'a [u32]) -> impl Iterator<Item = &'a Value> {
    indexes.iter().filter_map(|index| values.get(usize::try_from(*index).ok()?))
}

fn is_passed(run: &TestRun, test_index: u32) -> bool {
    let test = usize::try_from(test_index).ok().and_then(|index| run.tests.get(index));
    test.is_some_and(|test| test.status == TestStatus::Success)
}

/// CR-017 (DSN-68, UI-714): a step that a passed test never started is not applicable, unlike a step a
/// failed test never reached.
pub fn step_state(run: &TestRun, entry: &StepEntry) -> StepStatus {
    if entry.status == StepStatus::ToDo && is_passed(run, entry.definition.test_index) {
        return StepStatus::NotApplicable;
    }
    entry.status
}

pub fn criteria_state(run: &TestRun, entry: &CriteriaEntry) -> CriteriaStatus {
    let status = entry.result.status;
    if status == CriteriaStatus::Pending && is_passed(run, entry.definition.test_index) {
        return CriteriaStatus::NotApplicable;
    }
    status
}

pub fn pre_condition_state(run: &TestRun, entry: &PreConditionEntry) -> CriteriaStatus {
    if entry.status == CriteriaStatus::Pending && is_passed(run, entry.definition.test_index) {
        return CriteriaStatus::NotApplicable;
    }
    entry.status
}

fn as_step_status(status: CriteriaStatus) -> StepStatus {
    match status {
        CriteriaStatus::Pending => StepStatus::ToDo,
        CriteriaStatus::Success => StepStatus::Success,
        CriteriaStatus::Fail => StepStatus::Fail,
        CriteriaStatus::NotApplicable => StepStatus::NotApplicable,
    }
}

/// The scenario header line: failed > running > all passed > all not applicable > not run (DSN-68).
pub fn scenario_state(run: &TestRun, test: &TestEntry, scenario_index: u32) -> StepStatus {
    let inside = |index: u32| index == scenario_index;
    let mut states: Vec<StepStatus> = Vec::new();
    let steps = pick(&run.steps, &test.steps).filter(|entry| inside(entry.definition.scenario_index));
    states.extend(steps.map(|entry| step_state(run, entry)));
    let criteria =
        pick(&run.criteria, &test.criteria).filter(|entry| inside(entry.definition.scenario_index));
    states.extend(criteria.map(|entry| as_step_status(criteria_state(run, entry))));
    let pre_conditions = pick(&run.pre_conditions, &test.pre_conditions)
        .filter(|entry| inside(entry.definition.scenario_index));
    states.extend(pre_conditions.map(|entry| as_step_status(pre_condition_state(run, entry))));
    let has = |status: StepStatus| states.contains(&status);
    if has(StepStatus::Fail) {
        StepStatus::Fail
    } else if has(StepStatus::Doing) {
        StepStatus::Doing
    } else if !states.is_empty() && states.iter().all(|&state| state == StepStatus::NotApplicable) {
        StepStatus::NotApplicable
    } else if has(StepStatus::Success) && !has(StepStatus::ToDo) {
        StepStatus::Success
    } else {
        StepStatus::ToDo
    }
}

pub fn summarize(run: &TestRun) -> RunSummary {
    let count = |status: TestStatus| {
        let found = run.tests.iter().filter(|test| test.status == status).count();
        u32::try_from(found).unwrap_or(u32::MAX)
    };
    RunSummary {
        total: u32::try_from(run.tests.len()).unwrap_or(u32::MAX),
        passed: count(TestStatus::Success),
        failed: count(TestStatus::Fail),
        running: count(TestStatus::Running),
        not_run: count(TestStatus::NotRun),
        started_at_milliseconds: run.started_at_milliseconds,
        is_ended: run.ended.is_some(),
    }
}

pub fn file_state(summary: &RunSummary) -> FileState {
    if summary.failed > 0 {
        FileState::HasFailure
    } else if summary.is_ended {
        FileState::AllPassed
    } else if summary.total > 0 {
        FileState::Running
    } else {
        FileState::Unknown
    }
}
