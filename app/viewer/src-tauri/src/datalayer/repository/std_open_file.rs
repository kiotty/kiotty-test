use crate::domain::entity::error_code::ErrorCode;
use crate::domain::repository::file_source::OpenFile;
use std::fs::File;
use std::io::{ErrorKind, Read, Seek, SeekFrom};

const SHARING_VIOLATION: i32 = 32;
const LOCK_VIOLATION: i32 = 33;

pub struct StdOpenFile {
    file: File,
}

impl StdOpenFile {
    pub fn new(file: File) -> Self {
        Self { file }
    }
}

impl OpenFile for StdOpenFile {
    fn size(&mut self) -> Result<u64, ErrorCode> {
        self.file.metadata().map(|metadata| metadata.len()).map_err(|error| io_error_code(&error))
    }

    fn read_from(&mut self, offset: u64, buffer: &mut [u8]) -> Result<usize, ErrorCode> {
        self.file.seek(SeekFrom::Start(offset)).map_err(|error| io_error_code(&error))?;
        self.file.read(buffer).map_err(|error| io_error_code(&error))
    }
}

pub fn io_error_code(error: &std::io::Error) -> ErrorCode {
    if cfg!(windows) && matches!(error.raw_os_error(), Some(SHARING_VIOLATION | LOCK_VIOLATION)) {
        return ErrorCode::FileInUse;
    }
    match error.kind() {
        ErrorKind::NotFound => ErrorCode::FileNotFound,
        ErrorKind::PermissionDenied => ErrorCode::AccessDenied,
        _ => ErrorCode::IoFailed,
    }
}
