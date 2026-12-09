use super::std_open_file::io_error_code;
use crate::datalayer::datasource::settings_parser::{encode_settings, parse_settings};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::settings::Settings;
use crate::domain::repository::settings_store::SettingsStore;
use std::io::ErrorKind;
use std::path::PathBuf;

pub const SETTINGS_FILE_NAME: &str = "settings.json";

pub struct JsonSettingsStore {
    path: PathBuf,
}

impl JsonSettingsStore {
    pub fn new(directory: PathBuf) -> Self {
        Self { path: directory.join(SETTINGS_FILE_NAME) }
    }

    fn sibling(&self, suffix: &str) -> PathBuf {
        let mut name = self.path.clone().into_os_string();
        name.push(suffix);
        PathBuf::from(name)
    }
}

impl SettingsStore for JsonSettingsStore {
    fn load(&self) -> Result<Settings, ErrorCode> {
        let bytes = match std::fs::read(&self.path) {
            Ok(bytes) => bytes,
            Err(error) if error.kind() == ErrorKind::NotFound => return Ok(Settings::default()),
            Err(error) => return Err(io_error_code(&error)),
        };
        if let Ok(settings) = parse_settings(&bytes) {
            return Ok(settings);
        }
        let broken = self.sibling(".broken");
        std::fs::rename(&self.path, &broken).map_err(|error| io_error_code(&error))?;
        Ok(Settings::default())
    }

    fn save(&self, settings: &Settings) -> Result<(), ErrorCode> {
        let temporary = self.sibling(".tmp");
        if let Some(directory) = self.path.parent() {
            std::fs::create_dir_all(directory).map_err(|error| io_error_code(&error))?;
        }
        std::fs::write(&temporary, encode_settings(settings))
            .map_err(|error| io_error_code(&error))?;
        std::fs::rename(&temporary, &self.path).map_err(|error| io_error_code(&error))
    }
}
