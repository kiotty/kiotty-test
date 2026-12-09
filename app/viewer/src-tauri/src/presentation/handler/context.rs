use crate::domain::entity::file_entry::Location;
use crate::domain::repository::file_source::FileSource;
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::AppState;
use std::sync::{Arc, Mutex, MutexGuard};

pub type WatchDirectories = Box<dyn Fn(&[Location]) + Send + Sync>;

pub struct ViewerContext {
    state: Mutex<AppState>,
    pub files: Arc<dyn FileSource>,
    pub store: Arc<dyn SettingsStore>,
    watch: WatchDirectories,
}

impl ViewerContext {
    pub fn start(
        files: Arc<dyn FileSource>,
        store: Arc<dyn SettingsStore>,
        watch: WatchDirectories,
    ) -> Self {
        let settings = store.load().unwrap_or_default();
        let context = Self { state: Mutex::new(AppState::new(settings)), files, store, watch };
        context.watch(&context.lock());
        context
    }

    pub fn lock(&self) -> MutexGuard<'_, AppState> {
        self.state.lock().unwrap_or_else(|poisoned| poisoned.into_inner())
    }

    pub fn watch(&self, state: &AppState) {
        let locations: Vec<Location> =
            state.directories.iter().map(|directory| directory.setting.location.clone()).collect();
        (self.watch)(&locations);
    }
}
