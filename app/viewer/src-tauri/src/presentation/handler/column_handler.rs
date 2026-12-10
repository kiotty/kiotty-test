use super::context::ViewerContext;
use super::ipc_values::ColumnsValue;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::settings::ColumnSetting;
use crate::domain::usecases::columns;

pub fn load_columns(context: &ViewerContext) -> ColumnsValue {
    ColumnsValue { columns: context.lock().columns.clone(), place: context.place }
}

pub fn set_columns(context: &ViewerContext, values: Vec<ColumnSetting>) -> Result<(), ErrorCode> {
    let mut state = context.lock();
    columns::set_columns(&mut state, context.store.as_ref(), values)
}
