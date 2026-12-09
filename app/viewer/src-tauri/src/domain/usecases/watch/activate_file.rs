use crate::datalayer::datasource::test_reader::TestReader;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::repository::file_source::FileSource;
use crate::domain::repository::run_reader::RunReader;
use crate::domain::states::app_state::{ActiveFile, AppState};
use crate::domain::usecases::reading::read_until;

pub fn activate_file(
    state: &mut AppState,
    files: &dyn FileSource,
    file: &Location,
) -> Result<(), ErrorCode> {
    state.active = None;
    let mut opened = files.open(file)?;
    let size = opened.size()?;
    let mut reader: Box<dyn RunReader> = Box::new(TestReader::new());
    let error = read_until(opened.as_mut(), reader.as_mut(), size).err();
    let location = file.clone();
    state.active = Some(ActiveFile { location, file: opened, reader, error });
    Ok(())
}
