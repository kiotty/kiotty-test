use super::commit;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::repository::file_source::FileSource;
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::AppState;

pub fn remove_directory(
    state: &mut AppState,
    store: &dyn SettingsStore,
    files: &dyn FileSource,
    index: usize,
) -> Result<(), ErrorCode> {
    let Some(directory) = state.directories.get(index) else {
        return Ok(());
    };
    let location = directory.setting.location.clone();
    let holds_active =
        state.active.as_ref().is_some_and(|active| directory.contains(&active.location));
    commit(state, store, &|directories| {
        directories.remove(index);
    })?;
    if holds_active {
        state.active = None;
    }
    let _ = files.release(&location);
    Ok(())
}
