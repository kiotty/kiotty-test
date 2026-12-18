use super::record_parser::{parse_file_header, parse_record};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::record::Parsed;
use crate::domain::entity::test_run::{TestRun, apply};
use crate::domain::repository::run_reader::RunReader;

pub const HEAD_LENGTH: usize = 32;

#[derive(Debug, Default)]
pub struct TestReader {
    run: TestRun,
    offset: u64,
    pending: Vec<u8>,
    has_header: bool,
    version: u16,
    head: Vec<u8>,
    error: Option<ErrorCode>,
}

impl TestReader {
    pub fn new() -> Self {
        Self::default()
    }

    #[cfg(test)]
    pub fn pending(&self) -> usize {
        self.pending.len()
    }

    fn consume(&mut self) -> Result<Vec<u32>, ErrorCode> {
        let mut changed = Vec::new();
        let mut position = 0;
        if !self.has_header {
            let Parsed::Complete(header, length) = parse_file_header(&self.pending)? else {
                return Ok(changed);
            };
            self.has_header = true;
            self.version = header.format_version;
            position = length;
        }
        let base = self.offset - to_u64(self.pending.len());
        while let Some(length) = self.apply_next(base, position, &mut changed)? {
            position += length;
        }
        self.pending.drain(..position);
        changed.sort_unstable();
        changed.dedup();
        Ok(changed)
    }

    fn apply_next(
        &mut self,
        base: u64,
        position: usize,
        changed: &mut Vec<u32>,
    ) -> Result<Option<usize>, ErrorCode> {
        let offset = base.saturating_add(to_u64(position));
        let Parsed::Complete(record, length) = parse_record(&self.pending[position..], offset, self.version)?
        else {
            return Ok(None);
        };
        if let Some(index) = apply(&mut self.run, record, offset)? {
            changed.push(index);
        }
        Ok(Some(length))
    }
}

impl RunReader for TestReader {
    fn run(&self) -> &TestRun {
        &self.run
    }

    fn offset(&self) -> u64 {
        self.offset
    }

    fn feed(&mut self, bytes: &[u8]) -> Result<Vec<u32>, ErrorCode> {
        if let Some(error) = self.error {
            return Err(error);
        }
        let wanted = HEAD_LENGTH.saturating_sub(self.head.len()).min(bytes.len());
        self.head.extend_from_slice(&bytes[..wanted]);
        self.offset = self.offset.saturating_add(to_u64(bytes.len()));
        self.pending.extend_from_slice(bytes);
        let consumed = self.consume();
        if let Err(error) = consumed {
            self.error = Some(error);
        }
        consumed
    }

    fn needs_restart(&self, file_size: u64, head: &[u8]) -> bool {
        let common = self.head.len().min(head.len());
        file_size < self.offset || self.head[..common] != head[..common]
    }
}

fn to_u64(value: usize) -> u64 {
    u64::try_from(value).unwrap_or(u64::MAX)
}
