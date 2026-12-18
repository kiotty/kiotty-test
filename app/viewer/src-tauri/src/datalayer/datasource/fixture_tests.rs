use super::fixture_support::{
    define_test_body, file_header, number_text, read_fixture, read_fixture_text, record,
};
use super::record_parser::{parse_file_header, parse_record};
use super::test_reader::TestReader;
use crate::domain::entity::record::{
    CriteriaStatus, CriteriaType, Parsed, Record, StepStatus, TestKind, TestStatus,
};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::test_run::{
    StepEntry, TestEntry, TestRun, criteria_state, scenario_state, step_state, summarize,
};
use crate::domain::repository::run_reader::RunReader;
use std::collections::BTreeSet;

const FIXTURES: [&str; 6] = ["passed", "failed", "running", "suites", "kept", "cases"];
const TYPE_NAMES: [&str; 14] = [
    "IS_TRUE",
    "IS_FALSE",
    "IS_EQUAL",
    "IS_NOT_EQUAL",
    "IS_LARGER_THAN",
    "IS_SMALLER_THAN",
    "IS_NO_LESS_THAN",
    "IS_NO_MORE_THAN",
    "IN_OPEN_RANGE",
    "IN_CLOSED_RANGE",
    "IN_HALF_OPEN_RANGE",
    "IN_HALF_CLOSED_RANGE",
    "IS_NEAR",
    "IS_STRICTLY_NEAR",
];

fn read_records(bytes: &[u8]) -> Vec<Record> {
    let Ok(Parsed::Complete(header, mut position)) = parse_file_header(bytes) else {
        panic!("the fixture has a header");
    };
    assert_eq!(header.format_version, 2);
    let mut records = Vec::new();
    while position < bytes.len() {
        let offset = u64::try_from(position).unwrap();
        let Ok(Parsed::Complete(record, length)) = parse_record(&bytes[position..], offset, header.format_version) else {
            panic!("record at {position} is complete");
        };
        records.push(record);
        position += length;
    }
    records
}

fn read_run(name: &str) -> TestRun {
    let mut reader = TestReader::new();
    reader.feed(&read_fixture(&format!("{name}.ktf"))).expect("the fixture is valid");
    reader.run().clone()
}

fn count_lines(list: &str, prefix: &str) -> usize {
    list.lines().filter(|line| line.starts_with(prefix)).count()
}

fn list_prefix(record: &Record) -> Option<&'static str> {
    match record {
        Record::DefineTest(_) => Some("TEST "),
        Record::DefinePreCondition(_) => Some("  PRE "),
        Record::DefineStep(_) => Some("  STEP "),
        Record::DefineCriteria(_) => Some("  CRITERIA "),
        Record::DefineSuite(_) => Some("SUITE "),
        Record::DefineCaseGroup(_) => Some("CASES "),
        Record::DefineScenario(_) => Some("  SCENARIO "),
        _ => None,
    }
}

#[test]
fn ut43_viewer_parser_reads_every_fixture_written_by_the_header() {
    for name in FIXTURES {
        let records = read_records(&read_fixture(&format!("{name}.ktf")));
        let list = read_fixture_text(&format!("{name}.list.txt"));
        assert!(!records.iter().any(|record| matches!(record, Record::Unknown { .. })));
        for prefix in ["TEST ", "  PRE ", "  STEP ", "  CRITERIA ", "SUITE ", "CASES ", "  SCENARIO "] {
            let defined = records.iter().filter(|r| list_prefix(r) == Some(prefix)).count();
            assert_eq!(count_lines(&list, prefix), defined, "{name} {prefix}");
        }
        let is_ended = matches!(records.last(), Some(Record::EndRun(_)));
        assert_eq!(is_ended, name != "running", "{name}");
    }
}

struct Report {
    totals: (u32, u32, u32),
    failed_tests: BTreeSet<String>,
    failed_items: BTreeSet<String>,
}

