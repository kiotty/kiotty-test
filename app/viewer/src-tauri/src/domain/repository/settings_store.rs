use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::settings::Settings;

pub trait SettingsStore: Send + Sync {
    fn load(&self) -> Result<Settings, ErrorCode>;
    fn save(&self, settings: &Settings) -> Result<(), ErrorCode>;
}
