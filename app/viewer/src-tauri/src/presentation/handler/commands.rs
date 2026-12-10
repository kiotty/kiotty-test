use super::context::ViewerContext;
use super::events::TauriSink;
use super::ipc_values::{AddValue, ColumnsValue, RunSnapshot, Tree};
use super::{column_handler, directory_handler, file_handler};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{ColumnSetting, Expansion};
use crate::infra::picker::pick_directory;
use tauri::{AppHandle, State};

type Context<'a> = State<'a, ViewerContext>;

#[tauri::command]
pub async fn load_tree(context: Context<'_>) -> Result<Tree, ErrorCode> {
    Ok(directory_handler::load_tree(&context))
}

#[tauri::command]
pub async fn load_columns(context: Context<'_>) -> Result<ColumnsValue, ErrorCode> {
    Ok(column_handler::load_columns(&context))
}

#[tauri::command]
pub async fn set_columns(
    context: Context<'_>,
    columns: Vec<ColumnSetting>,
) -> Result<(), ErrorCode> {
    column_handler::set_columns(&context, columns)
}

#[tauri::command]
pub async fn add_directory(app: AppHandle, context: Context<'_>) -> Result<AddValue, ErrorCode> {
    let picked = pick_directory(&app)?;
    directory_handler::add_directory(&context, &TauriSink(app.clone()), picked)
}

#[tauri::command]
pub async fn remove_directory(context: Context<'_>, index: usize) -> Result<Tree, ErrorCode> {
    directory_handler::remove_directory(&context, index)
}

#[tauri::command]
pub async fn move_directory(
    context: Context<'_>,
    from: usize,
    to: usize,
) -> Result<Tree, ErrorCode> {
    directory_handler::move_directory(&context, from, to)
}

#[tauri::command]
pub async fn set_expanded(
    context: Context<'_>,
    index: usize,
    expanded: bool,
) -> Result<Tree, ErrorCode> {
    let expansion = if expanded { Expansion::Expanded } else { Expansion::Collapsed };
    directory_handler::set_expanded(&context, index, expansion)
}

#[tauri::command]
pub async fn activate_file(
    context: Context<'_>,
    location: String,
) -> Result<RunSnapshot, ErrorCode> {
    file_handler::activate_file(&context, Location(location))
}

#[tauri::command]
pub async fn deactivate_file(context: Context<'_>) -> Result<(), ErrorCode> {
    file_handler::deactivate_file(&context);
    Ok(())
}

#[tauri::command]
pub async fn delete_file(
    app: AppHandle,
    context: Context<'_>,
    location: String,
) -> Result<(), ErrorCode> {
    file_handler::delete_file(&context, &TauriSink(app), Location(location))
}
