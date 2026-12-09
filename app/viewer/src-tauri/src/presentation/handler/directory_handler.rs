use super::context::ViewerContext;
use super::events::{EventSink, ViewerEvent};
use super::ipc_convert::tree_of;
use super::ipc_values::{AddValue, Tree};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::PickedDirectory;
use crate::domain::entity::settings::Expansion;
use crate::domain::usecases::directories::{self, AddResult};
use crate::domain::usecases::scan::scan_directory;

pub fn load_tree(context: &ViewerContext) -> Tree {
    tree_of(&context.lock())
}

pub fn add_directory(
    context: &ViewerContext,
    sink: &dyn EventSink,
    picked: Option<PickedDirectory>,
) -> Result<AddValue, ErrorCode> {
    let Some(picked) = picked else {
        return Ok(AddValue::Cancelled);
    };
    let mut state = context.lock();
    let added = directories::add_directory(&mut state, context.store.as_ref(), picked)?;
    let index = match added {
        AddResult::Added(index) => index,
        AddResult::Duplicate(index) => return Ok(AddValue::Duplicate { index }),
    };
    scan_directory(&mut state, context.files.as_ref(), index);
    context.watch(&state);
    sink.emit(ViewerEvent::TreeChanged(tree_of(&state)));
    Ok(AddValue::Added { index })
}

pub fn remove_directory(context: &ViewerContext, index: usize) -> Result<Tree, ErrorCode> {
    let mut state = context.lock();
    let (store, files) = (context.store.as_ref(), context.files.as_ref());
    directories::remove_directory(&mut state, store, files, index)?;
    context.watch(&state);
    Ok(tree_of(&state))
}

pub fn move_directory(context: &ViewerContext, from: usize, to: usize) -> Result<Tree, ErrorCode> {
    let mut state = context.lock();
    directories::move_directory(&mut state, context.store.as_ref(), from, to)?;
    Ok(tree_of(&state))
}

pub fn set_expanded(
    context: &ViewerContext,
    index: usize,
    expansion: Expansion,
) -> Result<Tree, ErrorCode> {
    let mut state = context.lock();
    directories::set_expanded(&mut state, context.store.as_ref(), index, expansion)?;
    Ok(tree_of(&state))
}
