use super::native_file_source::NativeFileSource;
use crate::core::test_directory::TestDirectory;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::Location;
use crate::domain::repository::file_source::FileSource;
use std::fs::OpenOptions;
use std::io::Write;
use std::os::windows::fs::OpenOptionsExt;
use std::path::Path;

fn location(path: &Path) -> Location {
    Location(path.to_str().unwrap().to_string())
}

#[test]
fn ut48_lists_depth_one_reads_appended_bytes_and_lets_the_writer_delete() {
    let directory = TestDirectory::new("ut48");
    std::fs::write(directory.file("a.ktf"), b"12345678").unwrap();
    std::fs::write(directory.file("b.txt"), b"text").unwrap();
    std::fs::write(directory.file("한글.ktf"), b"").unwrap();
    std::fs::create_dir(directory.file("sub")).unwrap();
    std::fs::write(directory.file("sub/c.ktf"), b"").unwrap();
    let source = NativeFileSource;
    let mut names: Vec<String> = source
        .list(&location(directory.path()))
        .unwrap()
        .into_iter()
        .map(|entry| entry.name)
        .collect();
    names.sort();
    assert_eq!(names, ["a.ktf", "b.txt", "한글.ktf"]);

    let file = directory.file("a.ktf");
    let mut opened = source.open(&location(&file)).unwrap();
    let mut writer = OpenOptions::new().append(true).open(&file).unwrap();
    writer.write_all(b"appended").unwrap();
    drop(writer);
    assert_eq!(opened.size(), Ok(16));
    let mut buffer = [0u8; 32];
    let length = opened.read_from(8, &mut buffer).unwrap();
    assert_eq!(&buffer[..length], b"appended");
    assert_eq!(source.delete(&location(&file)), Ok(()));
}

#[test]
fn ut49_delete_and_list_failures_come_back_as_error_codes() {
    let directory = TestDirectory::new("ut49");
    let source = NativeFileSource;
    let plain = directory.file("plain.ktf");
    std::fs::write(&plain, b"x").unwrap();
    assert_eq!(source.delete(&location(&plain)), Ok(()));
    assert!(!plain.exists());

    let locked = directory.file("locked.ktf");
    std::fs::write(&locked, b"x").unwrap();
    let holder = OpenOptions::new().read(true).share_mode(0).open(&locked).unwrap();
    assert_eq!(source.delete(&location(&locked)), Err(ErrorCode::FileInUse));
    drop(holder);
    assert!(locked.exists());

    let missing = directory.file("missing.ktf");
    assert_eq!(source.delete(&location(&missing)), Err(ErrorCode::FileNotFound));
    let no_directory = location(&directory.file("no_directory"));
    assert_eq!(source.list(&no_directory), Err(ErrorCode::DirectoryNotFound));
}
