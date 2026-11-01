# Launcher artwork

`static/fem.svg` is the authored geometric FEM mark created for this project. The glyphs are vector paths and do not embed or require a font. It is distributed under this launcher's GPL-3.0-only license.

`static/favicon.png` and the four images listed in `src-tauri/tauri.conf.json` are generated from that SVG using the pinned Tauri CLI. To regenerate them:

```powershell
bun run tauri icon static/fem.svg --output .codex-tools/generated-icons
Copy-Item .codex-tools/generated-icons/32x32.png static/favicon.png
Copy-Item .codex-tools/generated-icons/32x32.png src-tauri/icons/32x32.png
Copy-Item .codex-tools/generated-icons/128x128.png src-tauri/icons/128x128.png
Copy-Item .codex-tools/generated-icons/128x128@2x.png src-tauri/icons/128x128@2x.png
Copy-Item .codex-tools/generated-icons/icon.ico src-tauri/icons/icon.ico
```

The UI uses installed system fonts (`Segoe UI`, `Arial`, or the platform sans-serif fallback); font files are not distributed. The copied legacy game logos, template icons, and undocumented bundled fonts have been removed from this source package.

Dependency licenses remain with their respective authors. These artwork notes do not change or remove the upstream launcher source license or credits.
