use super::signal::Signal;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use notify::{Event, RecommendedWatcher, RecursiveMode, Watcher};
use std::path::Path;
use std::sync::mpsc::Sender;

pub struct DirectoryWatcher {
    watcher: RecommendedWatcher,
    watched: Vec<Location>,
}

impl DirectoryWatcher {
    pub fn new(sender: Sender<Signal>) -> Result<Self, ErrorCode> {
        let handler = move |result: notify::Result<Event>| {
            let Ok(event) = result else {
                return;
            };
            for directory in event.paths.iter().filter_map(|path| parent_location(path)) {
                let _ = sender.send(Signal::Directory(directory));
            }
        };
        let watcher = notify::recommended_watcher(handler).map_err(|_| ErrorCode::IoFailed)?;
        Ok(Self { watcher, watched: Vec::new() })
    }

    pub fn set_directories(&mut self, directories: &[Location]) {
        for old in self.watched.drain(..) {
            let _ = self.watcher.unwatch(Path::new(&old.0));
        }
        for directory in directories {
            let path = Path::new(&directory.0);
            if self.watcher.watch(path, RecursiveMode::NonRecursive).is_ok() {
                self.watched.push(directory.clone());
            }
        }
    }
}

fn parent_location(path: &Path) -> Option<Location> {
    let parent = path.parent()?.to_str()?;
    Some(Location(parent.to_string()))
}
