use super::context::ViewerContext;
use super::events::{EventSink, ViewerEvent};
use super::ipc_convert::{case_groups_of, rows_of, summary_value, tree_of};
use super::ipc_values::{FileGone, RunChanged, RunFailed};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::states::app_state::AppState;
use crate::domain::usecases::scan::scan_directory;
use crate::domain::usecases::watch::{ActiveChange, deactivate, read_active};

pub fn read_active_file(context: &ViewerContext, sink: &dyn EventSink) {
    let mut state = context.lock();
    let Some(location) = state.active.as_ref().map(|active| active.location.clone()) else {
        return;
    };
    match read_active(&mut state) {
        Ok(ActiveChange::Unchanged) => {}
        Ok(ActiveChange::Rows(indexes)) => send_rows(&state, sink, &indexes),
        Ok(ActiveChange::Restarted | ActiveChange::Failed(_)) => send_all_rows(&state, sink),
        Err(ErrorCode::FileNotFound) => report_gone(&mut state, sink, location),
        Err(_) => {}
    }
}

fn send_rows(state: &AppState, sink: &dyn EventSink, indexes: &[u32]) {
    let Some(active) = state.active.as_ref() else {
        return;
    };
    let run = active.reader.run();
    sink.emit(ViewerEvent::RunChanged(RunChanged {
        location: active.location.0.clone(),
        case_groups: case_groups_of(run),
        rows: rows_of(run, indexes),
        summary: summary_value(run),
    }));
}

fn send_all_rows(state: &AppState, sink: &dyn EventSink) {
    let Some(active) = state.active.as_ref() else {
        return;
    };
    let count = u32::try_from(active.reader.run().tests.len()).unwrap_or(u32::MAX);
    let indexes: Vec<u32> = (0..count).collect();
    send_rows(state, sink, &indexes);
    if let Some(error) = active.error {
        let location = active.location.0.clone();
        sink.emit(ViewerEvent::RunFailed(RunFailed { location, error }));
    }
}

fn report_gone(state: &mut AppState, sink: &dyn EventSink, location: Location) {
    deactivate(state);
    sink.emit(ViewerEvent::FileGone(FileGone { location: location.0 }));
}

pub fn scan_directories(context: &ViewerContext, sink: &dyn EventSink, only: Option<&Location>) {
    let mut state = context.lock();
    let mut is_changed = false;
    for index in 0..state.directories.len() {
        let location = &state.directories[index].setting.location;
        if only.is_some_and(|wanted| wanted != location) {
            continue;
        }
        let scanned = scan_directory(&mut state, context.files.as_ref(), index);
        is_changed |= scanned.is_changed;
        let gone = scanned.removed.into_iter().find(|removed| state.is_active(removed));
        if let Some(location) = gone {
            report_gone(&mut state, sink, location);
        }
    }
    if is_changed {
        sink.emit(ViewerEvent::TreeChanged(tree_of(&state)));
    }
}
