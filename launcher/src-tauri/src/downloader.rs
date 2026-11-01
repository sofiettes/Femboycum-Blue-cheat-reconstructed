use std::path::{Path, PathBuf};
use serde::Serialize;
use crate::error::LauncherError;
use crate::{steam, theme, lifecycle};
use tauri::{Emitter, Manager};

#[derive(Debug, Serialize)]
pub struct LauncherGitMetadata {
    pub releases: Vec<LauncherVersion>,
    pub nightlies: Vec<LauncherVersion>,
}

#[derive(Debug, Serialize)]
pub struct LauncherVersion {
    pub tag: String,
    pub name: String,
    pub changelog: String,
    pub updated_at: String,
    pub url: String,
    pub assets: Vec<LauncherAsset>,
}

#[derive(Debug, Serialize)]
pub struct LauncherAsset {
    pub name: String,
    pub url: String,
    pub size: u64,
}

// Keep the existing IPC shape, exposing only the bundled local release.
pub async fn load_git_metadata() -> Result<LauncherGitMetadata, LauncherError> {
    Ok(LauncherGitMetadata {
        releases: vec![LauncherVersion {
            tag: "local".into(),
            name: "Latest local build".into(),
            changelog: "Support me section with Litecoin, Bitcoin and Ethereum addresses.\nCopy addresses with visible confirmation and manual-copy fallback.\nFEM branding and the existing GitHub link are preserved.\nManaged local server and existing profiles are unchanged.".into(),
            updated_at: "2026-11-01T00:00:00Z".into(),
            url: String::new(), assets: Vec::new(),
        }],
        nightlies: Vec::new(),
    })
}

pub async fn download_and_launch_version(
    tag: String,
    config_id: Option<i32>,
    appid: i32,
    app: tauri::AppHandle,
) -> Result<(), LauncherError> {
    if tag != "local" {
        return Err(LauncherError::Validation("Only the bundled local build is available.".into()));
    }
    let dir = local_install_dir().ok_or_else(|| LauncherError::Validation(
        "Place the local DLL, injector and server beside this launcher.".into()))?;
    let cloud = theme::nl_cloud_path()?;
    let game = steam::find_game_install_path(if appid == 730 {"Counter-Strike Global Offensive"} else {"csgo legacy"});
    start_session(&dir, &cloud, config_id, appid, game, app)
}

fn local_install_dir() -> Option<PathBuf> {
    let executable = std::env::current_exe().ok()?;
    let dir = executable.parent()?.to_path_buf();
    ["femboycum.dll", "femboycum-server.exe", "injector.exe"].iter()
        .all(|name| dir.join(name).is_file()).then_some(dir)
}

fn start_session(dir:&Path, cloud:&Path, config_id:Option<i32>, appid:i32, game_dir:Option<PathBuf>, app:tauri::AppHandle) -> Result<(),LauncherError> {
    let options = lifecycle::Options {
        server:dir.join("femboycum-server.exe"),injector:dir.join("injector.exe"),directory:dir.to_path_buf(),cloud:cloud.to_path_buf(),
        injector_choice:if appid==730 {2} else {1},game_directory:game_dir,config_id,
        game_name:"csgo.exe".into(),ports:[30031,30030],startup_timeout:std::time::Duration::from_secs(30),
    };
    lifecycle::start(options,move |result| match result {
        Ok(()) => app.exit(0),
        Err(message) => {
            let _=app.emit("lifecycle-error",message);
            if let Some(window)=app.get_webview_window("main"){let _=window.show();let _=window.set_focus();}
        }
    }).map_err(LauncherError::System)
}

pub fn kill_background_processes() -> Result<(), LauncherError> {
    lifecycle::stop().map_err(LauncherError::System)
}
