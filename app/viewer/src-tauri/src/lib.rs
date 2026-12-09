mod core;
mod datalayer;
mod di;
mod domain;
mod infra;
mod presentation;

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    di::run_app();
}
