use super::context::ViewerContext;
use super::directory_handler::{load_tree, move_directory, remove_directory};
use super::events::ViewerEvent;
use super::file_handler::{activate_file, delete_file};
use super::flow_support::{RecordingSink, file_names, record_pieces, start_context, store_with};
use super::ipc_values::{FileGone, TestRow, Tree};
use super::signal_handler::{read_active_file, scan_directories};
use crate::datalayer::datasource::fixture_support::{
    begin_run_record, change_status_body, define_test_body, file_header, read_fixture, record,
};
use crate::datalayer::datasource::test_reader::TestReader;
use crate::datalayer::repository::memory_settings_store::MemorySettingsStore;
use crate::datalayer::repository::mock_file_source::MockFileSource;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::entity::test_run::FileState;
use crate::domain::repository::file_source::FileSource;
use crate::domain::repository::run_reader::RunReader;
use std::collections::BTreeMap;

fn location(text: &str) -> Location {
    Location(text.to_string())
}

#[test]
fn ut63_start_restores_directories_and_marks_only_the_missing_ones() {
    let files = MockFileSource::default();
    files.write("P/p.ktf", &read_fixture("passed.ktf"));
    files.write("R/r.ktf", &read_fixture("passed.ktf"));
    files.deny("R");
    let store = store_with(&[("P", true), ("Q", true), ("R", false)]);
    let context = start_context(&files, &store);
    scan_directories(&context, &RecordingSink::default(), None);
    let tree = load_tree(&context);
    let shown: Vec<(&str, bool, Option<ErrorCode>)> = tree
        .directories
        .iter()
        .map(|directory| (directory.location.as_str(), directory.is_expanded, directory.error))
        .collect();
    let expected = [
        ("P", true, None),
        ("Q", true, Some(ErrorCode::DirectoryNotFound)),
        ("R", false, Some(ErrorCode::AccessDenied)),
    ];
    assert_eq!(shown, expected);
    assert_eq!(file_names(&tree, 0), ["p.ktf"]);
    assert!(context.lock().active.is_none());
}

fn run_file_state(tree: &Tree) -> FileState {
    tree.directories[0].files.iter().find(|file| file.name == "run.ktf").unwrap().state
}

#[derive(Default)]
struct Observed {
    model: BTreeMap<u32, TestRow>,
    states: Vec<FileState>,
}

impl Observed {
    fn take_rows(&mut self, rows: Vec<TestRow>) -> usize {
        let count = rows.len();
        self.model.extend(rows.into_iter().map(|row| (row.index, row)));
        count
    }

    fn take_events(&mut self, events: Vec<ViewerEvent>) -> usize {
        let mut row_count = 0;
        for event in events {
            match event {
                ViewerEvent::RunChanged(run) => row_count += self.take_rows(run.rows),
                ViewerEvent::TreeChanged(tree) => self.states.push(run_file_state(&tree)),
                other => panic!("unexpected {other:?}"),
            }
        }
        row_count
    }
}

fn header_only_run(header: &[u8]) -> (MockFileSource, ViewerContext, RecordingSink) {
    let files = MockFileSource::default();
    files.write("W/run.ktf", header);
    let context = start_context(&files, &store_with(&[("W", true)]));
    let sink = RecordingSink::default();
    scan_directories(&context, &sink, None);
    (files, context, sink)
}

#[test]
fn ut64_appended_active_file_sends_only_changed_rows() {
    let bytes = read_fixture("failed.ktf");
    let pieces = record_pieces(&bytes);
    let (files, context, sink) = header_only_run(pieces[0]);
    let mut observed = Observed::default();
    observed.take_rows(activate_file(&context, location("W/run.ktf")).unwrap().rows);
    let mut reference = TestReader::new();
    reference.feed(pieces[0]).unwrap();
    for chunk in pieces[1..].chunks(3) {
        let appended = chunk.concat();
        files.append("W/run.ktf", &appended);
        let changed = reference.feed(&appended).unwrap();
        read_active_file(&context, &sink);
        scan_directories(&context, &sink, None);
        assert_eq!(observed.take_events(sink.take()), changed.len());
    }
    let full = activate_file(&context, location("W/run.ktf")).unwrap();
    assert_eq!(observed.model.into_values().collect::<Vec<_>>(), full.rows);
    assert_eq!((full.summary.total, full.summary.failed), (19, 16));
    observed.states.retain(|state| *state != FileState::Unknown);
    assert_eq!(observed.states.first(), Some(&FileState::Running));
    assert_eq!(observed.states.last(), Some(&FileState::HasFailure));
}

