use super::fixture_support::{change_status_body, define_test_body, file_header, record, text};
use super::record_parser::{MAX_RECORD_LENGTH, parse_file_header, parse_record};
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::record::{FileHeader, Parsed, Record};

fn corrupted(offset: u64) -> Result<Parsed<Record>, ErrorCode> {
    Err(ErrorCode::CorruptedRecord { offset })
}

fn criteria_body(depth: u8, criteria_type: u8) -> Vec<u8> {
    let mut body = vec![0u8; 16];
    body.extend_from_slice(&[depth, 0, 0, 0]);
    for value in [0u32, 0, u32::MAX, 1] {
        body.extend_from_slice(&value.to_le_bytes());
    }
    body.extend_from_slice(&[criteria_type, 0, 0, 0]);
    body.extend(text(b"description"));
    body
}

fn step_body(depth: u8) -> Vec<u8> {
    let mut body = vec![0u8; 16];
    body.extend_from_slice(&[depth, 0, 0, 0]);
    for value in [0u32, 0, u32::MAX, 1, 0] {
        body.extend_from_slice(&value.to_le_bytes());
    }
    body.extend(text(b"description"));
    body
}

#[test]
fn ut40_file_header_checks_magic_version_and_header_length() {
    let valid = file_header(b"KTEV", 1, 8);
    let header = FileHeader { format_version: 1 };
    assert_eq!(parse_file_header(&valid), Ok(Parsed::Complete(header, 8)));
    let other_magic = file_header(b"KTEX", 1, 8);
    assert_eq!(parse_file_header(&other_magic), Err(ErrorCode::NotTestFile));
    let version = file_header(b"KTEV", 2, 8);
    let unsupported = ErrorCode::UnsupportedVersion { version: 2 };
    assert_eq!(parse_file_header(&version), Err(unsupported));
    let header_length = file_header(b"KTEV", 1, 16);
    assert_eq!(parse_file_header(&header_length), Err(ErrorCode::NotTestFile));
    assert_eq!(parse_file_header(&valid[..7]), Ok(Parsed::Incomplete));
}

#[test]
fn ut41_record_parser_handles_the_five_inputs() {
    assert_eq!(parse_record(&[], 0), Ok(Parsed::Incomplete));

    let fixed = define_test_body(0, b"ID", b"").len() + 8;
    let summary = vec![b's'; MAX_RECORD_LENGTH - fixed];
    let longest = record(2, &define_test_body(0, b"ID", &summary));
    assert_eq!(longest.len(), MAX_RECORD_LENGTH);
    let Ok(Parsed::Complete(Record::DefineTest(test), length)) = parse_record(&longest, 0) else {
        panic!("the longest record is complete");
    };
    assert_eq!((test.summary.len(), length), (summary.len(), MAX_RECORD_LENGTH));

    let mut too_long = longest[..8].to_vec();
    too_long[..4].copy_from_slice(&u32::try_from(MAX_RECORD_LENGTH + 8).unwrap().to_le_bytes());
    assert_eq!(parse_record(&too_long, 0), corrupted(0));

    let with_null = record(2, &define_test_body(0, b"A\0B", b"summary"));
    let Ok(Parsed::Complete(Record::DefineTest(test), _)) = parse_record(&with_null, 0) else {
        panic!("a null byte inside a string is kept");
    };
    assert_eq!(test.id, "A\0B");

    let broken_utf8 = record(2, &define_test_body(0, b"ID", &[0xC3, 0x28]));
    assert_eq!(parse_record(&broken_utf8, 0), corrupted(0));
}

#[test]
fn ut42_waits_for_cut_records_skips_unknown_kinds_and_rejects_violations() {
    let step_change = record(9, &change_status_body(0, 1));
    assert_eq!(parse_record(&step_change[..7], 0), Ok(Parsed::Incomplete));
    let empty_test = record(2, &[vec![0u8; 24], text(b""), text(b""), text(b"")].concat());
    assert_eq!(empty_test.len(), 48);
    assert_eq!(parse_record(&empty_test[..40], 0), Ok(Parsed::Incomplete));
    assert!(matches!(parse_record(&empty_test, 0), Ok(Parsed::Complete(_, 48))));
    assert!(matches!(parse_record(&record(4, &step_body(4)), 0), Ok(Parsed::Complete(..))));
    let unknown = record(12, &[0u8; 16]);
    let complete = Parsed::Complete(Record::Unknown { kind: 12 }, 24);
    assert_eq!(parse_record(&unknown, 0), Ok(complete));

    let mut not_aligned = step_change.clone();
    not_aligned[0] = 12;
    let mut too_short = step_change.clone();
    too_short[0] = 4;
    let longer_body = record(9, &[change_status_body(0, 1), vec![0u8; 8]].concat());
    let mut string_overflow = record(6, &[vec![0u8; 8], text(b"suite")].concat());
    string_overflow[16] = 200;
    let broken = [
        not_aligned,
        too_short,
        longer_body,
        string_overflow,
        record(7, &change_status_body(0, 9)),
        record(4, &step_body(5)),
        record(5, &criteria_body(1, 14)),
    ];
    for bytes in broken {
        assert_eq!(parse_record(&bytes, 96), corrupted(96), "{bytes:?}");
    }
}
