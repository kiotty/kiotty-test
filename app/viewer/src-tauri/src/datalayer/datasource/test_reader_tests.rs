use super::fixture_support::{
    begin_run_record, change_status_body, define_test_body, file_header, read_fixture, record,
};
use super::test_reader::{HEAD_LENGTH, TestReader};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::test_run::{FileState, file_state, summarize};
use crate::domain::repository::run_reader::RunReader;
use std::collections::BTreeSet;

fn feed_in_pieces(bytes: &[u8], sizes: &mut dyn FnMut() -> usize) -> (TestReader, BTreeSet<u32>) {
    let mut reader = TestReader::new();
    let mut changed = BTreeSet::new();
    let mut position = 0;
    while position < bytes.len() {
        let end = (position + sizes()).min(bytes.len());
        changed.extend(reader.feed(&bytes[position..end]).expect("the fixture is valid"));
        position = end;
    }
    (reader, changed)
}

#[test]
fn ut46_any_split_gives_the_same_model_as_one_read() {
    let bytes = read_fixture("failed.ktf");
    let (whole, whole_changed) = feed_in_pieces(&bytes, &mut || usize::MAX / 2);
    let (single, single_changed) = feed_in_pieces(&bytes, &mut || 1);
    let mut seed: u32 = 20261209;
    let mut random = || {
        seed = seed.wrapping_mul(1_103_515_245).wrapping_add(12_345);
        usize::try_from(seed >> 16).unwrap() % 37 + 1
    };
    let (pieces, pieces_changed) = feed_in_pieces(&bytes, &mut random);
    assert_eq!(single.run(), whole.run());
    assert_eq!(pieces.run(), whole.run());
    assert_eq!(single_changed, whole_changed);
    assert_eq!(pieces_changed, whole_changed);
    assert_eq!(whole_changed.len(), whole.run().tests.len());
    for reader in [&whole, &single, &pieces] {
        assert_eq!(reader.pending(), 0);
        assert_eq!(reader.offset(), u64::try_from(bytes.len()).unwrap());
    }
}

fn head_of(bytes: &[u8]) -> &[u8] {
    &bytes[..HEAD_LENGTH.min(bytes.len())]
}

#[test]
fn ut47_restart_when_the_file_shrinks_or_its_head_changes() {
    let running = read_fixture("running.ktf");
    let mut reader = TestReader::new();
    reader.feed(&running).unwrap();
    let size = u64::try_from(running.len()).unwrap();
    assert!(!reader.needs_restart(size, head_of(&running)));
    let header_only = file_header(b"KTEV", 1, 8);
    assert!(reader.needs_restart(8, &header_only));
    let passed = read_fixture("passed.ktf");
    assert!(passed.len() > running.len());
    assert!(reader.needs_restart(u64::try_from(passed.len()).unwrap(), head_of(&passed)));
    let mut restarted = TestReader::new();
    restarted.feed(&header_only).unwrap();
    assert!(restarted.run().tests.is_empty());
}

#[test]
fn ut47_corrupted_record_keeps_the_tests_before_it() {
    let mut bytes = file_header(b"KTEV", 1, 8);
    bytes.extend(begin_run_record(1, 3));
    for index in 0..3u32 {
        bytes.extend(record(2, &define_test_body(index, b"T0", b"sum")));
    }
    assert_eq!(bytes.len(), 200);
    bytes.extend(record(7, &change_status_body(9, 1)));
    let mut reader = TestReader::new();
    let corrupted = Err(ErrorCode::CorruptedRecord { offset: 200 });
    assert_eq!(reader.feed(&bytes), corrupted);
    assert_eq!(reader.run().tests.len(), 3);
    assert_eq!(reader.feed(&[0u8; 8]), corrupted);
}

#[test]
fn ut47_summary_and_file_state_of_each_fixture() {
    let states = [
        ("passed.ktf", FileState::AllPassed),
        ("failed.ktf", FileState::HasFailure),
        ("running.ktf", FileState::Running),
        ("suites.ktf", FileState::AllPassed),
    ];
    for (name, expected) in states {
        let mut reader = TestReader::new();
        reader.feed(&read_fixture(name)).unwrap();
        assert_eq!(file_state(&summarize(reader.run())), expected, "{name}");
    }
    let mut running = TestReader::new();
    running.feed(&read_fixture("running.ktf")).unwrap();
    let summary = summarize(running.run());
    assert_eq!((summary.running, summary.is_ended), (1, false));
    let mut empty = TestReader::new();
    empty.feed(&file_header(b"KTEV", 1, 8)).unwrap();
    assert_eq!(file_state(&summarize(empty.run())), FileState::Unknown);
}
