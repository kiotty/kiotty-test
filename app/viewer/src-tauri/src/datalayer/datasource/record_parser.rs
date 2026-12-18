use super::record_values::{
    criteria_status, criteria_type, exit_code, read_number, read_text, skip, step_status,
    test_kind, test_status,
};
use crate::core::byte_reader::ByteReader;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::record::{
    BeginRun, ChangeCriteriaStatus, ChangeStatus, DefineCaseGroup, DefineCriteria,
    DefinePreCondition, DefineScenario, DefineStep, DefineSuite, DefineTest, EndRun, FileHeader,
    INVALID_INDEX, INVALID_ROW, MAX_CASE_AXIS_COUNT, Parsed, Record,
};

pub const FILE_HEADER_LENGTH: usize = 8;
pub const RECORD_HEADER_LENGTH: usize = 8;
pub const RECORD_ALIGNMENT: usize = 8;
// CR-012: value strings have no length limit any more; the limit only stops a broken length header from taking memory.
pub const MAX_RECORD_LENGTH: usize = 64 * 1024 * 1024;
// CR-017: version 2 adds case groups and scenarios; version 1 files still open (DSN-51).
pub const FORMAT_VERSION: u16 = 2;
const CASES_VERSION: u16 = 2;
const MAGIC: &[u8; 4] = b"KTEV";

pub fn parse_file_header(bytes: &[u8]) -> Result<Parsed<FileHeader>, ErrorCode> {
    let mut reader = ByteReader::new(bytes);
    let (Some(magic), Some(format_version), Some(header_length)) =
        (reader.take(4), reader.u16(), reader.u16())
    else {
        return Ok(Parsed::Incomplete);
    };
    if magic != MAGIC || usize::from(header_length) != RECORD_HEADER_LENGTH {
        return Err(ErrorCode::NotTestFile);
    }
    if format_version > FORMAT_VERSION {
        return Err(ErrorCode::UnsupportedVersion { version: format_version });
    }
    Ok(Parsed::Complete(FileHeader { format_version }, FILE_HEADER_LENGTH))
}

pub fn parse_record(bytes: &[u8], offset: u64, version: u16) -> Result<Parsed<Record>, ErrorCode> {
    let corrupted = ErrorCode::CorruptedRecord { offset };
    let mut reader = ByteReader::new(bytes);
    let (Some(length), Some(kind), Some(_)) = (reader.u32(), reader.u16(), reader.u16()) else {
        return Ok(Parsed::Incomplete);
    };
    let length = usize::try_from(length).map_err(|_| corrupted)?;
    if !is_valid_length(length) {
        return Err(corrupted);
    }
    let Some(body) = reader.take(length - RECORD_HEADER_LENGTH) else {
        return Ok(Parsed::Incomplete);
    };
    let mut body = ByteReader::new(body);
    let record = parse_body(kind, &mut body, version >= CASES_VERSION).ok_or(corrupted)?;
    if body.remaining() >= RECORD_ALIGNMENT && !matches!(record, Record::Unknown { .. }) {
        return Err(corrupted);
    }
    Ok(Parsed::Complete(record, length))
}

fn is_valid_length(length: usize) -> bool {
    (RECORD_HEADER_LENGTH..=MAX_RECORD_LENGTH).contains(&length) && length % RECORD_ALIGNMENT == 0
}

fn parse_body(kind: u16, body: &mut ByteReader, has_cases: bool) -> Option<Record> {
    match kind {
        1 => parse_begin_run(body),
        2 => parse_define_test(body, has_cases),
        3 => parse_define_pre_condition(body, has_cases),
        4 => parse_define_step(body, has_cases),
        5 => parse_define_criteria(body, has_cases),
        6 => parse_define_suite(body),
        7 => parse_change(body, test_status).map(Record::ChangeTestStatus),
        8 => parse_change(body, criteria_status).map(Record::ChangePreConditionStatus),
        9 => parse_change(body, step_status).map(Record::ChangeStepStatus),
        10 => parse_change_criteria(body),
        11 => parse_end_run(body),
        12 if has_cases => parse_define_case_group(body),
        13 if has_cases => parse_define_scenario(body),
        _ => Some(Record::Unknown { kind }),
    }
}

fn parse_begin_run(body: &mut ByteReader) -> Option<Record> {
    Some(Record::BeginRun(BeginRun {
        started_at_milliseconds: body.u64()?,
        test_count: body.u32()?,
        suite_count: body.u32()?,
    }))
}

// Version 1 files have no scenario index; their padding reads as "none".
fn read_scenario_index(body: &mut ByteReader, has_cases: bool) -> Option<u32> {
    let value = body.u32()?;
    Some(if has_cases { value } else { INVALID_INDEX })
}

fn parse_define_test(body: &mut ByteReader, has_cases: bool) -> Option<Record> {
    let suite_mask = body.u64()?;
    let test_index = body.u32()?;
    let target_test_index = body.u32()?;
    let line = body.u32()?;
    let kind = test_kind(body.u8()?)?;
    skip(body, 3)?;
    let mut case_group_index = INVALID_INDEX;
    let mut axis_value_indices = [INVALID_ROW; MAX_CASE_AXIS_COUNT];
    if has_cases {
        case_group_index = body.u32()?;
        for value in axis_value_indices.iter_mut() {
            *value = body.u16()?;
        }
        skip(body, 4)?;
    }
    Some(Record::DefineTest(DefineTest {
        suite_mask,
        test_index,
        target_test_index,
        line,
        kind,
        case_group_index,
        axis_value_indices,
        id: read_text(body)?,
        summary: read_text(body)?,
        file: read_text(body)?,
    }))
}

