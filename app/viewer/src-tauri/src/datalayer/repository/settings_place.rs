#[cfg(not(target_os = "android"))]
use super::json_settings_store::SETTINGS_FILE_NAME;
use crate::domain::entity::settings::SettingsKind;
use std::path::{Path, PathBuf};

#[cfg(not(target_os = "android"))]
pub const SETTINGS_DIRECTORY_NAME: &str = "kiotty_test";
#[cfg(not(target_os = "android"))]
const WRITE_CHECK_NAME: &str = ".write_check";

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SettingsPlace {
    pub directory: PathBuf,
    pub kind: SettingsKind,
}

#[cfg(not(target_os = "android"))]
pub fn choose_settings_place(app_directory: &Path, app_data_directory: &Path) -> SettingsPlace {
    let beside = app_directory.join(SETTINGS_DIRECTORY_NAME);
    if !is_writable(&beside) {
        return app_data_place(app_data_directory);
    }
    copy_old_settings(app_data_directory, &beside);
    SettingsPlace { directory: beside, kind: SettingsKind::BesideApp }
}

pub fn app_data_place(app_data_directory: &Path) -> SettingsPlace {
    SettingsPlace { directory: app_data_directory.to_path_buf(), kind: SettingsKind::AppData }
}

#[cfg(not(target_os = "android"))]
fn is_writable(directory: &Path) -> bool {
    if std::fs::create_dir_all(directory).is_err() {
        return false;
    }
    let check = directory.join(WRITE_CHECK_NAME);
    let is_written = std::fs::write(&check, b"").is_ok();
    let _ = std::fs::remove_file(&check);
    is_written
}

#[cfg(not(target_os = "android"))]
fn copy_old_settings(old_directory: &Path, new_directory: &Path) {
    let new_file = new_directory.join(SETTINGS_FILE_NAME);
    let old_file = old_directory.join(SETTINGS_FILE_NAME);
    if new_file.exists() || !old_file.is_file() {
        return;
    }
    let _ = std::fs::copy(&old_file, &new_file);
}
