use super::directories::{
    AddResult, add_directory, move_directory, remove_directory, set_expanded,
};
use super::scan::scan_directory;
use super::watch::activate_file;
use crate::datalayer::datasource::fixture_support::read_fixture;
use crate::datalayer::repository::memory_settings_store::MemorySettingsStore;
use crate::datalayer::repository::mock_file_source::MockFileSource;
use crate::domain::entity::file_entry::{Location, PickedDirectory};
use crate::domain::entity::settings::{DirectorySetting, Expansion, Settings};
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::{AppState, settings_of};

fn setting(name: &str) -> DirectorySetting {
    let location = Location(name.to_string());
    DirectorySetting { location, display_name: name.to_string(), is_expanded: true }
}

fn picked(name: &str) -> PickedDirectory {
    PickedDirectory { location: Location(name.to_string()), display_name: name.to_string() }
}

fn names(state: &AppState) -> Vec<&str> {
    state.directories.iter().map(|directory| directory.setting.location.0.as_str()).collect()
}

fn assert_saved(store: &MemorySettingsStore, state: &AppState, count: usize) {
    assert_eq!(store.save_count(), count);
    assert_eq!(store.saved(), settings_of(&state.directories, &state.columns));
}

fn prepared() -> (MockFileSource, MemorySettingsStore, AppState) {
    let files = MockFileSource::default();
    files.write("A/a.ktf", &read_fixture("passed.ktf"));
    let directories = ["A", "B", "C"].map(setting).to_vec();
    let store = MemorySettingsStore::with(Settings::with_directories(directories));
    let mut state = AppState::new(store.load().unwrap());
    scan_directory(&mut state, &files, 0);
    activate_file(&mut state, &files, &Location("A/a.ktf".to_string())).unwrap();
    (files, store, state)
}

#[test]
fn ut53_directory_changes_update_the_state_and_the_settings() {
    let (files, store, mut state) = prepared();
    assert_eq!(add_directory(&mut state, &store, picked("B")), Ok(AddResult::Duplicate(1)));
    assert_eq!((names(&state), store.save_count()), (vec!["A", "B", "C"], 0));
    assert_eq!(add_directory(&mut state, &store, picked("D")), Ok(AddResult::Added(3)));
    assert_eq!(names(&state), ["A", "B", "C", "D"]);
    assert_saved(&store, &state, 1);
    move_directory(&mut state, &store, 2, 0).unwrap();
    assert_eq!(names(&state), ["C", "A", "B", "D"]);
    assert_saved(&store, &state, 2);
    remove_directory(&mut state, &store, &files, 1).unwrap();
    assert_eq!(names(&state), ["C", "B", "D"]);
    assert!(state.active.is_none());
    assert_eq!(files.released(), [Location("A".to_string())]);
    assert_saved(&store, &state, 3);
    set_expanded(&mut state, &store, 1, Expansion::Collapsed).unwrap();
    assert!(!state.directories[1].setting.is_expanded);
    assert_saved(&store, &state, 4);
}
