use super::commit;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::settings::Expansion;
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::AppState;

pub fn set_expanded(
    state: &mut AppState,
    store: &dyn SettingsStore,
    index: usize,
    expansion: Expansion,
) -> Result<(), ErrorCode> {
    if index >= state.directories.len() {
        return Ok(());
    }
    let is_expanded = expansion == Expansion::Expanded;
    commit(state, store, &|directories| {
        directories[index].setting.is_expanded = is_expanded;
    })
}
