use super::columns::set_columns;
use crate::datalayer::datasource::settings_parser::{encode_settings, parse_settings};
use crate::datalayer::repository::memory_settings_store::MemorySettingsStore;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{
    Column, ColumnSetting, DirectorySetting, Folding, Settings, default_columns,
};
use crate::domain::states::app_state::AppState;

const DIRECTORIES: &str = r#""directories":[
    {"location":"D:/a","displayName":"a","isExpanded":true},
    {"location":"D:/b","displayName":"b","isExpanded":false}]"#;

fn settings_text(columns: &str) -> String {
    format!(r#"{{"version":1,{DIRECTORIES}{columns}}}"#)
}

fn columns_text(entries: &[(&str, &str)]) -> String {
    let entries: Vec<String> = entries
        .iter()
        .map(|(column, folding)| format!(r#"{{"column":"{column}","folding":"{folding}"}}"#))
        .collect();
    format!(r#","columns":[{}]"#, entries.join(","))
}

fn moved_columns() -> Vec<ColumnSetting> {
    let mut columns = default_columns();
    columns.rotate_left(1);
    columns[0].folding = Folding::Folded;
    columns
}

fn directories() -> Vec<DirectorySetting> {
    ["a", "b"]
        .map(|name| DirectorySetting {
            location: Location(format!("D:/{name}")),
            display_name: name.to_string(),
            is_expanded: true,
        })
        .to_vec()
}

#[test]
fn ut68_wrong_or_missing_columns_fall_back_to_the_default() {
    let all = [
        ("SUMMARY", "SHOWN"),
        ("SUITES", "SHOWN"),
        ("PRE_CONDITIONS", "SHOWN"),
        ("STEPS", "SHOWN"),
        ("CRITERIA", "SHOWN"),
    ];
    let twice = [&all[..4], &[("SUMMARY", "SHOWN")]].concat();
    let unknown = [&all[..4], &[("NOTE", "SHOWN")]].concat();
    let missing = all[..4].to_vec();
    let bad_folding = [&all[..4], &[("CRITERIA", "HIDDEN")]].concat();
    let cases = [twice, unknown, missing, bad_folding].map(|entries| columns_text(&entries));
    for columns in cases.iter().chain([&String::new()]) {
        let settings = parse_settings(settings_text(columns).as_bytes()).unwrap();
        assert_eq!(settings.directories.len(), 2, "{columns}");
        assert_eq!(settings.columns, default_columns(), "{columns}");
    }
    let wrong_version = settings_text("").replace("\"version\":1", "\"version\":2");
    assert_eq!(parse_settings(wrong_version.as_bytes()), Err(ErrorCode::BrokenSettings));
}

#[test]
fn ut68_columns_survive_encode_and_parse() {
    let settings = Settings { directories: directories(), columns: moved_columns() };
    let bytes = encode_settings(&settings);
    assert_eq!(parse_settings(&bytes), Ok(settings));
    let text = String::from_utf8(bytes).unwrap();
    assert!(text.contains(r#""column": "SUITES""#), "{text}");
    assert!(text.contains(r#""folding": "FOLDED""#), "{text}");
    assert!(text.contains(r#""displayName""#), "{text}");
}

#[test]
fn ut68_set_columns_saves_and_keeps_the_state_when_saving_fails() {
    let store = MemorySettingsStore::with(Settings::with_directories(directories()));
    let mut state = AppState::new(Settings::with_directories(directories()));
    set_columns(&mut state, &store, moved_columns()).unwrap();
    assert_eq!(state.columns, moved_columns());
    assert_eq!(store.saved().columns, moved_columns());
    assert_eq!(store.saved().directories, directories());
    let broken = vec![ColumnSetting { column: Column::Steps, folding: Folding::Shown }; 5];
    set_columns(&mut state, &store, broken).unwrap();
    assert_eq!((state.columns.clone(), store.save_count()), (moved_columns(), 1));

    let failing = MemorySettingsStore::failing(Settings::default(), ErrorCode::IoFailed);
    let mut state = AppState::new(Settings::with_directories(directories()));
    let result = set_columns(&mut state, &failing, moved_columns());
    assert_eq!(result, Err(ErrorCode::IoFailed));
    assert_eq!(state.columns, default_columns());
}
