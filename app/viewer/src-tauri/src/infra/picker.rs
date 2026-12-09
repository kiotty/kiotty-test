use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{Location, PickedDirectory};
use tauri::AppHandle;

#[cfg(not(target_os = "android"))]
pub fn pick_directory(app: &AppHandle) -> Result<Option<PickedDirectory>, ErrorCode> {
    use tauri_plugin_dialog::DialogExt;
    let Some(picked) = app.dialog().file().blocking_pick_folder() else {
        return Ok(None);
    };
    let path = picked.into_path().map_err(|_| ErrorCode::IoFailed)?;
    let text = path.into_os_string().into_string().map_err(|_| ErrorCode::IoFailed)?;
    Ok(Some(PickedDirectory { location: Location(text.clone()), display_name: text }))
}

#[cfg(target_os = "android")]
pub fn pick_directory(app: &AppHandle) -> Result<Option<PickedDirectory>, ErrorCode> {
    use tauri_plugin_saf::SafExt;
    let picked = app.saf().pick_dir().map_err(|_| ErrorCode::IoFailed)?;
    let (Some(uri), Some(name)) = (picked.uri, picked.name) else {
        return Ok(None);
    };
    Ok(Some(PickedDirectory { location: Location(uri), display_name: name }))
}
