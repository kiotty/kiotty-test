use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::settings::{ColumnSetting, is_column_order};
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::{AppState, settings_of};

pub fn set_columns(
    state: &mut AppState,
    store: &dyn SettingsStore,
    columns: Vec<ColumnSetting>,
) -> Result<(), ErrorCode> {
    if !is_column_order(&columns) || columns == state.columns {
        return Ok(());
    }
    store.save(&settings_of(&state.directories, &columns))?;
    state.columns = columns;
    Ok(())
}