fn words_before_quote(line: &str) -> Vec<&str> {
    let head = line.split('"').next().unwrap_or("");
    head.split_whitespace().collect()
}

fn read_totals(line: &str) -> (u32, u32, u32) {
    let values: Vec<u32> = line
        .split_whitespace()
        .filter_map(|word| word.split_once('=').and_then(|(_, value)| value.parse().ok()))
        .collect();
    (values[0], values[1], values[2])
}

fn item_key(words: &[&str]) -> Option<String> {
    match *words.first()? {
        "PRE" | "STEP" => Some(words[..2].join(" ")),
        "CRITERIA" => Some(words.join(" ")),
        _ => None,
    }
}

fn read_report(name: &str) -> Report {
    let text = read_fixture_text(&format!("{name}.report.txt"));
    let mut report =
        Report { totals: (0, 0, 0), failed_tests: BTreeSet::new(), failed_items: BTreeSet::new() };
    let mut test = String::new();
    for line in text.lines() {
        let words = words_before_quote(line);
        match words.first().copied() {
            Some("RESULT") => report.totals = read_totals(line),
            Some("FAIL") => {
                test = words[1..].join(" ");
                report.failed_tests.insert(test.clone());
            }
            _ => report.failed_items.extend(item_key(&words).map(|item| format!("{test}|{item}"))),
        }
    }
    report
}

fn test_key(run: &TestRun, test_index: u32) -> String {
    let test = &run.tests[usize::try_from(test_index).unwrap()].definition;
    match test.kind {
        TestKind::Test => test.id.clone(),
        TestKind::PostCondition => format!("{} POST", test.id),
    }
}

fn model_failed_items(run: &TestRun) -> BTreeSet<String> {
    let mut items = BTreeSet::new();
    for pre in run.pre_conditions.iter().filter(|p| p.status == CriteriaStatus::Fail) {
        let number = number_text(&pre.definition.number.values, pre.definition.number.depth);
        items.insert(format!("{}|PRE {number}", test_key(run, pre.definition.test_index)));
    }
    for step in run.steps.iter().filter(|s| s.status == StepStatus::Fail) {
        let number = number_text(&step.definition.number.values, step.definition.number.depth);
        items.insert(format!("{}|STEP {number}", test_key(run, step.definition.test_index)));
    }
    for criteria in run.criteria.iter().filter(|c| c.result.status == CriteriaStatus::Fail) {
        let definition = &criteria.definition;
        let number = number_text(&definition.number.values, definition.number.depth);
        let type_name = TYPE_NAMES[definition.criteria_type as usize];
        let test = test_key(run, definition.test_index);
        items.insert(format!("{test}|CRITERIA {number} {type_name}"));
    }
    items
}

#[test]
fn ut44_run_model_matches_the_report_of_the_same_run() {
    for name in ["passed", "failed", "cases"] {
        let run = read_run(name);
        let report = read_report(name);
        let summary = summarize(&run);
        let ended = run.ended.expect("the run ended");
        assert_eq!((summary.total, summary.passed, summary.failed), report.totals, "{name}");
        assert_eq!((ended.passed_count, ended.failed_count), (summary.passed, summary.failed));
        assert!(summary.is_ended);
        let failed: BTreeSet<String> = (0..summary.total)
            .filter(|&index| run.tests[usize::try_from(index).unwrap()].status == TestStatus::Fail)
            .map(|index| test_key(&run, index))
            .collect();
        assert_eq!(failed, report.failed_tests, "{name}");
        assert_eq!(model_failed_items(&run), report.failed_items, "{name}");
        let finished = [TestStatus::Success, TestStatus::Fail];
        assert!(run.tests.iter().all(|test| finished.contains(&test.status)), "{name}");
    }
    let run = read_run("failed");
    let posts = run.tests.iter().filter(|t| t.definition.kind == TestKind::PostCondition);
    let posts: Vec<&str> = posts.map(|t| t.definition.id.as_str()).collect();
    assert_eq!(posts, ["FX_GOOD_BASE"]);
}

