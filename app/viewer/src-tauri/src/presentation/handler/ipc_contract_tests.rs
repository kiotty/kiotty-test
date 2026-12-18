use super::column_handler::load_columns;
use super::directory_handler::load_tree;
use super::file_handler::activate_file;
use super::flow_support::{RecordingSink, start_context, store_with};
use super::ipc_values::{AddValue, FileGone, RunChanged, RunFailed, RunSnapshot};
use super::signal_handler::scan_directories;
use crate::datalayer::datasource::fixture_support::read_fixture;
use crate::datalayer::repository::mock_file_source::MockFileSource;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use serde::Serialize;
use serde_json::Value;
use std::path::PathBuf;

const UPDATE_VARIABLE: &str = "KIOTTY_UPDATE_IPC_CONTRACT";

fn contract_directory() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../fixtures/ipc")
}

fn check_contract(name: &str, value: &impl Serialize) {
    let path = contract_directory().join(format!("{name}.json"));
    let made = serde_json::to_value(value).unwrap();
    if std::env::var_os(UPDATE_VARIABLE).is_some() {
        std::fs::create_dir_all(contract_directory()).unwrap();
        let text = serde_json::to_string_pretty(&made).unwrap() + "\n";
        std::fs::write(&path, text).unwrap();
        return;
    }
    let text = std::fs::read_to_string(&path)
        .unwrap_or_else(|_| panic!("missing {}; run with {UPDATE_VARIABLE}=1", path.display()));
    let stored: Value = serde_json::from_str(&text).unwrap();
    assert_eq!(made, stored, "{name}.json differs from the backend values");
}

fn failed_snapshot() -> RunSnapshot {
    fixture_snapshot("failed")
}

fn fixture_snapshot(name: &str) -> RunSnapshot {
    let files = MockFileSource::default();
    let location = format!("fixtures/{name}.ktf");
    files.write(&location, &read_fixture(&format!("{name}.ktf")));
    let context = start_context(&files, &store_with(&[]));
    let mut snapshot = activate_file(&context, Location(location)).unwrap();
    snapshot.summary.started_at_milliseconds = Some(0);
    for row in &mut snapshot.rows {
        let name = row.file.rsplit(['/', '\\']).next().unwrap_or_default();
        row.file = name.to_string();
    }
    for group in &mut snapshot.case_groups {
        let name = group.file.rsplit(['/', '\\']).next().unwrap_or_default();
        group.file = name.to_string();
    }
    snapshot
}

#[test]
fn ut56_ipc_values_match_the_contract_files() {
    let snapshot = failed_snapshot();
    check_contract("run_snapshot", &snapshot);
    check_contract("run_snapshot_kept", &fixture_snapshot("kept"));
    let cases = fixture_snapshot("cases");
    check_contract("run_snapshot_cases", &cases);
    let changed = RunChanged {
        location: cases.location.clone(),
        case_groups: cases.case_groups.clone(),
        rows: [cases.rows[0].clone(), cases.rows[3].clone()].to_vec(),
        summary: cases.summary.clone(),
    };
    check_contract("run_changed", &changed);
    let error = ErrorCode::CorruptedRecord { offset: 200 };
    check_contract("run_failed", &RunFailed { location: snapshot.location.clone(), error });
    check_contract("file_gone", &FileGone { location: snapshot.location.clone() });
    let added =
        [AddValue::Added { index: 2 }, AddValue::Duplicate { index: 0 }, AddValue::Cancelled];
    check_contract("add_result", &added);
    let empty = start_context(&MockFileSource::default(), &store_with(&[]));
    check_contract("columns_result", &load_columns(&empty));

    let files = MockFileSource::default();
    files.write("fixtures/failed.ktf", &read_fixture("failed.ktf"));
    files.write("fixtures/passed.ktf", &read_fixture("passed.ktf"));
    let context = start_context(&files, &store_with(&[("fixtures", true), ("gone", false)]));
    scan_directories(&context, &RecordingSink::default(), None);
    let mut tree = load_tree(&context);
    for file in tree.directories.iter_mut().flat_map(|directory| directory.files.iter_mut()) {
        file.size = 0;
    }
    check_contract("tree", &tree);
}

#[test]
fn ut56_a_long_value_is_cut_at_a_character_boundary_for_ipc() {
    let korean = "가".repeat(5000 / 3 + 1);
    assert!(korean.len() >= 5000);
    let sent = super::ipc_convert::ipc_value(&korean);
    let kept = sent.strip_suffix("...").expect("the cut value ends with ...");
    assert!(kept.len() <= super::ipc_convert::MAX_IPC_VALUE_BYTES);
    assert!(kept.chars().all(|character| character == '가'));
    assert_eq!(kept.len() % 3, 0);
    let short = "가".repeat(10);
    assert_eq!(super::ipc_convert::ipc_value(&short), short);
}
