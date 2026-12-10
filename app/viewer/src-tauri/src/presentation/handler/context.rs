use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::SettingsKind;
use crate::domain::repository::file_source::FileSource;
use crate::domain::repository::settings_store::SettingsStore;
use crate::domain::states::app_state::AppState;
use std::sync::{Arc, Mutex, MutexGuard};

pub type WatchDirectories = Box<dyn Fn(&[Location]) + Send + Sync>;

pub struct ViewerContext {
    state: Mutex<AppState>,
    pub files: Arc<dyn FileSource>,
    pub store: Arc<dyn SettingsStore>,
    pub place: SettingsKind,
    watch: WatchDirectories,
}

impl ViewerContext {
    pub fn start(
        files: Arc<dyn FileSource>,
        (store, place): (Arc<dyn SettingsStore>, SettingsKind),
        watch: WatchDirectories,
    ) -> Self {
        let settings = store.load().unwrap_or_default();
        let state = Mutex::new(AppState::new(settings));
        let context = Self { state, files, store, place, watch };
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
