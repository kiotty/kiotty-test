use super::signal::Signal;
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::mpsc::Sender;
use std::time::Duration;

pub const ACTIVE_FILE_INTERVAL: Duration = Duration::from_millis(250);
pub const DIRECTORY_INTERVAL: Duration = Duration::from_secs(2);

pub struct Ticker {
    is_stopped: Arc<AtomicBool>,
}

impl Ticker {
    pub fn start(sender: Sender<Signal>) -> Self {
        let is_stopped = Arc::new(AtomicBool::new(false));
        spawn_every(ACTIVE_FILE_INTERVAL, Signal::ActiveFile, sender.clone(), is_stopped.clone());
        spawn_every(DIRECTORY_INTERVAL, Signal::AllDirectories, sender, is_stopped.clone());
        Self { is_stopped }
    }
}

impl Drop for Ticker {
    fn drop(&mut self) {
        self.is_stopped.store(true, Ordering::SeqCst);
    }
}

fn spawn_every(interval: Duration, signal: Signal, sender: Sender<Signal>, stop: Arc<AtomicBool>) {
    std::thread::spawn(move || {
        while !stop.load(Ordering::SeqCst) {
            std::thread::sleep(interval);
            if stop.load(Ordering::SeqCst) || sender.send(signal.clone()).is_err() {
                return;
            }
        }
    });
}