fn corrupted_at_200() -> Vec<u8> {
    let mut bytes = file_header(b"KTEV", 1, 8);
    bytes.extend(begin_run_record(1, 3));
    for index in 0..3u32 {
        bytes.extend(record(2, &define_test_body(index, b"T0", b"sum")));
    }
    bytes.extend(record(7, &change_status_body(9, 1)));
    bytes
}

#[test]
fn ut64_corrupted_and_deleted_active_files_are_reported() {
    let files = MockFileSource::default();
    files.write("W/bad.ktf", &corrupted_at_200());
    let context = start_context(&files, &store_with(&[("W", true)]));
    let sink = RecordingSink::default();
    scan_directories(&context, &sink, None);
    sink.take();
    let snapshot = activate_file(&context, location("W/bad.ktf")).unwrap();
    assert_eq!(snapshot.error, Some(ErrorCode::CorruptedRecord { offset: 200 }));
    assert_eq!(snapshot.rows.len(), 3);

    files.delete(&location("W/bad.ktf")).unwrap();
    read_active_file(&context, &sink);
    scan_directories(&context, &sink, None);
    let events = sink.take();
    let gone = ViewerEvent::FileGone(FileGone { location: "W/bad.ktf".to_string() });
    assert_eq!(events[0], gone);
    let ViewerEvent::TreeChanged(tree) = &events[1] else {
        panic!("expected a tree change, got {:?}", events[1]);
    };
    assert!(file_names(tree, 0).is_empty());
    assert!(context.lock().active.is_none());
}

fn two_directories() -> (MockFileSource, MemorySettingsStore, ViewerContext, RecordingSink) {
    let passed = read_fixture("passed.ktf");
    let files = MockFileSource::default();
    files.write("A/a1.ktf", &passed);
    files.write("A/a2.ktf", &passed);
    files.write("B/b1.ktf", &passed);
    files.lock_file("B/b1.ktf");
    let store = store_with(&[("A", true), ("B", true)]);
    let context = start_context(&files, &store);
    let sink = RecordingSink::default();
    scan_directories(&context, &sink, None);
    sink.take();
    (files, store, context, sink)
}

#[test]
fn ut65_delete_remove_and_move_leave_the_tree_and_settings_equal() {
    let (files, store, context, sink) = two_directories();
    delete_file(&context, &sink, location("A/a1.ktf")).unwrap();
    let Some(ViewerEvent::TreeChanged(tree)) = sink.take().pop() else {
        panic!("expected a tree change");
    };
    assert_eq!(file_names(&tree, 0), ["a2.ktf"]);
    let saved = store.saved();
    assert_eq!(delete_file(&context, &sink, location("B/b1.ktf")), Err(ErrorCode::FileInUse));
    assert_eq!((load_tree(&context), store.saved()), (tree, saved));

    let moved = move_directory(&context, 1, 0).unwrap();
    let order: Vec<&str> = moved.directories.iter().map(|d| d.location.as_str()).collect();
    assert_eq!(order, ["B", "A"]);
    let removed = remove_directory(&context, 1).unwrap();
    assert_eq!(removed.directories.len(), 1);
    assert_eq!(removed.directories[0].location, "B");

    let restarted = start_context(&files, &store);
    scan_directories(&restarted, &RecordingSink::default(), None);
    assert_eq!(load_tree(&restarted), removed);
}
