use std::path::PathBuf;

pub fn fixture_directory() -> PathBuf {
    if let Some(directory) = std::env::var_os("KIOTTY_VIEWER_FIXTURES") {
        return PathBuf::from(directory);
    }
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../../build/viewer/fixtures")
}

pub fn read_fixture(name: &str) -> Vec<u8> {
    let path = fixture_directory().join(name);
    std::fs::read(&path).unwrap_or_else(|_| {
        panic!("missing {}; build with -Toolchain viewer first", path.display())
    })
}

pub fn read_fixture_text(name: &str) -> String {
    String::from_utf8(read_fixture(name)).expect("fixture text is UTF-8")
}

pub fn text(value: &[u8]) -> Vec<u8> {
    let mut bytes = u32::try_from(value.len()).unwrap().to_le_bytes().to_vec();
    bytes.extend_from_slice(value);
    bytes
}

pub fn record(kind: u16, body: &[u8]) -> Vec<u8> {
    let length = (8 + body.len()).div_ceil(8) * 8;
    let mut bytes = u32::try_from(length).unwrap().to_le_bytes().to_vec();
    bytes.extend_from_slice(&kind.to_le_bytes());
    bytes.extend_from_slice(&[0, 0]);
    bytes.extend_from_slice(body);
    bytes.resize(length, 0);
    bytes
}

pub fn file_header(magic: &[u8; 4], version: u16, header_length: u16) -> Vec<u8> {
    let mut bytes = magic.to_vec();
    bytes.extend_from_slice(&version.to_le_bytes());
    bytes.extend_from_slice(&header_length.to_le_bytes());
    bytes
}

pub fn define_test_body(index: u32, id: &[u8], summary: &[u8]) -> Vec<u8> {
    let mut body = 0u64.to_le_bytes().to_vec();
    body.extend_from_slice(&index.to_le_bytes());
    body.extend_from_slice(&u32::MAX.to_le_bytes());
    body.extend_from_slice(&7u32.to_le_bytes());
    body.extend_from_slice(&[0, 0, 0, 0]);
    body.extend(text(id));
    body.extend(text(summary));
    body.extend(text(b"f.cpp"));
    body
}

pub fn change_status_body(index: u32, status: u8) -> Vec<u8> {
    let mut body = index.to_le_bytes().to_vec();
    body.extend_from_slice(&[status, 0, 0, 0]);
    body
}

pub fn begin_run_record(started_at: u64, test_count: u32) -> Vec<u8> {
    let mut body = started_at.to_le_bytes().to_vec();
    body.extend_from_slice(&test_count.to_le_bytes());
    body.extend_from_slice(&0u32.to_le_bytes());
    record(1, &body)
}

pub fn number_text(values: &[u32; 4], depth: u8) -> String {
    let shown: Vec<String> = values[..usize::from(depth)].iter().map(u32::to_string).collect();
    shown.join(".")
}
