mod error;
mod steam;
mod downloader;
mod theme;
mod commands;
mod lifecycle;

use tauri::{Manager, menu::{Menu, MenuItem}, tray::TrayIconBuilder};

fn launcher_context() -> tauri::Context<tauri::Wry> {
    tauri::generate_context!()
}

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
        .build(launcher_context())
        .expect("error while building tauri application")
        .run(|_, event| {
            if matches!(event, tauri::RunEvent::Exit) { let _ = lifecycle::stop(); }
        });
}

#[cfg(all(test, feature = "custom-protocol"))]
mod production_asset_tests {
    #[test]
    fn embedded_frontend_assets_are_bundled() {
        assert!(!tauri::is_dev(), "release assets must use Tauri's production runtime");
        let context = super::launcher_context();
        let assets = context.assets();
        let paths: Vec<String> = assets.iter().map(|(path, _)| path.into_owned()).collect();
        assert!(paths.iter().any(|path| path.trim_start_matches('/') == "index.html"));
        assert!(paths.iter().any(|path| path.trim_start_matches('/') == "nl.svg"));
        let index = assets.get(&"index.html".into()).expect("embedded index.html");
        let badge = assets.get(&"nl.svg".into()).expect("embedded nl.svg");
        let html = std::str::from_utf8(&index).expect("HTML is UTF-8");
        assert!(html.contains("<html"));
        assert!(std::str::from_utf8(&badge).expect("SVG is UTF-8").contains("<svg"));

        let mut html_scripts = 0;
        for reference in html.split(['\"', '\'']) {
            if (reference.starts_with("./") || reference.starts_with('/'))
                && (reference.ends_with(".js") || reference.ends_with(".css"))
            {
                let key = reference.trim_start_matches("./");
                let bytes = assets.get(&key.into()).expect("every HTML script/style reference is embedded");
                assert!(!bytes.is_empty(), "empty referenced asset: {reference}");
                if reference.ends_with(".js") { html_scripts += 1; }
            }
        }
        assert!(html_scripts > 0, "index.html must reference the built entry JavaScript");

        let mut scripts = 0;
        let mut styles = 0;
        for path in &paths {
            let key = path.trim_start_matches('/');
            if key.starts_with("_app/") && (key.ends_with(".js") || key.ends_with(".css")) {
                let bytes = assets.get(&key.into()).expect("built application asset is decompressible");
                assert!(!bytes.is_empty(), "empty application asset: {key}");
                if key.ends_with(".js") { scripts += 1; } else { styles += 1; }
            }
        }
        assert!(scripts >= 2, "production context must contain application and entry scripts");
        assert!(styles > 0, "production context must contain application styles");
    }
}