fn parse_define_pre_condition(body: &mut ByteReader, has_cases: bool) -> Option<Record> {
    let record = DefinePreCondition {
        number: read_number(body)?,
        pre_condition_index: body.u32()?,
        test_index: body.u32()?,
        target_test_index: body.u32()?,
        parent_index: body.u32()?,
        scenario_index: read_scenario_index(body, has_cases)?,
    };
    Some(Record::DefinePreCondition(record))
}

fn parse_define_step(body: &mut ByteReader, has_cases: bool) -> Option<Record> {
    let number = read_number(body)?;
    let step_index = body.u32()?;
    let test_index = body.u32()?;
    let parent_index = body.u32()?;
    let line = body.u32()?;
    let scenario_index = read_scenario_index(body, has_cases)?;
    Some(Record::DefineStep(DefineStep {
        number,
        step_index,
        test_index,
        parent_index,
        line,
        scenario_index,
        description: read_text(body)?,
    }))
}

fn parse_define_criteria(body: &mut ByteReader, has_cases: bool) -> Option<Record> {
    let number = read_number(body)?;
    let criteria_index = body.u32()?;
    let test_index = body.u32()?;
    let parent_index = body.u32()?;
    let line = body.u32()?;
    let criteria_type = criteria_type(body.u8()?)?;
    skip(body, 3)?;
    let mut scenario_index = INVALID_INDEX;
    if has_cases {
        scenario_index = body.u32()?;
        skip(body, 4)?;
    }
    Some(Record::DefineCriteria(DefineCriteria {
        number,
        criteria_index,
        test_index,
        parent_index,
        line,
        criteria_type,
        scenario_index,
        description: read_text(body)?,
    }))
}

fn parse_define_case_group(body: &mut ByteReader) -> Option<Record> {
    let case_group_index = body.u32()?;
    let first_test_index = body.u32()?;
    let case_count = body.u32()?;
    let excluded_count = body.u32()?;
    let line = body.u32()?;
    let axis_count = usize::try_from(body.u32()?).ok()?;
    let mut value_counts = [0u16; MAX_CASE_AXIS_COUNT];
    for value in value_counts.iter_mut() {
        *value = body.u16()?;
    }
    if !(1..=MAX_CASE_AXIS_COUNT).contains(&axis_count)
        || value_counts[..axis_count].contains(&0)
    {
        return None;
    }
    let id = read_text(body)?;
    let summary = read_text(body)?;
    let file = read_text(body)?;
    let axis_names = (0..axis_count).map(|_| read_text(body)).collect::<Option<Vec<_>>>()?;
    let mut axis_values = Vec::with_capacity(axis_count);
    for &count in &value_counts[..axis_count] {
        axis_values.push((0..count).map(|_| read_text(body)).collect::<Option<Vec<_>>>()?);
    }
    Some(Record::DefineCaseGroup(DefineCaseGroup {
        case_group_index,
        first_test_index,
        case_count,
        excluded_count,
        line,
        id,
        summary,
        file,
        axis_names,
        axis_values,
    }))
}

fn parse_define_scenario(body: &mut ByteReader) -> Option<Record> {
    let scenario_index = body.u32()?;
    let test_index = body.u32()?;
    let number = body.u32()?;
    let line = body.u32()?;
    let call_line = body.u32()?;
    skip(body, 4)?;
    if number == 0 {
        return None;
    }
    Some(Record::DefineScenario(DefineScenario {
        scenario_index,
        test_index,
        number,
        line,
        call_line,
        name: read_text(body)?,
        file: read_text(body)?,
        call_file: read_text(body)?,
    }))
}

fn parse_define_suite(body: &mut ByteReader) -> Option<Record> {
    let suite_index = body.u32()?;
    skip(body, 4)?;
    Some(Record::DefineSuite(DefineSuite { suite_index, name: read_text(body)? }))
}

fn parse_change<Status>(
    body: &mut ByteReader,
    convert: fn(u8) -> Option<Status>,
) -> Option<ChangeStatus<Status>> {
    let index = body.u32()?;
    let status = convert(body.u8()?)?;
    skip(body, 3)?;
    Some(ChangeStatus { index, status })
}

fn parse_change_criteria(body: &mut ByteReader) -> Option<Record> {
    let criteria_index = body.u32()?;
    let step_index = body.u32()?;
    let status = criteria_status(body.u8()?)?;
    skip(body, 7)?;
    Some(Record::ChangeCriteriaStatus(ChangeCriteriaStatus {
        criteria_index,
        step_index,
        status,
        actual: read_text(body)?,
        expected: read_text(body)?,
        expected2: read_text(body)?,
        delta: read_text(body)?,
    }))
}

fn parse_end_run(body: &mut ByteReader) -> Option<Record> {
    let passed_count = body.u32()?;
    let failed_count = body.u32()?;
    let exit_code = exit_code(body.u32()?)?;
    skip(body, 4)?;
    Some(Record::EndRun(EndRun { passed_count, failed_count, exit_code }))
}
