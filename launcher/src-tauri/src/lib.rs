mod error;
mod steam;
mod downloader;
mod theme;
mod commands;
mod lifecycle;

use tauri::{Manager, menu::{Menu, MenuItem}, tray::TrayIconBuilder};

#[cfg_attr(mobile, tauri::mobile_entry_point)]
pub fn run() {
    tauri::Builder::default()
        .plugin(tauri_plugin_opener::init())
        .setup(|app| {
            let open = MenuItem::with_id(app, "open", "Open launcher", true, None::<&str>)?;
            let quit = MenuItem::with_id(app, "quit", "Stop server and exit", true, None::<&str>)?;
            let menu = Menu::with_items(app, &[&open, &quit])?;
            let mut tray = TrayIconBuilder::new().tooltip("Neverlose Launcher").menu(&menu)
                .on_menu_event(|app, event| match event.id.as_ref() {
                    "open" => if let Some(window) = app.get_webview_window("main") {
                        let _ = window.show(); let _ = window.set_focus();
                    },
                    "quit" => { let handle = app.clone(); std::thread::spawn(move || {
                        let _ = lifecycle::stop(); handle.exit(0);
                    }); },
                    _ => {}
                });
            if let Some(icon) = app.default_window_icon() { tray = tray.icon(icon.clone()); }
            tray.build(app)?;
            Ok(())
        })
        .on_window_event(|window, event| {
            if let tauri::WindowEvent::CloseRequested { api, .. } = event {
                if lifecycle::is_active() { api.prevent_close(); let _ = window.hide(); }
            }
        })
        .invoke_handler(tauri::generate_handler![
            commands::load_launcher_theme,
            commands::load_launcher_settings,
            commands::save_launcher_profile,
            commands::load_git_metadata,
            commands::download_and_launch_version,
            commands::minimize_main_window,
            commands::close_main_window,
            commands::kill_background_processes,
            commands::detect_installed_games,
        ])
        .build(tauri::generate_context!())
        .expect("error while building tauri application")
        .run(|_, event| {
            if matches!(event, tauri::RunEvent::Exit) { let _ = lifecycle::stop(); }
        });
}
