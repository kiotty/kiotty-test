use crate::datalayer::repository::json_settings_store::JsonSettingsStore;
use crate::domain::repository::file_source::FileSource;
use crate::infra::signal::Signal;
use crate::infra::ticker::Ticker;
use crate::presentation::handler::commands;
use crate::presentation::handler::context::{ViewerContext, WatchDirectories};
use crate::presentation::handler::events::TauriSink;
use crate::presentation::handler::signal_handler::{read_active_file, scan_directories};
use std::sync::Arc;
use std::sync::mpsc::{Receiver, Sender, channel};
use tauri::{AppHandle, Manager};

struct Background {
    _ticker: Ticker,
}

pub fn run_app() {
    let builder = tauri::Builder::default().plugin(tauri_plugin_saf::init());
    #[cfg(not(target_os = "android"))]
    let builder = builder.plugin(tauri_plugin_dialog::init());
    builder
        .setup(|app| {
            start(app.handle());
            Ok(())
        })
        .invoke_handler(tauri::generate_handler![
            commands::load_tree,
            commands::add_directory,
            commands::remove_directory,
            commands::move_directory,
            commands::set_expanded,
            commands::activate_file,
            commands::deactivate_file,
            commands::delete_file,
        ])
        .run(tauri::generate_context!())
        .expect("cannot start the viewer");
}

fn start(app: &AppHandle) {
    let (sender, receiver) = channel();
    let directory = app.path().app_data_dir().unwrap_or_default();
    let store = Arc::new(JsonSettingsStore::new(directory));
    let context = ViewerContext::start(file_source(app), store, watcher(sender.clone()));
    app.manage(context);
    app.manage(Background { _ticker: Ticker::start(sender.clone()) });
    let _ = sender.send(Signal::AllDirectories);
    let handle = app.clone();
    std::thread::spawn(move || handle_signals(&handle, &receiver));
}

fn handle_signals(app: &AppHandle, receiver: &Receiver<Signal>) {
    let context = app.state::<ViewerContext>();
    let sink = TauriSink(app.clone());
    while let Ok(first) = receiver.recv() {
        for signal in drain(first, receiver) {
            dispatch(&context, &sink, &signal);
        }
    }
}

fn drain(first: Signal, receiver: &Receiver<Signal>) -> Vec<Signal> {
    let mut signals = vec![first];
    for signal in receiver.try_iter() {
        if !signals.contains(&signal) {
            signals.push(signal);
        }
    }
    signals
}

fn dispatch(context: &ViewerContext, sink: &TauriSink, signal: &Signal) {
    match signal {
        Signal::ActiveFile => read_active_file(context, sink),
        Signal::AllDirectories => scan_directories(context, sink, None),
        #[cfg(not(target_os = "android"))]
        Signal::Directory(location) => scan_directories(context, sink, Some(location)),
    }
}

#[cfg(not(target_os = "android"))]
fn file_source(_app: &AppHandle) -> Arc<dyn FileSource> {
    use crate::datalayer::repository::native_file_source::NativeFileSource;
    Arc::new(NativeFileSource)
}

#[cfg(target_os = "android")]
fn file_source(app: &AppHandle) -> Arc<dyn FileSource> {
    use crate::datalayer::repository::saf_file_source::SafFileSource;
    Arc::new(SafFileSource::new(app.clone()))
}

#[cfg(not(target_os = "android"))]
fn watcher(sender: Sender<Signal>) -> WatchDirectories {
    use crate::infra::directory_watcher::DirectoryWatcher;
    use std::sync::Mutex;
    let Ok(watcher) = DirectoryWatcher::new(sender) else {
        return Box::new(|_| {});
    };
    let watcher = Mutex::new(watcher);
    Box::new(move |locations| {
        if let Ok(mut watcher) = watcher.lock() {
            watcher.set_directories(locations);
        }
    })
}

#[cfg(target_os = "android")]
fn watcher(_sender: Sender<Signal>) -> WatchDirectories {
    Box::new(|_| {})
}
