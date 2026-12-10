mod add_directory;
mod move_directory;
mod remove_directory;
mod set_expanded;

pub use add_directory::{AddResult, add_directory};
pub use move_directory::move_directory;
pub use remove_directory::remove_directory;
pub use set_expanded::set_expanded;

use crate::domain::entity::error_code::ErrorCode;
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::{AppState, DirectoryState, settings_of};

fn commit(
    state: &mut AppState,
    store: &dyn SettingsStore,
    change: &dyn Fn(&mut Vec<DirectoryState>),
) -> Result<(), ErrorCode> {
    let mut directories = state.directories.clone();
    change(&mut directories);
    store.save(&settings_of(&directories, &state.columns))?;
    state.directories = directories;
    Ok(())
}
