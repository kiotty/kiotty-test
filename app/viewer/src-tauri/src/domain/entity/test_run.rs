use super::error_code::ErrorCode;
use super::record::{
    ChangeCriteriaStatus, ChangeStatus, CriteriaStatus, DefineCriteria, DefinePreCondition,
    DefineStep, DefineTest, EndRun, INVALID_INDEX, Record, StepStatus, TestStatus,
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

fn define_test(run: &mut TestRun, definition: DefineTest) -> Option<Changed> {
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

fn define_pre_condition(run: &mut TestRun, definition: DefinePreCondition) -> Option<Changed> {
    let (index, test_index) = (definition.pre_condition_index, definition.test_index);
    at(&mut run.tests, test_index)?;
    let entry = PreConditionEntry { definition, status: CriteriaStatus::Pending };
    push_at(&mut run.pre_conditions, index, entry)?;
    at(&mut run.tests, test_index)?.pre_conditions.push(index);
    Some(Some(test_index))
}

fn define_step(run: &mut TestRun, definition: DefineStep) -> Option<Changed> {
    let (index, test_index) = (definition.step_index, definition.test_index);
    at(&mut run.tests, test_index)?;
    push_at(&mut run.steps, index, StepEntry { definition, status: StepStatus::ToDo })?;
    at(&mut run.tests, test_index)?.steps.push(index);
    Some(Some(test_index))
}

fn define_criteria(run: &mut TestRun, definition: DefineCriteria) -> Option<Changed> {
    let (index, test_index) = (definition.criteria_index, definition.test_index);
    at(&mut run.tests, test_index)?;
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
