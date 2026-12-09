#[cfg(not(target_os = "android"))]
pub mod directory_watcher;
pub mod picker;
pub mod signal;
pub mod ticker;

#[cfg(all(test, windows))]
mod watch_tests;
