use serde::{de::DeserializeOwned, Deserialize, Serialize};
use tauri::{
    plugin::{mobile::PluginInvokeError, PluginApi, PluginHandle},
    AppHandle, Manager, Runtime,
};

use crate::{Entry, Picked, SafError};

const IO_FAILED: &str = "IO_FAILED";

const PLUGIN_PACKAGE: &str = "dev.kiotty.saf";
const PLUGIN_CLASS: &str = "SafPlugin";

#[derive(Deserialize)]
struct Entries {
    entries: Vec<Entry>,
}

#[derive(Deserialize)]
struct Fd {
    fd: i32,
}

#[derive(Deserialize)]
struct Name {
    name: String,
}

#[derive(Deserialize)]
struct Uris {
    uris: Vec<String>,
}

#[derive(Serialize)]
struct UriArg<'a> {
    uri: &'a str,
}

pub struct Saf<R: Runtime>(PluginHandle<R>);

impl<R: Runtime> Saf<R> {
    fn call<T: DeserializeOwned>(
        &self,
        command: &str,
        argument: impl Serialize,
    ) -> Result<T, SafError> {
        self.0.run_mobile_plugin(command, argument).map_err(|error| SafError {
            code: match error {
                PluginInvokeError::InvokeRejected(response) => response.code,
                _ => None,
            }
            .unwrap_or_else(|| IO_FAILED.to_string()),
        })
    }

    pub fn pick_dir(&self) -> Result<Picked, SafError> {
        self.call("pickDir", serde_json::json!({}))
    }

    pub fn list_dir(&self, uri: &str) -> Result<Vec<Entry>, SafError> {
        self.call::<Entries>("listDir", UriArg { uri }).map(|listed| listed.entries)
    }

    pub fn open_fd(&self, uri: &str) -> Result<i32, SafError> {
        self.call::<Fd>("openFd", UriArg { uri }).map(|opened| opened.fd)
    }

    pub fn delete(&self, uri: &str) -> Result<(), SafError> {
        self.call::<serde_json::Value>("delete", UriArg { uri }).map(|_| ())
    }

    pub fn persisted(&self) -> Result<Vec<String>, SafError> {
        self.call::<Uris>("persisted", serde_json::json!({})).map(|kept| kept.uris)
    }

    pub fn display_name(&self, uri: &str) -> Result<String, SafError> {
        self.call::<Name>("displayName", UriArg { uri }).map(|named| named.name)
    }

    pub fn release(&self, uri: &str) -> Result<(), SafError> {
        self.call::<serde_json::Value>("release", UriArg { uri }).map(|_| ())
    }
}

pub trait SafExt<R: Runtime> {
    fn saf(&self) -> &Saf<R>;
}

impl<R: Runtime, T: Manager<R>> SafExt<R> for T {
    fn saf(&self) -> &Saf<R> {
        self.state::<Saf<R>>().inner()
    }
}

pub fn register<R: Runtime>(
    app: &AppHandle<R>,
    api: PluginApi<R, ()>,
) -> Result<(), Box<dyn std::error::Error>> {
    let handle = api.register_android_plugin(PLUGIN_PACKAGE, PLUGIN_CLASS)?;
    app.manage(Saf(handle));
    Ok(())
}
