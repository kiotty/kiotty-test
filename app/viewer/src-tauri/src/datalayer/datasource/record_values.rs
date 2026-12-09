use crate::core::byte_reader::ByteReader;
use crate::domain::entity::record::{
    CriteriaStatus, CriteriaType, ExitCode, MAX_NUMBER_DEPTH, Number, StepStatus, TestKind,
    TestStatus,
};

pub fn read_text(reader: &mut ByteReader) -> Option<String> {
    let length = usize::try_from(reader.u32()?).ok()?;
    let bytes = reader.take(length)?;
    String::from_utf8(bytes.to_vec()).ok()
}

pub fn read_number(reader: &mut ByteReader) -> Option<Number> {
    let mut values = [0u32; MAX_NUMBER_DEPTH];
    for value in values.iter_mut() {
        *value = reader.u32()?;
    }
    let depth = reader.u8()?;
    reader.take(3)?;
    if usize::from(depth) > MAX_NUMBER_DEPTH {
        return None;
    }
    Some(Number { values, depth })
}

pub fn skip(reader: &mut ByteReader, length: usize) -> Option<()> {
    reader.take(length).map(|_| ())
}

pub fn test_kind(value: u8) -> Option<TestKind> {
    match value {
        0 => Some(TestKind::Test),
        1 => Some(TestKind::PostCondition),
        _ => None,
    }
}

pub fn test_status(value: u8) -> Option<TestStatus> {
    match value {
        0 => Some(TestStatus::NotRun),
        1 => Some(TestStatus::Running),
        2 => Some(TestStatus::Success),
        3 => Some(TestStatus::Fail),
        _ => None,
    }
}

pub fn step_status(value: u8) -> Option<StepStatus> {
    match value {
        0 => Some(StepStatus::ToDo),
        1 => Some(StepStatus::Doing),
        2 => Some(StepStatus::Success),
        3 => Some(StepStatus::Fail),
        _ => None,
    }
}

pub fn criteria_status(value: u8) -> Option<CriteriaStatus> {
    match value {
        0 => Some(CriteriaStatus::Pending),
        1 => Some(CriteriaStatus::Success),
        2 => Some(CriteriaStatus::Fail),
        _ => None,
    }
}

const CRITERIA_TYPES: [CriteriaType; 14] = [
    CriteriaType::IsTrue,
    CriteriaType::IsFalse,
    CriteriaType::IsEqual,
    CriteriaType::IsNotEqual,
    CriteriaType::IsLargerThan,
    CriteriaType::IsSmallerThan,
    CriteriaType::IsNoLessThan,
    CriteriaType::IsNoMoreThan,
    CriteriaType::InOpenRange,
    CriteriaType::InClosedRange,
    CriteriaType::InHalfOpenRange,
    CriteriaType::InHalfClosedRange,
    CriteriaType::IsNear,
    CriteriaType::IsStrictlyNear,
];

pub fn criteria_type(value: u8) -> Option<CriteriaType> {
    CRITERIA_TYPES.get(usize::from(value)).copied()
}

pub fn exit_code(value: u32) -> Option<ExitCode> {
    match value {
        0 => Some(ExitCode::AllPassed),
        1 => Some(ExitCode::SomeFailed),
        2 => Some(ExitCode::NotRun),
        _ => None,
    }
}
