use super::directory_watcher::DirectoryWatcher;
use super::signal::Signal;
use super::ticker::Ticker;
use crate::core::test_directory::TestDirectory;
use crate::domain::entity::file_entry::Location;
use std::sync::mpsc::{Receiver, channel};
use std::time::{Duration, Instant};

fn wait_for(receiver: &Receiver<Signal>, wanted: &Signal, limit: Duration) -> bool {
    let deadline = Instant::now() + limit;
    while let Some(left) = deadline.checked_duration_since(Instant::now()) {
        match receiver.recv_timeout(left) {
            Ok(signal) if &signal == wanted => return true,
            Ok(_) => {}
            Err(_) => return false,
        }
    }
    false
}

#[test]
fn ut52_ticker_signals_without_notifications() {
    let directory = TestDirectory::new("ut52-ticker");
    let (sender, receiver) = channel();
    let ticker = Ticker::start(sender);
    std::fs::write(directory.file("active.ktf"), b"appended").unwrap();
    let active = wait_for(&receiver, &Signal::ActiveFile, Duration::from_millis(500));
    assert!(active);
    std::fs::write(directory.file("new.ktf"), b"").unwrap();
    let all = wait_for(&receiver, &Signal::AllDirectories, Duration::from_secs(4));
    assert!(all);
    drop(ticker);
}

#[test]
fn ut52_watcher_brings_the_directory_check_forward() {
    let directory = TestDirectory::new("ut52-watch");
    let location = Location(directory.path().to_str().unwrap().to_string());
    let (sender, receiver) = channel();
    let mut watcher = DirectoryWatcher::new(sender).unwrap();
    watcher.set_directories(std::slice::from_ref(&location));
    std::fs::write(directory.file("new.ktf"), b"").unwrap();
    assert!(wait_for(&receiver, &Signal::Directory(location), Duration::from_secs(1)));
}
