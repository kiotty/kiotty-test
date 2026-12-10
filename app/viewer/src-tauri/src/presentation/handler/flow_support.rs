use super::context::ViewerContext;
use super::events::{EventSink, ViewerEvent};
use super::ipc_values::Tree;
use crate::datalayer::repository::memory_settings_store::MemorySettingsStore;
use crate::datalayer::repository::mock_file_source::MockFileSource;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::settings::{DirectorySetting, Settings, SettingsKind};
use crate::domain::repository::settings_store::SettingsStore;
use std::sync::{Arc, Mutex};

#[derive(Default)]
pub struct RecordingSink {
    events: Mutex<Vec<ViewerEvent>>,
}

impl RecordingSink {
    pub fn take(&self) -> Vec<ViewerEvent> {
        std::mem::take(&mut *self.events.lock().unwrap())
    }
}

impl EventSink for RecordingSink {
    fn emit(&self, event: ViewerEvent) {
        self.events.lock().unwrap().push(event);
    }
}

pub fn start_context(files: &MockFileSource, store: &MemorySettingsStore) -> ViewerContext {
    let store: (Arc<dyn SettingsStore>, SettingsKind) =
        (Arc::new(store.clone()), SettingsKind::BesideApp);
    ViewerContext::start(Arc::new(files.clone()), store, Box::new(|_| {}))
}

pub fn store_with(directories: &[(&str, bool)]) -> MemorySettingsStore {
    let settings = directories.iter().map(|(name, is_expanded)| DirectorySetting {
        location: Location(name.to_string()),
        display_name: name.to_string(),
        is_expanded: *is_expanded,
    });
    MemorySettingsStore::with(Settings::with_directories(settings.collect()))
}

pub fn file_names(tree: &Tree, index: usize) -> Vec<&str> {
    tree.directories[index].files.iter().map(|file| file.name.as_str()).collect()
}

pub fn record_pieces(bytes: &[u8]) -> Vec<&[u8]> {
    let mut pieces = vec![&bytes[..8]];
    let mut position = 8;
    while position < bytes.len() {
        let length_bytes: [u8; 4] = bytes[position..position + 4].try_into().unwrap();
        let length = usize::try_from(u32::from_le_bytes(length_bytes)).unwrap();
        pieces.push(&bytes[position..position + length]);
        position += length;
    }
    pieces
}
