use crate::datalayer::datasource::test_reader::TestReader;
use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{FileEntry, Location};
use crate::domain::entity::test_run::{file_state, summarize};
use crate::domain::repository::file_source::FileSource;
use crate::domain::repository::run_reader::RunReader;
use crate::domain::states::app_state::{AppState, DirectoryState, FileSummary};
use crate::domain::usecases::reading::read_until;

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Scanned {
    pub is_changed: bool,
    pub removed: Vec<Location>,
}

#[derive(Default)]
struct Listing {
    files: Vec<FileSummary>,
    ignored: Vec<FileEntry>,
    error: Option<ErrorCode>,
}

enum Summary {
    Test(FileSummary),
    Other(FileEntry),
}

pub fn scan_directory(state: &mut AppState, files: &dyn FileSource, index: usize) -> Scanned {
    let Some(directory) = state.directories.get_mut(index) else {
        return Scanned::default();
    };
    let listing = match files.list(&directory.setting.location) {
        Ok(entries) => summarize_entries(files, directory, entries),
        Err(error) => Listing { error: Some(error), ..Listing::default() },
    };
    replace_listing(directory, listing)
}

fn summarize_entries(
    files: &dyn FileSource,
    directory: &DirectoryState,
    mut entries: Vec<FileEntry>,
) -> Listing {
    entries.retain(|entry| has_test_extension(&entry.name));
    entries.sort_by(|left, right| left.name.cmp(&right.name));
    let mut listing = Listing::default();
    for entry in entries {
        match reuse(directory, &entry).unwrap_or_else(|| summarize_file(files, entry)) {
            Summary::Test(summary) => listing.files.push(summary),
            Summary::Other(entry) => listing.ignored.push(entry),
        }
    }
    listing
}

const TEST_EXTENSION: &str = ".ktf";

fn has_test_extension(name: &str) -> bool {
    let cut = name.len().saturating_sub(TEST_EXTENSION.len());
    name.get(cut..).is_some_and(|tail| tail.eq_ignore_ascii_case(TEST_EXTENSION))
}

fn reuse(directory: &DirectoryState, entry: &FileEntry) -> Option<Summary> {
    if directory.ignored.contains(entry) {
        return Some(Summary::Other(entry.clone()));
    }
    let found = directory.files.iter().find(|summary| &summary.entry == entry)?;
    Some(Summary::Test(found.clone()))
}

fn summarize_file(files: &dyn FileSource, entry: FileEntry) -> Summary {
    let Ok(mut file) = files.open(&entry.location) else {
        return Summary::Other(entry);
    };
    let mut reader = TestReader::new();
    if read_until(file.as_mut(), &mut reader, entry.size) == Err(ErrorCode::NotTestFile) {
        return Summary::Other(entry);
    }
    let state = file_state(&summarize(reader.run()));
    Summary::Test(FileSummary { entry, state })
}

fn replace_listing(directory: &mut DirectoryState, listing: Listing) -> Scanned {
    let is_changed = directory.files != listing.files || directory.error != listing.error;
    let removed = directory
        .files
        .iter()
        .map(|summary| summary.entry.location.clone())
        .filter(|location| !listing.files.iter().any(|kept| &kept.entry.location == location))
        .collect();
    directory.files = listing.files;
    directory.ignored = listing.ignored;
    directory.error = listing.error;
    Scanned { is_changed, removed }
}
