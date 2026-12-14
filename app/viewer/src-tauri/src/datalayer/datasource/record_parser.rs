use super::record_values::{
    criteria_status, criteria_type, exit_code, read_number, read_text, skip, step_status,
    test_kind, test_status,
};
use crate::core::byte_reader::ByteReader;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::record::{
    BeginRun, ChangeCriteriaStatus, ChangeStatus, DefineCriteria, DefinePreCondition, DefineStep,
    DefineSuite, DefineTest, EndRun, FileHeader, Parsed, Record,
};

pub const FILE_HEADER_LENGTH: usize = 8;
pub const RECORD_HEADER_LENGTH: usize = 8;
pub const RECORD_ALIGNMENT: usize = 8;
// CR-012: value strings have no length limit any more; the limit only stops a broken length header from taking memory.
pub const MAX_RECORD_LENGTH: usize = 64 * 1024 * 1024;
pub const FORMAT_VERSION: u16 = 1;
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

pub fn parse_record(bytes: &[u8], offset: u64) -> Result<Parsed<Record>, ErrorCode> {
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
    let record = parse_body(kind, &mut body).ok_or(corrupted)?;
    if body.remaining() >= RECORD_ALIGNMENT && !matches!(record, Record::Unknown { .. }) {
        return Err(corrupted);
    }
    Ok(Parsed::Complete(record, length))
}

fn is_valid_length(length: usize) -> bool {
    (RECORD_HEADER_LENGTH..=MAX_RECORD_LENGTH).contains(&length) && length % RECORD_ALIGNMENT == 0
}

fn parse_body(kind: u16, body: &mut ByteReader) -> Option<Record> {
    match kind {
        1 => parse_begin_run(body),
        2 => parse_define_test(body),
        3 => parse_define_pre_condition(body),
        4 => parse_define_step(body),
        5 => parse_define_criteria(body),
        6 => parse_define_suite(body),
        7 => parse_change(body, test_status).map(Record::ChangeTestStatus),
        8 => parse_change(body, criteria_status).map(Record::ChangePreConditionStatus),
        9 => parse_change(body, step_status).map(Record::ChangeStepStatus),
        10 => parse_change_criteria(body),
        11 => parse_end_run(body),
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

fn parse_define_test(body: &mut ByteReader) -> Option<Record> {
    let suite_mask = body.u64()?;
    let test_index = body.u32()?;
    let target_test_index = body.u32()?;
    let line = body.u32()?;
    let kind = test_kind(body.u8()?)?;
    skip(body, 3)?;
    Some(Record::DefineTest(DefineTest {
        suite_mask,
        test_index,
        target_test_index,
        line,
        kind,
        id: read_text(body)?,
        summary: read_text(body)?,
        file: read_text(body)?,
    }))
}

fn parse_define_pre_condition(body: &mut ByteReader) -> Option<Record> {
    let record = DefinePreCondition {
        number: read_number(body)?,
        pre_condition_index: body.u32()?,
        test_index: body.u32()?,
        target_test_index: body.u32()?,
        parent_index: body.u32()?,
    };
    skip(body, 4)?;
    Some(Record::DefinePreCondition(record))
}

fn parse_define_step(body: &mut ByteReader) -> Option<Record> {
    let number = read_number(body)?;
    let step_index = body.u32()?;
    let test_index = body.u32()?;
    let parent_index = body.u32()?;
    let line = body.u32()?;
    skip(body, 4)?;
    Some(Record::DefineStep(DefineStep {
        number,
        step_index,
        test_index,
        parent_index,
        line,
        description: read_text(body)?,
    }))
}

fn parse_define_criteria(body: &mut ByteReader) -> Option<Record> {
    let number = read_number(body)?;
    let criteria_index = body.u32()?;
    let test_index = body.u32()?;
    let parent_index = body.u32()?;
    let line = body.u32()?;
    let criteria_type = criteria_type(body.u8()?)?;
    skip(body, 3)?;
    Some(Record::DefineCriteria(DefineCriteria {
        number,
        criteria_index,
        test_index,
        parent_index,
        line,
        criteria_type,
        description: read_text(body)?,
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
