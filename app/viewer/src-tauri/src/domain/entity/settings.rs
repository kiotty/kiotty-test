use super::file_entry::Location;
use serde::{Deserialize, Serialize};

pub const SETTINGS_VERSION: u32 = 1;
pub const MAX_DIRECTORIES: usize = 64;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectorySetting {
    pub location: Location,
    pub display_name: String,
    pub is_expanded: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum Column {
    Summary,
    Suites,
    PreConditions,
    Steps,
    Criteria,
}

pub const COLUMNS: [Column; 5] =
    [Column::Summary, Column::Suites, Column::PreConditions, Column::Steps, Column::Criteria];

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum Folding {
    Shown,
    Folded,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct ColumnSetting {
    pub column: Column,
    pub folding: Folding,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(rename_all = "SCREAMING_SNAKE_CASE")]
pub enum SettingsKind {
    #[cfg_attr(target_os = "android", allow(dead_code))]
    BesideApp,
    AppData,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Settings {
    pub directories: Vec<DirectorySetting>,
    pub columns: Vec<ColumnSetting>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Expansion {
    Expanded,
    Collapsed,
}

impl Default for Settings {
    fn default() -> Self {
        Self::with_directories(Vec::new())
    }
}

impl Settings {
    pub fn with_directories(directories: Vec<DirectorySetting>) -> Self {
        Self { directories, columns: default_columns() }
    }
}

pub fn default_columns() -> Vec<ColumnSetting> {
    COLUMNS.iter().map(|&column| ColumnSetting { column, folding: Folding::Shown }).collect()
}

pub fn is_column_order(columns: &[ColumnSetting]) -> bool {
    columns.len() == COLUMNS.len()
        && COLUMNS.iter().all(|column| columns.iter().any(|setting| setting.column == *column))
}
