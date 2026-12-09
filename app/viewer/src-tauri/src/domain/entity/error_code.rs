use serde::Serialize;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize)]
#[serde(tag = "code", rename_all = "SCREAMING_SNAKE_CASE")]
pub enum ErrorCode {
    NotTestFile,
    UnsupportedVersion { version: u16 },
    CorruptedRecord { offset: u64 },
    DirectoryNotFound,
    AccessDenied,
    FileNotFound,
    FileInUse,
    IoFailed,
    TooManyDirectories,
    BrokenSettings,
}
