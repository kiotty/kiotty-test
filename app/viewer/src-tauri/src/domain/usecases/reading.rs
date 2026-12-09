use crate::datalayer::datasource::test_reader::HEAD_LENGTH;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::repository::file_source::OpenFile;
use crate::domain::repository::run_reader::RunReader;

pub const READ_CHUNK_LENGTH: usize = 64 * 1024;

pub fn read_until(
    file: &mut dyn OpenFile,
    reader: &mut dyn RunReader,
    end: u64,
) -> Result<Vec<u32>, ErrorCode> {
    let mut buffer = vec![0u8; READ_CHUNK_LENGTH];
    let mut changed = Vec::new();
    while reader.offset() < end {
        let left = usize::try_from(end - reader.offset()).unwrap_or(usize::MAX);
        let wanted = left.min(buffer.len());
        let length = file.read_from(reader.offset(), &mut buffer[..wanted])?;
        if length == 0 {
            break;
        }
        changed.extend(reader.feed(&buffer[..length])?);
    }
    changed.sort_unstable();
    changed.dedup();
    Ok(changed)
}

pub fn read_head(file: &mut dyn OpenFile) -> Result<Vec<u8>, ErrorCode> {
    let mut head = vec![0u8; HEAD_LENGTH];
    let length = file.read_from(0, &mut head)?;
    head.truncate(length);
    Ok(head)
}
