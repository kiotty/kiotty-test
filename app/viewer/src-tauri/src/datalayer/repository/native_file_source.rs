use super::std_open_file::{StdOpenFile, io_error_code};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{FileEntry, Location};
use crate::domain::repository::file_source::{FileSource, OpenFile};
use std::fs::{DirEntry, OpenOptions};
use std::io::ErrorKind;
use std::time::UNIX_EPOCH;

#[cfg(windows)]
const SHARE_READ_WRITE_DELETE: u32 = 0x1 | 0x2 | 0x4;

#[derive(Debug, Default)]
pub struct NativeFileSource;

impl FileSource for NativeFileSource {
    fn list(&self, directory: &Location) -> Result<Vec<FileEntry>, ErrorCode> {
        let entries = std::fs::read_dir(&directory.0).map_err(|error| match error.kind() {
            ErrorKind::NotFound => ErrorCode::DirectoryNotFound,
            _ => io_error_code(&error),
        })?;
        Ok(entries.filter_map(Result::ok).filter_map(|entry| to_file_entry(&entry)).collect())
    }

    fn open(&self, file: &Location) -> Result<Box<dyn OpenFile>, ErrorCode> {
        let mut options = OpenOptions::new();
        options.read(true);
        #[cfg(windows)]
        std::os::windows::fs::OpenOptionsExt::share_mode(&mut options, SHARE_READ_WRITE_DELETE);
        let opened = options.open(&file.0).map_err(|error| io_error_code(&error))?;
        Ok(Box::new(StdOpenFile::new(opened)))
    }

    fn delete(&self, file: &Location) -> Result<(), ErrorCode> {
        std::fs::remove_file(&file.0).map_err(|error| io_error_code(&error))
    }

    fn release(&self, _directory: &Location) -> Result<(), ErrorCode> {
        Ok(())
    }
}

fn to_file_entry(entry: &DirEntry) -> Option<FileEntry> {
    let metadata = entry.metadata().ok()?;
    if !metadata.is_file() {
        return None;
    }
    let modified = metadata.modified().ok()?.duration_since(UNIX_EPOCH).ok()?;
    Some(FileEntry {
        location: Location(entry.path().into_os_string().into_string().ok()?),
        name: entry.file_name().into_string().ok()?,
        size: metadata.len(),
        modified_milliseconds: i64::try_from(modified.as_millis()).ok()?,
    })
}
