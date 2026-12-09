use super::file_entry::Location;

pub const SETTINGS_VERSION: u32 = 1;
pub const MAX_DIRECTORIES: usize = 64;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectorySetting {
    pub location: Location,
    pub display_name: String,
    pub is_expanded: bool,
}

#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct Settings {
    pub directories: Vec<DirectorySetting>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Expansion {
    Expanded,
    Collapsed,
}
