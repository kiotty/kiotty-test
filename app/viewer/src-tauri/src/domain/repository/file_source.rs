use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{FileEntry, Location};

pub trait OpenFile: Send {
    fn size(&mut self) -> Result<u64, ErrorCode>;
    fn read_from(&mut self, offset: u64, buffer: &mut [u8]) -> Result<usize, ErrorCode>;
}

pub trait FileSource: Send + Sync {
    fn list(&self, directory: &Location) -> Result<Vec<FileEntry>, ErrorCode>;
    fn open(&self, file: &Location) -> Result<Box<dyn OpenFile>, ErrorCode>;
    fn delete(&self, file: &Location) -> Result<(), ErrorCode>;
    fn release(&self, directory: &Location) -> Result<(), ErrorCode>;
}
