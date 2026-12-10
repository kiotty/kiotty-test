use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{
    ColumnSetting, DirectorySetting, MAX_DIRECTORIES, SETTINGS_VERSION, Settings, default_columns,
    is_column_order,
};
use serde::{Deserialize, Serialize};
use serde_json::Value;

#[derive(Serialize, Deserialize)]
struct SettingsFile {
    version: u32,
    directories: Vec<DirectoryFile>,
    #[serde(default)]
    columns: Value,
}

#[derive(Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
struct DirectoryFile {
    location: String,
    display_name: String,
    is_expanded: bool,
}

pub fn parse_settings(bytes: &[u8]) -> Result<Settings, ErrorCode> {
    if bytes.iter().all(u8::is_ascii_whitespace) {
        return Ok(Settings::default());
    }
    let file: SettingsFile =
        serde_json::from_slice(bytes).map_err(|_| ErrorCode::BrokenSettings)?;
    if file.version != SETTINGS_VERSION {
        return Err(ErrorCode::BrokenSettings);
    }
    if file.directories.len() > MAX_DIRECTORIES {
        return Err(ErrorCode::TooManyDirectories);
    }
    let directories = file.directories.into_iter().map(|directory| DirectorySetting {
        location: Location(directory.location),
        display_name: directory.display_name,
        is_expanded: directory.is_expanded,
    });
    Ok(Settings { directories: directories.collect(), columns: parse_columns(file.columns) })
}

fn parse_columns(value: Value) -> Vec<ColumnSetting> {
    match serde_json::from_value::<Vec<ColumnSetting>>(value) {
        Ok(columns) if is_column_order(&columns) => columns,
        _ => default_columns(),
    }
}

pub fn encode_settings(settings: &Settings) -> Vec<u8> {
    let directories = settings.directories.iter().map(|directory| DirectoryFile {
        location: directory.location.0.clone(),
        display_name: directory.display_name.clone(),
        is_expanded: directory.is_expanded,
    });
    let columns = serde_json::to_value(&settings.columns).unwrap_or_default();
    let file =
        SettingsFile { version: SETTINGS_VERSION, directories: directories.collect(), columns };
    serde_json::to_vec_pretty(&file).unwrap_or_default()
}
