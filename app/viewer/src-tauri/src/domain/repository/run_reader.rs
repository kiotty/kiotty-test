use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::test_run::TestRun;

pub trait RunReader: Send {
    fn feed(&mut self, bytes: &[u8]) -> Result<Vec<u32>, ErrorCode>;
    fn run(&self) -> &TestRun;
    fn offset(&self) -> u64;
    fn needs_restart(&self, file_size: u64, head: &[u8]) -> bool;
}
