use super::ipc_values::{FileGone, RunChanged, RunFailed, Tree};

pub const TREE_CHANGED: &str = "tree_changed";
pub const RUN_CHANGED: &str = "run_changed";
pub const RUN_FAILED: &str = "run_failed";
pub const FILE_GONE: &str = "file_gone";

#[derive(Debug, Clone, PartialEq)]
pub enum ViewerEvent {
    TreeChanged(Tree),
    RunChanged(RunChanged),
    RunFailed(RunFailed),
    FileGone(FileGone),
}

pub trait EventSink: Send + Sync {
    fn emit(&self, event: ViewerEvent);
}

pub struct TauriSink(pub tauri::AppHandle);

impl EventSink for TauriSink {
    fn emit(&self, event: ViewerEvent) {
        use tauri::Emitter;
        let _ = match event {
            ViewerEvent::TreeChanged(tree) => self.0.emit(TREE_CHANGED, tree),
            ViewerEvent::RunChanged(changed) => self.0.emit(RUN_CHANGED, changed),
            ViewerEvent::RunFailed(failed) => self.0.emit(RUN_FAILED, failed),
            ViewerEvent::FileGone(gone) => self.0.emit(FILE_GONE, gone),
        };
    }
}
