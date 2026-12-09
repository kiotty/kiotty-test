use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::repository::file_source::FileSource;
use crate::domain::states::app_state::AppState;

pub fn delete_file(
    state: &mut AppState,
    files: &dyn FileSource,
    file: &Location,
) -> Result<(), ErrorCode> {
    files.delete(file)?;
    for directory in &mut state.directories {
        directory.files.retain(|summary| &summary.entry.location != file);
    }
    if state.is_active(file) {
        state.active = None;
    }
    Ok(())
}
