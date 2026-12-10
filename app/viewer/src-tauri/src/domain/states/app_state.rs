use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{FileEntry, Location};
use crate::domain::entity::settings::{ColumnSetting, DirectorySetting, Settings};
use crate::domain::entity::test_run::FileState;
use crate::domain::repository::file_source::OpenFile;
use crate::domain::repository::run_reader::RunReader;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct FileSummary {
    pub entry: FileEntry,
    pub state: FileState,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectoryState {
    pub setting: DirectorySetting,
    pub files: Vec<FileSummary>,
    pub ignored: Vec<FileEntry>,
    pub error: Option<ErrorCode>,
}

pub struct ActiveFile {
    pub location: Location,
    pub file: Box<dyn OpenFile>,
    pub reader: Box<dyn RunReader>,
    pub error: Option<ErrorCode>,
}

#[derive(Default)]
pub struct AppState {
    pub directories: Vec<DirectoryState>,
    pub columns: Vec<ColumnSetting>,
    pub active: Option<ActiveFile>,
}

impl AppState {
    pub fn new(settings: Settings) -> Self {
        let directories = settings.directories.into_iter().map(DirectoryState::new).collect();
        Self { directories, columns: settings.columns, active: None }
    }

    pub fn is_active(&self, file: &Location) -> bool {
        self.active.as_ref().is_some_and(|active| &active.location == file)
    }
}

impl DirectoryState {
    pub fn new(setting: DirectorySetting) -> Self {
        Self { setting, files: Vec::new(), ignored: Vec::new(), error: None }
    }

    pub fn contains(&self, file: &Location) -> bool {
        self.files.iter().any(|summary| &summary.entry.location == file)
    }
}

pub fn settings_of(directories: &[DirectoryState], columns: &[ColumnSetting]) -> Settings {
    let directories = directories.iter().map(|state| state.setting.clone()).collect();
    Settings { directories, columns: columns.to_vec() }
}
