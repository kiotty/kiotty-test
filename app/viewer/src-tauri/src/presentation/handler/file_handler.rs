use super::context::ViewerContext;
use super::events::{EventSink, ViewerEvent};
use super::ipc_convert::{snapshot_of, tree_of};
use super::ipc_values::RunSnapshot;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::usecases::files;
use crate::domain::usecases::watch;

pub fn activate_file(
    context: &ViewerContext,
    location: Location,
) -> Result<RunSnapshot, ErrorCode> {
    let mut state = context.lock();
    watch::activate_file(&mut state, context.files.as_ref(), &location)?;
    snapshot_of(&state).ok_or(ErrorCode::FileNotFound)
}

pub fn deactivate_file(context: &ViewerContext) {
    watch::deactivate(&mut context.lock());
}

pub fn delete_file(
    context: &ViewerContext,
    sink: &dyn EventSink,
    location: Location,
) -> Result<(), ErrorCode> {
    let mut state = context.lock();
    files::delete_file(&mut state, context.files.as_ref(), &location)?;
    sink.emit(ViewerEvent::TreeChanged(tree_of(&state)));
    Ok(())
}
