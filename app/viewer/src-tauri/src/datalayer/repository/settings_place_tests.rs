use super::json_settings_store::JsonSettingsStore;
use super::settings_place::{SETTINGS_DIRECTORY_NAME, SettingsPlace, choose_settings_place};
use crate::core::test_directory::TestDirectory;
use crate::domain::entity::settings::{Settings, SettingsKind};
use crate::domain::repository::settings_store::SettingsStore;
use std::path::PathBuf;

const OLD_TEXT: &[u8] = br#"{"version":1,"directories":[]}"#;

struct Folders {
    _root: TestDirectory,
    app: PathBuf,
    data: PathBuf,
}

fn folders(name: &str) -> Folders {
    let root = TestDirectory::new(name);
    let (app, data) = (root.path().join("app"), root.path().join("data"));
    std::fs::create_dir_all(&app).unwrap();
    std::fs::create_dir_all(&data).unwrap();
    Folders { _root: root, app, data }
}

fn beside(folders: &Folders) -> PathBuf {
    folders.app.join(SETTINGS_DIRECTORY_NAME)
}

#[test]
fn ut69_writable_app_directory_keeps_settings_beside_the_app() {
    let folders = folders("ut69-beside");
    let place = choose_settings_place(&folders.app, &folders.data);
    let expected = SettingsPlace { directory: beside(&folders), kind: SettingsKind::BesideApp };
    assert_eq!(place, expected);
    JsonSettingsStore::new(place.directory.clone()).save(&Settings::default()).unwrap();
    let names: Vec<String> = std::fs::read_dir(&place.directory)
        .unwrap()
        .map(|entry| entry.unwrap().file_name().to_string_lossy().into_owned())
        .collect();
    assert_eq!(names, ["settings.json"]);
}

#[test]
fn ut69_old_settings_are_copied_once() {
    let folders = folders("ut69-copy");
    std::fs::write(folders.data.join("settings.json"), OLD_TEXT).unwrap();
    choose_settings_place(&folders.app, &folders.data);
    assert_eq!(std::fs::read(beside(&folders).join("settings.json")).unwrap(), OLD_TEXT);
    assert!(folders.data.join("settings.json").exists());

    let newer = br#"{"version":1,"directories":[],"columns":[]}"#;
    std::fs::write(beside(&folders).join("settings.json"), newer).unwrap();
    choose_settings_place(&folders.app, &folders.data);
    assert_eq!(std::fs::read(beside(&folders).join("settings.json")).unwrap(), newer);
}

#[test]
fn ut69_unwritable_app_directory_falls_back_to_app_data() {
    let folders = folders("ut69-fallback");
    std::fs::write(beside(&folders), b"not a directory").unwrap();
    let place = choose_settings_place(&folders.app, &folders.data);
    let expected = SettingsPlace { directory: folders.data.clone(), kind: SettingsKind::AppData };
    assert_eq!(place, expected);
}
