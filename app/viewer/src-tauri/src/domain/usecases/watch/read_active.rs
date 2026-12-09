use crate::datalayer::datasource::test_reader::TestReader;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::states::app_state::{ActiveFile, AppState};
use crate::domain::usecases::reading::{read_head, read_until};

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ActiveChange {
    Unchanged,
    Rows(Vec<u32>),
    Restarted,
    Failed(ErrorCode),
}

pub fn read_active(state: &mut AppState) -> Result<ActiveChange, ErrorCode> {
    let Some(active) = state.active.as_mut() else {
        return Ok(ActiveChange::Unchanged);
    };
    let size = active.file.size()?;
    let head = read_head(active.file.as_mut())?;
    if active.reader.needs_restart(size, &head) {
        return Ok(restart(active, size));
    }
    if active.error.is_some() || size == active.reader.offset() {
        return Ok(ActiveChange::Unchanged);
    }
    let change = match read_until(active.file.as_mut(), active.reader.as_mut(), size) {
        Ok(rows) if rows.is_empty() => ActiveChange::Unchanged,
        Ok(rows) => ActiveChange::Rows(rows),
        Err(error) => ActiveChange::Failed(error),
    };
    if let ActiveChange::Failed(error) = &change {
        active.error = Some(*error);
    }
    Ok(change)
}

fn restart(active: &mut ActiveFile, size: u64) -> ActiveChange {
    active.reader = Box::new(TestReader::new());
    active.error = read_until(active.file.as_mut(), active.reader.as_mut(), size).err();
    ActiveChange::Restarted
}
