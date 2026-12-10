pub mod json_settings_store;
#[cfg(test)]
pub mod memory_settings_store;
#[cfg(test)]
pub mod mock_file_source;
#[cfg(not(target_os = "android"))]
pub mod native_file_source;
#[cfg(target_os = "android")]
pub mod saf_file_source;
pub mod settings_place;
pub mod std_open_file;

#[cfg(test)]
mod json_settings_store_tests;
#[cfg(all(test, windows))]
mod native_file_source_tests;
#[cfg(all(test, not(target_os = "android")))]
mod settings_place_tests;
