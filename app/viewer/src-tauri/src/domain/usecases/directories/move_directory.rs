use super::commit;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::AppState;

pub fn move_directory(
    state: &mut AppState,
    store: &dyn SettingsStore,
    from: usize,
    to: usize,
) -> Result<(), ErrorCode> {
    let count = state.directories.len();
    if from >= count || to >= count || from == to {
        return Ok(());
    }
    commit(state, store, &|directories| {
        let moved = directories.remove(from);
        directories.insert(to, moved);
    })
}
