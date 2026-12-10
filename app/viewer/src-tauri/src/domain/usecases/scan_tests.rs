use super::scan::scan_directory;
use crate::datalayer::datasource::fixture_support::{file_header, read_fixture, record};
use crate::datalayer::repository::mock_file_source::MockFileSource;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{DirectorySetting, Settings};
use crate::domain::entity::test_run::FileState;
use crate::domain::states::app_state::AppState;

fn state_with(names: &[&str]) -> AppState {
    let directories = names.iter().map(|name| DirectorySetting {
        location: Location(name.to_string()),
        display_name: name.to_string(),
        is_expanded: true,
    });
    AppState::new(Settings::with_directories(directories.collect()))
}

fn listed(state: &AppState, index: usize) -> Vec<(&str, FileState)> {
    let files = &state.directories[index].files;
    files.iter().map(|summary| (summary.entry.name.as_str(), summary.state)).collect()
}

fn end_run_record() -> Vec<u8> {
    let mut body = 2u32.to_le_bytes().to_vec();
    body.extend_from_slice(&[0u8; 12]);
    record(11, &body)
}

#[test]
fn ut54_scan_keeps_test_files_and_summarizes_only_changed_files() {
    let files = MockFileSource::default();
    files.write("X/passed.ktf", &read_fixture("passed.ktf"));
    files.write("X/running.ktf", &read_fixture("running.ktf"));
    files.write("X/x.ktf", &file_header(b"NOPE", 1, 8));
    files.write("X/empty.ktf", b"");
    let mut state = state_with(&["X", "Y"]);
    assert!(scan_directory(&mut state, &files, 0).is_changed);
    assert!(scan_directory(&mut state, &files, 1).is_changed);
    let expected = [
        ("empty.ktf", FileState::Unknown),
        ("passed.ktf", FileState::AllPassed),
        ("running.ktf", FileState::Running),
    ];
    assert_eq!(listed(&state, 0), expected);
    assert_eq!(state.directories[0].error, None);
    assert_eq!(state.directories[1].error, Some(ErrorCode::DirectoryNotFound));

    let opened = files.open_count();
    assert!(!scan_directory(&mut state, &files, 0).is_changed);
    assert_eq!(files.open_count(), opened);

    files.append("X/running.ktf", &end_run_record());
    assert!(scan_directory(&mut state, &files, 0).is_changed);
    assert_eq!(files.open_count(), opened + 1);
    assert_eq!(listed(&state, 0)[2], ("running.ktf", FileState::AllPassed));
}

#[test]
fn ut54_scan_lists_only_files_named_ktf() {
    let files = MockFileSource::default();
    let passed = read_fixture("passed.ktf");
    files.write("X/passed.ktf", &passed);
    files.write("X/upper.KTF", &passed);
    files.write("X/passed.bin", &passed);
    files.write("X/ktf", &passed);
    let mut state = state_with(&["X"]);
    scan_directory(&mut state, &files, 0);
    let names: Vec<_> = listed(&state, 0).into_iter().map(|(name, _)| name).collect();
    assert_eq!(names, ["passed.ktf", "upper.KTF"]);
    assert_eq!(files.open_count(), 2);
}
