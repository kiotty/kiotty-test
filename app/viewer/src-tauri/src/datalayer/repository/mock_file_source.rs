use crate::domain::entity::error_code::ErrorCode;
use crate::domain::entity::file_entry::{FileEntry, Location};
use crate::domain::repository::file_source::{FileSource, OpenFile};
use std::collections::{BTreeMap, BTreeSet};
use std::sync::{Arc, Mutex};

#[derive(Debug, Default)]
struct Disk {
    files: BTreeMap<Location, Vec<u8>>,
    directories: BTreeSet<String>,
    denied: BTreeSet<String>,
    locked: BTreeSet<Location>,
    released: Vec<Location>,
    read_bytes: BTreeMap<Location, usize>,
    open_count: usize,
}

#[derive(Debug, Default, Clone)]
pub struct MockFileSource {
    disk: Arc<Mutex<Disk>>,
}

struct MockOpenFile {
    disk: Arc<Mutex<Disk>>,
    location: Location,
}

impl MockFileSource {
    pub fn write(&self, file: &str, bytes: &[u8]) {
        let mut disk = self.disk.lock().unwrap();
        if let Some((directory, _)) = file.rsplit_once('/') {
            disk.directories.insert(directory.to_string());
        }
        disk.files.insert(Location(file.to_string()), bytes.to_vec());
    }

    pub fn append(&self, file: &str, bytes: &[u8]) {
        let mut disk = self.disk.lock().unwrap();
        disk.files.entry(Location(file.to_string())).or_default().extend_from_slice(bytes);
    }

    pub fn deny(&self, directory: &str) {
        self.disk.lock().unwrap().denied.insert(directory.to_string());
    }

    pub fn lock_file(&self, file: &str) {
        self.disk.lock().unwrap().locked.insert(Location(file.to_string()));
    }

    pub fn released(&self) -> Vec<Location> {
        self.disk.lock().unwrap().released.clone()
    }

    pub fn read_bytes(&self, file: &str) -> usize {
        let disk = self.disk.lock().unwrap();
        disk.read_bytes.get(&Location(file.to_string())).copied().unwrap_or(0)
    }

    pub fn open_count(&self) -> usize {
        self.disk.lock().unwrap().open_count
    }
}

impl FileSource for MockFileSource {
    fn list(&self, directory: &Location) -> Result<Vec<FileEntry>, ErrorCode> {
        let disk = self.disk.lock().unwrap();
        if disk.denied.contains(&directory.0) {
            return Err(ErrorCode::AccessDenied);
        }
        if !disk.directories.contains(&directory.0) {
            return Err(ErrorCode::DirectoryNotFound);
        }
        let prefix = format!("{}/", directory.0);
        let inside = disk.files.iter().filter_map(|(location, bytes)| {
            let name = location.0.strip_prefix(&prefix)?.to_string();
            let size = u64::try_from(bytes.len()).ok()?;
            Some(FileEntry { location: location.clone(), name, size, modified_milliseconds: 0 })
        });
        Ok(inside.filter(|entry| !entry.name.contains('/')).collect())
    }

    fn open(&self, file: &Location) -> Result<Box<dyn OpenFile>, ErrorCode> {
        let mut disk = self.disk.lock().unwrap();
        if !disk.files.contains_key(file) {
            return Err(ErrorCode::FileNotFound);
        }
        disk.open_count += 1;
        Ok(Box::new(MockOpenFile { disk: self.disk.clone(), location: file.clone() }))
    }

    fn delete(&self, file: &Location) -> Result<(), ErrorCode> {
        let mut disk = self.disk.lock().unwrap();
        if disk.locked.contains(file) {
            return Err(ErrorCode::FileInUse);
        }
        disk.files.remove(file).map(|_| ()).ok_or(ErrorCode::FileNotFound)
    }

    fn release(&self, directory: &Location) -> Result<(), ErrorCode> {
        self.disk.lock().unwrap().released.push(directory.clone());
        Ok(())
    }
}

impl OpenFile for MockOpenFile {
    fn size(&mut self) -> Result<u64, ErrorCode> {
        let disk = self.disk.lock().unwrap();
        let bytes = disk.files.get(&self.location).ok_or(ErrorCode::FileNotFound)?;
        u64::try_from(bytes.len()).map_err(|_| ErrorCode::IoFailed)
    }

    fn read_from(&mut self, offset: u64, buffer: &mut [u8]) -> Result<usize, ErrorCode> {
        let mut disk = self.disk.lock().unwrap();
        let bytes = disk.files.get(&self.location).ok_or(ErrorCode::FileNotFound)?;
        let start = usize::try_from(offset).map_err(|_| ErrorCode::IoFailed)?.min(bytes.len());
        let length = buffer.len().min(bytes.len() - start);
        buffer[..length].copy_from_slice(&bytes[start..start + length]);
        *disk.read_bytes.entry(self.location.clone()).or_default() += length;
        Ok(length)
    }
}