fn failed_values(run: &TestRun, test_id: &str) -> ([String; 4], StepStatus, CriteriaType) {
    let test = run.tests.iter().find(|t| t.definition.id == test_id).expect("test exists");
    let failed = test.criteria.iter().map(|&i| &run.criteria[usize::try_from(i).unwrap()]);
    let criteria = failed.filter(|c| c.result.status == CriteriaStatus::Fail).last().unwrap();
    let result = &criteria.result;
    let step = &run.steps[usize::try_from(result.step_index).unwrap()];
    let values = [&result.actual, &result.expected, &result.expected2, &result.delta];
    let criteria_type = criteria.definition.criteria_type;
    (values.map(String::clone), step.status, criteria_type)
}

#[test]
fn ut45_failed_criteria_fails_its_step_and_keeps_four_value_strings() {
    let run = read_run("failed");
    let expectations = [
        ("FX_FAIL_EQUAL", ["3", "4", "", ""], CriteriaType::IsEqual),
        ("FX_FAIL_CLOSED", ["5", "1", "3", ""], CriteriaType::InClosedRange),
        ("FX_FAIL_NEAR", ["1.5", "1", "", "0.25"], CriteriaType::IsNear),
    ];
    for (test_id, expected, expected_type) in expectations {
        let (values, step_status, criteria_type) = failed_values(&run, test_id);
        assert_eq!(criteria_type, expected_type, "{test_id}");
        assert_eq!(values, expected.map(String::from), "{test_id}");
        assert_eq!(step_status, StepStatus::Fail, "{test_id}");
    }
    let passed = run.criteria.iter().filter(|c| c.result.status == CriteriaStatus::Success);
    for criteria in passed {
        let result = &criteria.result;
        assert!(result.actual.is_empty() && result.expected.is_empty());
        assert!(result.expected2.is_empty() && result.delta.is_empty());
    }
}

#[test]
fn ut45_kept_values_stay_on_a_passed_criteria() {
    let run = read_run("kept");
    let test = run.tests.iter().find(|t| t.definition.id == "FX_KEPT_PASS").expect("test exists");
    let criteria = &run.criteria[usize::try_from(test.criteria[0]).unwrap()];
    let result = &criteria.result;
    assert_eq!(result.status, CriteriaStatus::Success);
    assert_eq!(criteria.definition.criteria_type, CriteriaType::IsNoMoreThan);
    let values = [&result.actual, &result.expected, &result.expected2, &result.delta];
    assert_eq!(values.map(String::clone), ["12", "20", "", ""].map(String::from));
    let step = &run.steps[usize::try_from(result.step_index).unwrap()];
    assert_eq!(step.status, StepStatus::Success);
    let test = run.tests.iter().find(|t| t.definition.id == "FX_KEPT_FAIL").expect("test exists");
    let failed = &run.criteria[usize::try_from(test.criteria[0]).unwrap()].result;
    assert_eq!(failed.status, CriteriaStatus::Fail);
    assert_eq!((failed.actual.as_str(), failed.expected.as_str()), ("3", "4"));
}

fn find_test<'a>(run: &'a TestRun, id: &str) -> &'a TestEntry {
    run.tests.iter().find(|test| test.definition.id == id).expect("test exists")
}

fn step_states(run: &TestRun, test: &TestEntry) -> Vec<(String, StepStatus)> {
    let steps = test.steps.iter().map(|&index| &run.steps[usize::try_from(index).unwrap()]);
    let number = |step: &StepEntry| number_text(&step.definition.number.values, step.definition.number.depth);
    steps.map(|step| (number(step), step_state(run, step))).collect()
}

fn scenario_states(run: &TestRun, test: &TestEntry) -> Vec<(u32, String, StepStatus)> {
    let own = run.scenarios.iter().filter(|s| s.test_index == test.definition.test_index);
    own.map(|s| (s.number, s.name.clone(), scenario_state(run, test, s.scenario_index))).collect()
}

