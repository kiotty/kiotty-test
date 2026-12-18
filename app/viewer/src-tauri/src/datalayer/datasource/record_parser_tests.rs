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

fn criteria_body_v2(depth: u8, criteria_type: u8, scenario_index: u32) -> Vec<u8> {
    let mut body = vec![0u8; 16];
    body.extend_from_slice(&[depth, 0, 0, 0]);
    for value in [0u32, 0, u32::MAX, 1] {
        body.extend_from_slice(&value.to_le_bytes());
    }
    body.extend_from_slice(&[criteria_type, 0, 0, 0]);
    body.extend_from_slice(&scenario_index.to_le_bytes());
    body.extend_from_slice(&[0u8; 4]);
    body.extend(text(b"description"));
    body
}

fn case_group_body(axis_count: u32, value_counts: [u16; 4], texts: usize) -> Vec<u8> {
    let mut body = Vec::new();
    for value in [0u32, 0, 2, 1, 7, axis_count] {
        body.extend_from_slice(&value.to_le_bytes());
    }
    for count in value_counts {
        body.extend_from_slice(&count.to_le_bytes());
    }
    for at in 0..texts {
        body.extend(text(format!("T{at}").as_bytes()));
    }
    body
}

fn scenario_body(number: u32) -> Vec<u8> {
    let mut body = Vec::new();
    for value in [0u32, 0, number, 12, 30, 0] {
        body.extend_from_slice(&value.to_le_bytes());
    }
    for value in [&b"Open"[..], b"f.cpp", b"f.cpp"] {
        body.extend(text(value));
    }
    body
}

#[test]
fn ut91_reads_case_groups_and_scenarios_and_rejects_broken_ones() {
    let group = record(12, &case_group_body(2, [2, 1, 0, 0], 3 + 2 + 3));
    let Ok(Parsed::Complete(Record::DefineCaseGroup(group), _)) = parse_record(&group, 0, 2) else {
        panic!("the case group is complete");
    };
    assert_eq!((group.id.as_str(), group.summary.as_str(), group.file.as_str()), ("T0", "T1", "T2"));
    assert_eq!(group.axis_names, ["T3", "T4"]);
    assert_eq!(group.axis_values, [vec!["T5", "T6"], vec!["T7"]]);
    assert_eq!((group.case_count, group.excluded_count, group.line), (2, 1, 7));
    let scenario = record(13, &scenario_body(2));
    let Ok(Parsed::Complete(Record::DefineScenario(scenario), _)) = parse_record(&scenario, 0, 2)
    else {
        panic!("the scenario is complete");
    };
    assert_eq!((scenario.number, scenario.name.as_str(), scenario.line, scenario.call_line), (2, "Open", 12, 30));

    let v1_test = record(2, &define_test_body(0, b"ID", b""));
    let Ok(Parsed::Complete(Record::DefineTest(test), _)) = parse_record(&v1_test, 0, 1) else {
        panic!("a version 1 test is complete");
    };
    assert_eq!((test.case_group_index, test.axis_value_indices), (u32::MAX, [u16::MAX; 4]));
    let Ok(Parsed::Complete(Record::DefineStep(step), _)) = parse_record(&record(4, &step_body(1)), 0, 1)
    else {
        panic!("a version 1 step is complete");
    };
    assert_eq!(step.scenario_index, u32::MAX);

    let broken = [
        record(12, &case_group_body(0, [1, 0, 0, 0], 3)),
        record(12, &case_group_body(5, [1, 1, 1, 1], 12)),
        record(12, &case_group_body(2, [2, 0, 0, 0], 7)),
        record(12, &case_group_body(2, [2, 1, 0, 0], 5)),
        record(13, &scenario_body(0)),
    ];
    for bytes in broken {
        assert_eq!(parse_record(&bytes, 96, 2), corrupted(96), "{bytes:?}");
    }
    let v1_wide_test = record(2, &[vec![0u8; 40], text(b"ID"), text(b""), text(b"")].concat());
    assert_eq!(parse_record(&v1_wide_test, 96, 1), corrupted(96));
}

