# Open Syobon Action Web Build

This project has been updated to compile with modern Emscripten and run in a browser.

## Prerequisites

- Emscripten installed and activated in your shell
- `emcc` available on `PATH`
- Python available on `PATH` for a quick local web server

## Build

From the project root:

```powershell
.\build-web.ps1
```

The generated web build is written to:

```text
build/web/
```

Important output files:

- `build/web/index.html`
- `build/web/index.js`
- `build/web/index.wasm`
- `build/web/index.data`

## Run Locally

Browsers usually block packaged game files over `file://`, so serve the folder over HTTP:

```powershell
python -m http.server 8080
```

Then open:

```text
http://127.0.0.1:8080/build/web/index.html
```

## Controls

- `Enter` or `Z`: start / confirm
- Arrow keys: movement
- `Up` or `Z`: jump
- `Down`: enter warp pipe
- `0`-`9` on the title screen: level select

Click the game canvas once if the keyboard does not respond immediately.

## Uploading Online

Upload the entire `build/web/` folder to any static host that can serve `.html`, `.js`, `.wasm`, and `.data` files, such as:

- GitHub Pages
- Netlify
- Cloudflare Pages
- itch.io (HTML5 upload)

Do not upload only `index.html`; the `.js`, `.wasm`, and `.data` files are required.

## Notes

- The source now uses SDL2-compatible APIs while keeping the original gameplay code mostly intact.
- The browser build uses a browser-safe main loop while preserving the game's original 30 FPS gameplay timing.
- Asset filenames were corrected for case-sensitive web filesystems.
