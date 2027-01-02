<div align="center">

<img src="rustimage.png" alt="Early-Rust logo" width="180" />

# Early-Rust

**Discord Phoenix, packaged for everyone — with VexoCord built in.**

[![Version](https://img.shields.io/badge/version-2.0.101991-5865F2?style=flat-square)](https://github.com/vdxwashere/omagadah/releases)
[![Linux](https://img.shields.io/badge/Linux-x64-2EA44F?style=flat-square&logo=linux&logoColor=white)](#linux)
[![Windows](https://img.shields.io/badge/Windows-x64-0078D4?style=flat-square&logo=windows&logoColor=white)](#windows)

</div>

---

Early-Rust packages Discord Phoenix with **VexoCord** built in. VexoCord starts automatically through the Early-Rust launcher and fetches plugins from this repository's `plugins/` folder. On Linux, open Discord's **Settings → VexoCord** for **Plugins**, **Themes**, and **Cloud (WIP)**. On Windows, VexoCord starts with Discord and at Windows sign-in and exposes its plugin panel through `/vexocord` in Discord; see [Windows notes](#windows-notes) for details.

> **Want to learn how to make themes and plugins?**
> Read **[docs.md](docs.md)** for the full guide — click it to open the file.

## Linux

### Install with curl

```bash
curl -fsSL https://raw.githubusercontent.com/mohammmedVDX/Early-Rust/main/install.sh | tr -d '\r' > /tmp/early-rust-install.sh && bash /tmp/early-rust-install.sh
```

The single `install.sh` file contains VexoCord's payload bundled inside. It downloads the latest Discord Phoenix build, installs it to `~/.early-rust` with VexoCord in `lib/vexocord/`, and adds **Early-Rust** to your application menu with its icon.

- Works on Debian/Ubuntu/Mint, Fedora/RHEL, Bazzite/Fedora Atomic, Arch/Manjaro, Gentoo, and openSUSE.
- Sudo is requested only if runtime packages are missing (including `gcc`, which compiles remote `.c` plugins on Linux).
- For an all-users system install, run `bash /tmp/early-rust-install.sh --system`.

### Or install from a downloaded copy

```bash
chmod +x install.sh
./install.sh
```

### Re-run to update

Run the same command again at any time. The installer checks what is already installed:

- If the Discord Phoenix build and every VexoCord file are current, it exits without downloading or extracting anything.
- If only VexoCord changed (new payload, themes, docs, example plugin, or embedded runtime), it refreshes the VexoCord payload and launcher/desktop files without re-downloading Discord Phoenix.
- If the Discord Phoenix build changed, it downloads and installs the new build and then updates VexoCord.

Use `--force` to reinstall and re-download even when everything is current.

### Launch

Open your application menu and choose **Early-Rust**, or run:

```bash
~/.local/bin/early-rust
```

Use `~/.local/bin/early-rust --no-mods` to start Discord Phoenix directly without VexoCord.

## Windows

### Install with curl / PowerShell

Open **PowerShell** and run:

```powershell
curl.exe -fsSL https://raw.githubusercontent.com/mohammmedVDX/Early-Rust/main/win/install.ps1 -o "$env:TEMP\Early-Rust-Install.ps1"
powershell -NoProfile -ExecutionPolicy Bypass -File "$env:TEMP\Early-Rust-Install.ps1"
```

The single `install.ps1` file contains VexoCord's Windows payload bundled inside: the real `vexocord.exe` runtime, `vexocord_shim.dll`, bundled TinyCC, themes, the example plugin and docs. It downloads Discord Phoenix, installs it to `%LOCALAPPDATA%\Programs\Early-Rust`, places VexoCord in `vexocord\`, seeds the VexoCord profile in `%APPDATA%\vexocord`, creates Desktop and Start Menu shortcuts named **Early-Rust** with its icon, and adds a Windows sign-in autostart entry (`HKCU\Software\Microsoft\Windows\CurrentVersion\Run` value `Early-Rust`) pointing at `vexocord.exe`. So VexoCord starts with Discord from the shortcuts and again automatically when you sign in to Windows.

At launch `vexocord.exe` starts `DiscordDevelopment.exe` suspended, injects `vexocord_shim.dll` into it, resumes it, and routes Discord's network traffic through VexoCord's local TLS proxy. The shim redirects Discord's DNS and socket calls (`ws2_32`) to the proxy, disables WinHTTP proxy discovery, and tells Phoenix's certificate verification to trust VexoCord's local authority in-process. No certificate is added to the Windows certificate store, so there is no security prompt and no administrator rights are required.

### Or install from a downloaded copy

Download the `win` folder (`install.bat` and `install.ps1` together) and double-click **`install.bat`**.

- If Windows SmartScreen appears, click **More info → Run anyway**.
- Windows 10 1803+ includes `curl.exe` and `tar.exe`; the installer also falls back to the built-in PowerShell downloader.
- The installer records what it installed in `install-state.json`. Run `install.ps1` (or `install.bat`) again to update: it checks the installed Discord build and VexoCord payload, skips the large Discord download and extraction when they are current, copies only changed or new VexoCord files, removes payload files dropped from newer releases, and restores missing shortcuts/uninstaller entries. Older Early-Rust installs without `install-state.json` are detected and upgraded in place: VexoCord is installed into `vexocord\`, stale shortcuts and taskbar pins that pointed at `DiscordDevelopment.exe` are retargeted to `vexocord.exe`, and the Windows sign-in autostart entry is added. If everything (including shortcut targets and autostart) is current it exits without changing anything. Use `-Force` to force a full refresh.

### Launch

Choose **Early-Rust** from the Desktop or Start Menu, or just sign in to Windows. VexoCord starts automatically (the launcher also refreshes its own sign-in autostart entry every time it runs) and seeds its bundled themes and example plugin. Inside Discord, type `/vexocord` to open VexoCord's plugin panel and turn plugins on or off or change their settings. To start Discord directly without VexoCord, run:

```powershell
& "$env:LOCALAPPDATA\Programs\Early-Rust\vexocord\vexocord.exe" --no-mods
```

### Windows notes

- VexoCord's proxy-side plugins work through the injected shim: **Message Logger** (deleted/edited message rewriting and `/message-log` style log data), **Fake Nitro** proxy rewrites (premium spoofing, emoji/sticker link bypass, stream quality settings), and remote/local plugins compiled to `plugin.dll` (bundled TinyCC is used first, then `gcc`, `clang` or `cc`).
- Remote plugins are fetched from this repository's `plugins/` folder on launch and cached; unchanged files (same GitHub blob SHA) are not re-downloaded or recompiled.
- Type `/vexocord` in Discord to manage plugins and their settings in-client on Windows, including toggling **Read All** and clicking **Update needed** when an update is available. The Windows payload now also embeds `vexocord-inject` with the core **Settings → VexoCord** hooks plus `download-trust` and `home-badge` ported for PE/Win64 (`settings-title`, `settings-body-phoenix-dev`, `settings-body-party-mode`, `settings-section-arms`, `settings-section`, `settings-sidebar-entry`, `download-trust`, and `home-badge`). Remaining in-client drawing hooks (settings icons/badge/search, live theme recolouring, Platform Indicators drawing, rail/bottom-bar buttons, and desktop notification toasts) are still being ported to Win64. External/remote `.c` plugins compile to `plugin.dll` with bundled TinyCC and load via `LoadLibraryW` with the same `VexoHost` ABI as Linux.
- If an older Windows install still launches `DiscordDevelopment.exe` directly from a Desktop, Start Menu, or pinned taskbar shortcut, run the installer again: it retargets those shortcuts to `vexocord.exe` and restores the Windows sign-in autostart entry.

## Uninstall

### Linux

```bash
curl -fsSL https://raw.githubusercontent.com/mohammmedVDX/Early-Rust/main/install.sh -o /tmp/early-rust-install.sh
bash /tmp/early-rust-install.sh --uninstall
```

This removes Early-Rust, VexoCord's installed payload, and VexoCord user config/data (`~/.config/vexocord`, `~/.local/share/vexocord`). To also remove Discord Phoenix user data:

```bash
bash /tmp/early-rust-install.sh --uninstall --purge
```

If you installed from a downloaded copy, run `./install.sh --uninstall` instead.

### Windows

Open **Settings → Apps → Installed apps**, find **Early-Rust**, and select **Uninstall**. You can also run `%LOCALAPPDATA%\Early-Rust\uninstall.bat`.

Uninstalling also removes VexoCord and its profile (`%APPDATA%\vexocord`, `%LOCALAPPDATA%\vexocord`). Optional: delete `%APPDATA%\discord-phoenix` and `%LOCALAPPDATA%\discord-phoenix` if present to remove local Discord settings and data.

## VexoCord features

- **Plugins** — built-in **Platform Indicators** (real Discord desktop/web/console/mobile icons; Linux in-client hooks), **Message Logger** (collapsed “Deleted message” rows you can expand), **Fake Nitro** (Nitro settings, link bypass, emoji/sticker helpers, 2K/60 fps screenshare settings), and **Read All** (`/read-all` and a Linux rail button to mark every unread channel/DM read).
- **Remote plugins** — every folder in this repository's [`plugins/`](plugins/) directory is checked automatically when Early-Rust starts. Each folder needs a `.c` source and a `.json` manifest. VexoCord compares each file's GitHub version (SHA) with the local copy: unchanged files are **not downloaded or recompiled**; new or changed plugins are fetched and compiled (`plugin.so` on Linux, `plugin.dll` on Windows); deleted plugin folders are removed locally. See [`plugins/Test`](plugins/Test) for an example and **[docs.md](docs.md)** for the full guide.
- **In-client plugin panel** — type `/vexocord` in Discord on Linux or Windows to open VexoCord's plugin panel and toggle/configure plugins. On Linux, **Settings → VexoCord → Plugins** also has an **Add plugin** button that creates an example local plugin and opens its folder; on Windows, create a folder with `plugin.json` + `plugin.dll` in `%APPDATA%\vexocord\plugins\` and it appears in `/vexocord`.
- **Themes** — select **Native Discord**, **Vexo Dark**, **Vexo Midnight**, or **Vexo Light**, or create/edit your own simple `.theme` files. Selecting a theme recolours the client live on Linux; on Windows themes are seeded in `%APPDATA%\vexocord\themes` and recolouring is not active yet.
- **Updates** — VexoCord checks GitHub for newer releases/commits on startup and on demand, showing a clickable **Update needed** control in `/vexocord` (both platforms), on Linux's **Settings → VexoCord → Status**, and as a rail tile. Updates keep `plugins/` and your user plugin folder untouched, back up dirty tracked source files outside `plugins/` to VexoCord's data directory, and support `vexocord update status|check|apply|plan` and `--dry-run`. See [docs.md](docs.md#updating-vexocord).
- **Cloud (WIP)** — placeholder for future encrypted settings sync.

Custom plugin API and theme format are documented in **[docs.md](docs.md)**.

## Uploading to GitHub

Only these files/folders need to be on GitHub — the installers already contain the VexoCord payload, icons, themes, example plugin, and license files:

| Path | Purpose |
| --- | --- |
| `install.sh` | Linux curl installer (VexoCord bundled inside) |
| `win/install.ps1` | Windows curl installer (VexoCord bundled inside) |
| `win/install.bat` | Windows double-click wrapper for `install.ps1` |
| `README.md` | This page |
| `docs.md` | Plugin and theme guide linked from the README |
| `plugins/` | Remote plugin folders (`plugins/<Folder>/<Folder>.c` + `plugins/<Folder>/<Folder>.json`) |

Do **not** upload the `vexocord/` source folder, `vexocord/target/`, payload folders, icons, or compiled `.so`/`.dll` files. They are not needed by the GitHub installers or the remote plugin updater.

The client reads plugins from branch `main` at:

```text
https://github.com/mohammmedVDX/Early-Rust/tree/main/plugins
```

To add a remote plugin, upload only its folder under `plugins/`, for example:

```text
plugins/
└── Test/
    ├── Test.c
    └── Test.json
```

On launch, VexoCord checks the GitHub tree for `plugins/*` and reads each file's version (Git blob SHA):

- **Unchanged** `.c` / `.json` files are skipped — no re-download and no recompile.
- **New** folders are downloaded, compiled (`.c` → `plugin.so` on Linux, `.c` → `plugin.dll` on Windows), and loaded.
- **Changed** `.c` is recompiled; changed `.json` updates the plugin manifest.
- **Deleted** folders are removed from the local plugins folder on the next launch.

You do **not** need to upload a compiled `.so` or `.dll`; VexoCord compiles `.c` on launch (Linux uses `$CC`, `cc`, `gcc` or `clang`; Windows prefers the bundled TinyCC `tcc.exe`, then `gcc`, `clang` or `cc`). If GitHub is unreachable, VexoCord keeps the plugins already downloaded.

## Folder Structure

Files to upload to GitHub:

```text
.
├── install.sh          Linux installer (curl-friendly, self-contained)
├── win/
│   ├── install.bat     Windows installer — double-click wrapper
│   └── install.ps1     Windows installer (curl-friendly, self-contained)
├── plugins/            Auto-fetched remote plugins (folders with .c + .json)
│   └── Test/           Example remote plugin
├── docs.md             VexoCord plugin/theme guide
└── README.md
```

The VexoCord source tree (`vexocord/`) stays local for building/testing and is not uploaded.

## Credits and license

Early-Rust packages Discord Phoenix. VexoCord is based on Vibecord and is licensed under **AGPL-3.0-only**; the license and attribution files are bundled inside the installers and installed with VexoCord.