#[test]
fn ut40_file_header_checks_magic_version_and_header_length() {
    let valid = file_header(b"KTEV", 1, 8);
    let header = FileHeader { format_version: 1 };
    assert_eq!(parse_file_header(&valid), Ok(Parsed::Complete(header, 8)));
    let other_magic = file_header(b"KTEX", 1, 8);
    assert_eq!(parse_file_header(&other_magic), Err(ErrorCode::NotTestFile));
    let second = file_header(b"KTEV", 2, 8);
    let header = FileHeader { format_version: 2 };
    assert_eq!(parse_file_header(&second), Ok(Parsed::Complete(header, 8)));
    let version = file_header(b"KTEV", 3, 8);
    let unsupported = ErrorCode::UnsupportedVersion { version: 3 };
    assert_eq!(parse_file_header(&version), Err(unsupported));
    let header_length = file_header(b"KTEV", 1, 16);
    assert_eq!(parse_file_header(&header_length), Err(ErrorCode::NotTestFile));
    assert_eq!(parse_file_header(&valid[..7]), Ok(Parsed::Incomplete));
}

#[test]
fn ut41_record_parser_handles_the_five_inputs() {
    assert_eq!(parse_record(&[], 0, 1), Ok(Parsed::Incomplete));

    let fixed = define_test_body(0, b"ID", b"").len() + 8;
    let summary = vec![b's'; MAX_RECORD_LENGTH - fixed];
    let longest = record(2, &define_test_body(0, b"ID", &summary));
    assert_eq!(longest.len(), MAX_RECORD_LENGTH);
    let Ok(Parsed::Complete(Record::DefineTest(test), length)) = parse_record(&longest, 0, 1) else {
        panic!("the longest record is complete");
    };
    assert_eq!((test.summary.len(), length), (summary.len(), MAX_RECORD_LENGTH));

    let mut too_long = longest[..8].to_vec();
    too_long[..4].copy_from_slice(&u32::try_from(MAX_RECORD_LENGTH + 8).unwrap().to_le_bytes());
    assert_eq!(parse_record(&too_long, 0, 1), corrupted(0));

    let with_null = record(2, &define_test_body(0, b"A\0B", b"summary"));
    let Ok(Parsed::Complete(Record::DefineTest(test), _)) = parse_record(&with_null, 0, 1) else {
        panic!("a null byte inside a string is kept");
    };
    assert_eq!(test.id, "A\0B");

    let broken_utf8 = record(2, &define_test_body(0, b"ID", &[0xC3, 0x28]));
    assert_eq!(parse_record(&broken_utf8, 0, 1), corrupted(0));
}

#[test]
fn ut42_waits_for_cut_records_skips_unknown_kinds_and_rejects_violations() {
    let step_change = record(9, &change_status_body(0, 1));
    assert_eq!(parse_record(&step_change[..7], 0, 1), Ok(Parsed::Incomplete));
    let empty_test = record(2, &[vec![0u8; 24], text(b""), text(b""), text(b"")].concat());
    assert_eq!(empty_test.len(), 48);
    assert_eq!(parse_record(&empty_test[..40], 0, 1), Ok(Parsed::Incomplete));
    assert!(matches!(parse_record(&empty_test, 0, 1), Ok(Parsed::Complete(_, 48))));
    assert!(matches!(parse_record(&record(4, &step_body(4)), 0, 1), Ok(Parsed::Complete(..))));
    let unknown = record(14, &[0u8; 16]);
    let complete = Parsed::Complete(Record::Unknown { kind: 14 }, 24);
    assert_eq!(parse_record(&unknown, 0, 2), Ok(complete));
    let old_kind = record(12, &[0u8; 16]);
    let complete = Parsed::Complete(Record::Unknown { kind: 12 }, 24);
    assert_eq!(parse_record(&old_kind, 0, 1), Ok(complete));
    let test_v2 = record(2, &[vec![0u8; 40], text(b""), text(b""), text(b"")].concat());
    assert_eq!(test_v2.len(), 64);
    assert_eq!(parse_record(&test_v2[..56], 0, 2), Ok(Parsed::Incomplete));
    assert!(matches!(parse_record(&test_v2, 0, 2), Ok(Parsed::Complete(_, 64))));
    let criteria_v2 = record(5, &criteria_body_v2(1, 0, u32::MAX));
    assert_eq!(parse_record(&criteria_v2[..48], 0, 2), Ok(Parsed::Incomplete));
    assert!(matches!(parse_record(&criteria_v2, 0, 2), Ok(Parsed::Complete(..))));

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
        assert_eq!(parse_record(&bytes, 96, 1), corrupted(96), "{bytes:?}");
    }
}
