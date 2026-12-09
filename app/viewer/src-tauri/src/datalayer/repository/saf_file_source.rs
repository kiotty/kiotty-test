use super::std_open_file::StdOpenFile;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{FileEntry, Location};
use crate::domain::repository::file_source::{FileSource, OpenFile};
use std::fs::File;
use std::os::fd::FromRawFd;
use tauri::AppHandle;
use tauri_plugin_saf::{SafError, SafExt};

pub struct SafFileSource {
    app: AppHandle,
}

impl SafFileSource {
    pub fn new(app: AppHandle) -> Self {
        Self { app }
    }
}

impl FileSource for SafFileSource {
    fn list(&self, directory: &Location) -> Result<Vec<FileEntry>, ErrorCode> {
        let entries =
            self.app.saf().list_dir(&directory.0).map_err(|error| match error_code(&error) {
                ErrorCode::FileNotFound => ErrorCode::DirectoryNotFound,
                code => code,
            })?;
        let files = entries.into_iter().map(|entry| FileEntry {
            location: Location(entry.uri),
            name: entry.name,
            size: u64::try_from(entry.size).unwrap_or(0),
            modified_milliseconds: entry.modified,
        });
        Ok(files.collect())
    }

    fn open(&self, file: &Location) -> Result<Box<dyn OpenFile>, ErrorCode> {
        let descriptor = self.app.saf().open_fd(&file.0).map_err(|error| error_code(&error))?;
        let opened = unsafe { File::from_raw_fd(descriptor) };
        Ok(Box::new(StdOpenFile::new(opened)))
    }

    fn delete(&self, file: &Location) -> Result<(), ErrorCode> {
        self.app.saf().delete(&file.0).map_err(|error| error_code(&error))
    }

    fn release(&self, directory: &Location) -> Result<(), ErrorCode> {
        self.app.saf().release(&directory.0).map_err(|error| error_code(&error))
    }
}

fn error_code(error: &SafError) -> ErrorCode {
    match error.code.as_str() {
        "ACCESS_DENIED" => ErrorCode::AccessDenied,
        "FILE_NOT_FOUND" => ErrorCode::FileNotFound,
        _ => ErrorCode::IoFailed,
    }
}
