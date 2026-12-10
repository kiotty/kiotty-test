use super::files::delete_file;
use super::scan::scan_directory;
use super::watch::{ActiveChange, activate_file, read_active};
use crate::datalayer::datasource::fixture_support::read_fixture;
use crate::datalayer::datasource::test_reader::TestReader;
use crate::datalayer::repository::mock_file_source::MockFileSource;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{DirectorySetting, Settings};
use crate::domain::repository::run_reader::RunReader;
use crate::domain::states::app_state::AppState;

fn location(text: &str) -> Location {
    Location(text.to_string())
}

fn active_name(state: &AppState) -> Option<&str> {
    state.active.as_ref().map(|active| active.location.0.as_str())
}

fn file_names(state: &AppState) -> Vec<&str> {
    state.directories[0].files.iter().map(|summary| summary.entry.name.as_str()).collect()
}

fn prepared(first_half: &[u8]) -> (MockFileSource, AppState) {
    let files = MockFileSource::default();
    files.write("D/A.ktf", first_half);
    files.write("D/B.ktf", first_half);
    let setting = DirectorySetting {
        location: location("D"),
        display_name: "D".to_string(),
        is_expanded: true,
    };
    (files, AppState::new(Settings::with_directories(vec![setting])))
}

#[test]
fn ut55_only_the_active_file_is_read_and_delete_releases_it() {
    let bytes = read_fixture("failed.ktf");
    let half = bytes.len() / 2;
    let (files, mut state) = prepared(&bytes[..half]);
    activate_file(&mut state, &files, &location("D/A.ktf")).unwrap();
    files.append("D/A.ktf", &bytes[half..]);
    files.append("D/B.ktf", &bytes[half..]);
    let mut reference = TestReader::new();
    reference.feed(&bytes[..half]).unwrap();
    let expected = reference.feed(&bytes[half..]).unwrap();
    assert_eq!(read_active(&mut state), Ok(ActiveChange::Rows(expected)));
    assert_eq!(files.read_bytes("D/B.ktf"), 0);

    activate_file(&mut state, &files, &location("D/B.ktf")).unwrap();
    assert_eq!(active_name(&state), Some("D/B.ktf"));
    assert_eq!(state.active.as_ref().unwrap().reader.run(), reference.run());
    assert_eq!(files.read_bytes("D/B.ktf"), bytes.len());

    scan_directory(&mut state, &files, 0);
    delete_file(&mut state, &files, &location("D/B.ktf")).unwrap();
    assert_eq!(active_name(&state), None);
    assert_eq!(file_names(&state), ["A.ktf"]);
}
