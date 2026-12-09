#[cfg(not(target_os = "android"))]
use crate::domain::entity::file_entry::Location;

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Signal {
    ActiveFile,
    AllDirectories,
    #[cfg(not(target_os = "android"))]
    Directory(Location),
}
