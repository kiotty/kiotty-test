use super::json_settings_store::JsonSettingsStore;
use crate::core::test_directory::TestDirectory;
use crate::datalayer::datasource::settings_parser::parse_settings;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{DirectorySetting, Settings};
use crate::domain::repository::settings_store::SettingsStore;

fn directory(name: &str, is_expanded: bool) -> DirectorySetting {
    DirectorySetting {
        location: Location(format!("D:/work/{name}")),
        display_name: name.to_string(),
        is_expanded,
    }
}

fn settings_text(count: usize, location: &str) -> String {
    let one = format!(r#"{{"location":"{location}","displayName":"n","isExpanded":true}}"#);
    format!(r#"{{"version":1,"directories":[{}]}}"#, vec![one; count].join(","))
}

#[test]
fn ut51_save_and_load_keep_order_and_expansion() {
    let folder = TestDirectory::new("ut51");
    let store = JsonSettingsStore::new(folder.path().to_path_buf());
    let directories = vec![directory("a", true), directory("b", false), directory("c", true)];
    let settings = Settings::with_directories(directories);
    store.save(&settings).unwrap();
    assert_eq!(store.load(), Ok(settings));
}

#[test]
fn ut51_parse_settings_handles_the_five_inputs() {
    assert_eq!(parse_settings(b""), Ok(Settings::default()));
    let most = parse_settings(settings_text(64, "D:/a").as_bytes()).unwrap();
    assert_eq!(most.directories.len(), 64);
    let too_many = parse_settings(settings_text(65, "D:/a").as_bytes());
    assert_eq!(too_many, Err(ErrorCode::TooManyDirectories));
    let with_null = parse_settings(settings_text(1, r"D:/a\u0000b").as_bytes()).unwrap();
    assert_eq!(with_null.directories[0].location, Location("D:/a\0b".to_string()));
    let mut broken_utf8 = settings_text(1, "D:/a").into_bytes();
    broken_utf8.splice(30..30, [0xC3, 0x28]);
    assert_eq!(parse_settings(&broken_utf8), Err(ErrorCode::BrokenSettings));
}

#[test]
fn ut51_broken_file_starts_empty_and_is_kept_aside() {
    let folder = TestDirectory::new("ut51-broken");
    std::fs::write(folder.file("settings.json"), b"{ broken").unwrap();
    let store = JsonSettingsStore::new(folder.path().to_path_buf());
    assert_eq!(store.load(), Ok(Settings::default()));
    assert_eq!(std::fs::read(folder.file("settings.json.broken")).unwrap(), b"{ broken");
    assert!(!folder.file("settings.json").exists());
}
