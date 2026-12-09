#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Location(pub String);

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct FileEntry {
    pub location: Location,
    pub name: String,
    pub size: u64,
    pub modified_milliseconds: i64,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct PickedDirectory {
    pub location: Location,
    pub display_name: String,
}
