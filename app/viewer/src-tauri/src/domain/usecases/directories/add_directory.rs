use super::commit;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::PickedDirectory;
use crate::domain::entity::settings::{DirectorySetting, MAX_DIRECTORIES};
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::{AppState, DirectoryState};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AddResult {
    Added(usize),
    Duplicate(usize),
}

pub fn add_directory(
    state: &mut AppState,
    store: &dyn SettingsStore,
    picked: PickedDirectory,
) -> Result<AddResult, ErrorCode> {
    let found = state
        .directories
        .iter()
        .position(|directory| directory.setting.location == picked.location);
    if let Some(index) = found {
        return Ok(AddResult::Duplicate(index));
    }
    if state.directories.len() >= MAX_DIRECTORIES {
        return Err(ErrorCode::TooManyDirectories);
    }
    let setting = DirectorySetting {
        location: picked.location,
        display_name: picked.display_name,
        is_expanded: true,
    };
    let added = DirectoryState::new(setting);
    commit(state, store, &|directories| directories.push(added.clone()))?;
    Ok(AddResult::Added(state.directories.len() - 1))
}