#[test]
fn ut92_run_model_keeps_case_groups_scenarios_and_not_applicable_lines() {
    let run = read_run("cases");
    let names: Vec<&str> = run.case_groups.iter().map(|group| group.id.as_str()).collect();
    assert_eq!(names, ["FX_CASES_FILE", "FX_CASES_CODE"]);
    let file = &run.case_groups[0];
    assert_eq!(file.axis_names, ["SIZES", "MODES"]);
    assert_eq!(file.axis_values, [vec!["EMPTY", "SMALL", "LARGE"], vec!["READ", "WRITE", "APPEND"]]);
    assert_eq!((file.case_count, file.excluded_count, file.first_test_index), (8, 1, 0));
    assert_eq!(run.case_groups[1].first_test_index, 8);

    let passed = find_test(&run, "FX_CASES_FILE[SMALL,READ]");
    assert_eq!(passed.status, TestStatus::Success);
    assert_eq!(passed.definition.case_group_index, 0);
    assert_eq!(passed.definition.axis_value_indices, [1, 0, u16::MAX, u16::MAX]);
    let expected = [
        ("1.1", StepStatus::Success),
        ("2.1", StepStatus::NotApplicable),
        ("3.1", StepStatus::Success),
    ];
    assert_eq!(step_states(&run, passed), expected.map(|(n, s)| (n.to_string(), s)));
    let criteria = passed.criteria.iter().map(|&i| &run.criteria[usize::try_from(i).unwrap()]);
    let states: Vec<CriteriaStatus> = criteria.map(|c| criteria_state(&run, c)).collect();
    assert_eq!(states, [CriteriaStatus::Success, CriteriaStatus::NotApplicable, CriteriaStatus::Success]);
    let scenarios = [
        (1, "OpenFile", StepStatus::Success),
        (2, "WriteBlock", StepStatus::NotApplicable),
        (3, "CloseFile", StepStatus::Success),
    ];
    assert_eq!(scenario_states(&run, passed), scenarios.map(|(n, name, s)| (n, name.to_string(), s)));
    for step in passed.steps.iter().map(|&i| &run.steps[usize::try_from(i).unwrap()]) {
        let scenario = &run.scenarios[usize::try_from(step.definition.scenario_index).unwrap()];
        assert_eq!(scenario.number, step.definition.number.values[0]);
    }

    let failed = find_test(&run, "FX_CASES_FILE[EMPTY,READ]");
    assert_eq!(failed.status, TestStatus::Fail);
    let expected = [("1.1", StepStatus::Fail), ("2.1", StepStatus::ToDo), ("3.1", StepStatus::ToDo)];
    assert_eq!(step_states(&run, failed), expected.map(|(n, s)| (n.to_string(), s)));
    let states: Vec<StepStatus> = scenario_states(&run, failed).into_iter().map(|(_, _, s)| s).collect();
    assert_eq!(states, [StepStatus::Fail, StepStatus::ToDo, StepStatus::ToDo]);

    let plain = find_test(&run, "FX_CASES_PLAIN");
    assert_eq!(plain.definition.case_group_index, u32::MAX);
    let calls: Vec<(u32, String)> = scenario_states(&run, plain).into_iter().map(|(n, name, _)| (n, name)).collect();
    assert_eq!(calls, [(1, "OpenFile".to_string()), (2, "OpenFile".to_string())]);
}

#[test]
fn ut92_a_case_of_a_missing_group_is_corrupted() {
    let mut body = define_test_body(0, b"ID[A]", b"");
    body.splice(24..24, [0u8; 16]);
    let mut bytes = file_header(b"KTEV", 2, 8);
    bytes.extend(record(2, &body));
    let mut reader = TestReader::new();
    assert_eq!(reader.feed(&bytes), Err(ErrorCode::CorruptedRecord { offset: 8 }));
}
