use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::settings::Settings;
use crate::domain::repository::settings_store::SettingsStore;
use std::sync::{Arc, Mutex};

#[derive(Debug, Default)]
struct Stored {
    settings: Settings,
    save_count: usize,
    failure: Option<ErrorCode>,
}

#[derive(Debug, Default, Clone)]
pub struct MemorySettingsStore {
    stored: Arc<Mutex<Stored>>,
}

impl MemorySettingsStore {
    pub fn with(settings: Settings) -> Self {
        let stored = Stored { settings, save_count: 0, failure: None };
        Self { stored: Arc::new(Mutex::new(stored)) }
    }

    pub fn failing(settings: Settings, failure: ErrorCode) -> Self {
        let stored = Stored { settings, save_count: 0, failure: Some(failure) };
        Self { stored: Arc::new(Mutex::new(stored)) }
    }

    pub fn saved(&self) -> Settings {
        self.stored.lock().unwrap().settings.clone()
    }

    pub fn save_count(&self) -> usize {
        self.stored.lock().unwrap().save_count
    }
}

impl SettingsStore for MemorySettingsStore {
    fn load(&self) -> Result<Settings, ErrorCode> {
        Ok(self.saved())
    }

    fn save(&self, settings: &Settings) -> Result<(), ErrorCode> {
        let mut stored = self.stored.lock().unwrap();
        if let Some(failure) = stored.failure {
            return Err(failure);
        }
        stored.settings = settings.clone();
        stored.save_count += 1;
        Ok(())
    }
}
