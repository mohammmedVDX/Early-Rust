# VexoCord (built into Early-Rust)

VexoCord is the mod layer that ships with Early-Rust. VexoCord starts
automatically before Discord Phoenix and gives you **Plugins**, **Themes**, and
**Cloud (WIP)**. This guide covers installing plugins, writing your own
plugins, and creating themes.

On Linux, open Discord's **Settings → VexoCord** to manage plugins and themes
in the client. On Windows, VexoCord's proxy-side built-in plugins and remote
plugin loader run automatically; the in-client **Settings → VexoCord** page
and live theme recolouring are not available there yet.

## Plugins

### Built-in plugins

- **Platform Indicators** — real Discord platform icons (desktop, web, console,
  mobile) beside users, with online/idle/dnd colours. Requires the in-client
  drawing layer, so it is active on Linux only for now.
- **Message Logger** — deleted messages stay in place as a collapsed
  **Deleted message** row; click it to reveal the original content. The plugin
  page has settings for delete/edit logging, style, logging size, and images.
  Works through the proxy on both Linux and Windows.
- **Fake Nitro** — unlocks Nitro-only pickers/emoji/stickers, replaces unusable
  emojis and stickers with image links, and exposes 2K / 60 fps screenshare
  preset settings. Proxy-side rewrites work on both Linux and Windows.
  (Real 2K / 60 fps screenshare and GIF conversion are not implemented yet.)

### Remote plugins from GitHub

Early-Rust automatically fetches every plugin folder under:

```text
https://github.com/mohammmedVDX/Early-Rust/tree/main/plugins
```

Each folder needs a `.c` source file and a `.json` manifest:

```text
plugins/
└── Test/
    ├── Test.c
    └── Test.json
```

On every launch on Linux and Windows, VexoCord:

1. Reads the GitHub tree for `plugins/*`, including each file's version (Git
   blob SHA).
2. Compares that version with the local copy in the platform plugins folder
   (`.vexocord-remote`). If the `.c` and `.json` versions have not changed,
   nothing is downloaded or recompiled.
3. Downloads only new or changed files. A changed `.json` updates the plugin
   manifest; a changed `.c` is compiled to a native plugin library:
   - **Linux**: `$CC`, `cc`, `gcc`, or `clang` with `-shared -fPIC -O2`,
     producing `~/.config/vexocord/plugins/<Folder>/plugin.so`. The Linux
     installer installs `gcc` if needed; you can also use your own compiler.
   - **Windows**: the bundled TinyCC (`tcc\tcc.exe`, invoked with
     `-shared -rdynamic`) first, then `gcc`, `clang`, or `cc` with
     `-shared -O2 -Wl,--export-all-symbols`, producing
     `%APPDATA%\vexocord\plugins\<Folder>\plugin.dll`.
4. Writes a normalized `plugin.json` when needed and loads the plugin.
5. Removes local plugin folders it previously downloaded if their folder was
   deleted from GitHub.

The folder name is used as the plugin `id` if `id` is omitted, and the `entry`
field is set to `plugin.so` on Linux or `plugin.dll` on Windows automatically,
so you do **not** need to upload a compiled `.so` or `.dll`. A local folder
without VexoCord's remote marker is never overwritten, so your hand-made
plugins are safe. If GitHub is unreachable, VexoCord keeps using the plugins
already downloaded. Uploading a new folder installs it on the next launch;
changing a folder's files updates only those files; deleting a folder from
GitHub removes its local copy on the next launch.

Upload only the folder under `plugins/` — for example `plugins/Test/Test.c` and
`plugins/Test/Test.json`. The manifest can be named `plugin.json`,
`<Folder>.json`, or any `.json`; the source can be `plugin.c`, `<Folder>.c`, or
any `.c`.

### Local plugins

Custom plugins can also live directly in the platform plugins folder:

- **Linux**: `~/.config/vexocord/plugins/<plugin-id>/` (click **Add plugin**
  on the **Plugins** page to create an example and open the folder).
- **Windows**: `%APPDATA%\vexocord\plugins\<plugin-id>\` (create the folder
  yourself; the in-client Plugins page is not available yet).

Each local plugin folder has:

- `plugin.json` — manifest
- `plugin.so` on Linux (or `plugin.dll` on Windows) — shared library exporting
  `vexocord_plugin_init(VexoHost *)` and `vexocord_plugin_shutdown(void)`
- optional `plugin.c` source and a `data/` folder created at runtime

Compile a local plugin on Linux with:

```bash
cc -shared -fPIC -O2 plugin.c -o plugin.so
```

On Windows, from a Developer Command Prompt or a shell with a MinGW/C compiler:

```powershell
gcc -shared -O2 -Wl,--export-all-symbols plugin.c -o plugin.dll
```

Restart Early-Rust after adding or changing a local plugin.

### Plugin manifest format

```json
{
  "id": "test",
  "name": "Test",
  "description": "Example VexoCord plugin.",
  "entry": "plugin.so",
  "builtin": false,
  "settings": [
    {
      "key": "message",
      "description": "Text shown on the plugin page.",
      "type": "text",
      "default": "hello from the Test plugin"
    }
  ]
}
```

Fields:

- `id` — unique plugin id (required for local plugins; remote folders fall
  back to the folder name). Use lowercase words separated by `-`.
- `name` — display name.
- `description` — shown on the plugin row/page.
- `entry` — the shared library filename inside the plugin folder
  (`plugin.so` on Linux, `plugin.dll` on Windows). Remote sync sets this
  automatically.
- `builtin` — must be `false` or omitted for custom plugins.
- `settings` — optional list of settings shown in the plugin page:
  - `type: "bool"` with `default: true|false`
  - `type: "integer"` with `default`, optional `min` and `max`
  - `type: "text"` with `default: "..."`
  - `type: "choice"` or `"select"` with `default` and `options` (strings or
    `{ "value": "...", "label": "..." }`)
  - `type: "list"` or `"multi"` with `default` array and `options`

Plugin enable/disable state and settings live in `config.toml`
(`~/.config/vexocord/config.toml` on Linux,
`%APPDATA%\vexocord\config.toml` on Windows) under `[plugins.<id>]`.

### Plugin C ABI (version 1)

The shared library must export the two C symbols below. `VexoHost` is the
version-1 host API:

```c
#include <stddef.h>

typedef struct VexoHost {
    int abi_version;
    void (*log)(const char *message);
    const char *(*get_config)(const char *key);
    void (*set_config)(const char *key, const char *value);
    const char *(*data_dir)(void);
    void (*on_message)(void (*callback)(const char *message_json));
} VexoHost;

static VexoHost *host = NULL;

static void handle_message(const char *message_json) {
    /* called for MESSAGE_CREATE payloads: {"type":"MESSAGE_CREATE","data":{...}} */
    (void)message_json;
}

int vexocord_plugin_init(VexoHost *api) {
    if (!api || api->abi_version != 1) return 1;  /* non-zero = load failure */
    host = api;
    if (host->on_message) host->on_message(handle_message);
    if (host->log) host->log("my plugin loaded");
    return 0;
}

void vexocord_plugin_shutdown(void) {
    if (host && host->log) host->log("my plugin stopped");
    host = NULL;
}
```

Host callbacks:

- `log(message)` — write a line to VexoCord's log.
- `get_config(key)` / `set_config(key, value)` — read/write the plugin's
  current setting values as text (`"1"`/`"0"` for bool, decimal for integer,
  comma-separated values for lists).
- `data_dir()` — plugin-owned data directory (`.../plugins/<id>/data`).
- `on_message(callback)` — registers a callback that receives `MESSAGE_CREATE`
  events as JSON. The callback runs while the proxy handles the event; keep it
  quick and do not block.

If `vexocord_plugin_init` returns non-zero or the library is missing the
required symbols, VexoCord logs a warning and keeps running without the plugin.

The bundled example plugin lives in `vexocord/examples/hello-plugin/` in the
source tree, and the remote example lives in [`plugins/Test/`](plugins/Test/).

## Themes

Themes are simple `.theme` files in the platform themes folder:

- **Linux**: `~/.config/vexocord/themes/`
- **Windows**: `%APPDATA%\vexocord\themes\`

```text
name=My Theme
bg=0b0d12
panel=141821
panel2=1b2230
accent=7c9cff
text=e6edf3
muted=7d8590
red=f85149
green=3fb950
```

- `name` is shown in the Themes page; colours are 6-digit hex RGB values.
- `bg` is the main background, `panel`/`panel2` are surfaces and raised
  panels, `accent` is buttons/highlights, `text`/`muted` are text colours,
  and `red`/`green` are status colours.
- On Linux, open **Settings → VexoCord → Themes** to pick **Discord theme
  (native)** or a bundled/user theme. Selecting a theme immediately recolours
  the native client; **Discord theme (native)** restores Phoenix's stock
  colours.
- Use **New theme** to create a user theme from the active colours, **Cycle
  theme** to switch quickly, or edit any `.theme` file directly. Copy a new
  `.theme` file into the themes folder and reopen/refresh the Themes page to
  see it.
- Bundled seed themes: **Vexo Dark**, **Vexo Midnight**, and **Vexo Light**.
  On Windows the installer/launcher seeds these into `%APPDATA%\vexocord\themes`
  and you can add your own `.theme` files there, but live recolouring of the
  Phoenix client is not wired up on Windows yet.

## Cloud (WIP)

Settings sync is on the roadmap and is not wired up yet.

## Linux and Windows

- **Linux**: the curl installer is a single file with VexoCord bundled inside.
  The Early-Rust launcher runs `lib/vexocord/vexocord run` inside the installed
  app folder (`~/.early-rust` or `/opt/Early-Rust`), starting Discord Phoenix
  through VexoCord with plugins and themes active. Remote plugin
  fetching/compiling and in-client hooks (settings page, theme recolouring,
  Platform Indicators, desktop toasts) are active here.
- **Windows**: the curl installer is also self-contained with VexoCord bundled
  inside: `vexocord.exe`, `vexocord_shim.dll`, bundled TinyCC (`tcc\`), the
  bundled themes, example plugin, and docs. It installs Discord Phoenix to
  `%LOCALAPPDATA%\Programs\Early-Rust`, puts VexoCord in `vexocord\`, seeds
  your VexoCord profile under `%APPDATA%\vexocord` (with
  `%LOCALAPPDATA%\vexocord` for the certificate authority, proxy control
  endpoint, and local state), and creates Desktop/Start Menu shortcuts that
  launch `vexocord.exe`.
  - At launch, `vexocord.exe` starts `DiscordDevelopment.exe` suspended,
    injects `vexocord_shim.dll`, resumes Discord, and routes Discord's traffic
    through VexoCord's local TLS proxy. The shim redirects Discord's DNS and
    socket calls (`ws2_32`) to the proxy and disables WinHTTP proxy discovery.
    VexoCord installs its local certificate authority into the current user's
    certificate store (no administrator rights required).
  - Proxy-side features work today: **Message Logger**, **Fake Nitro** proxy
    rewrites, and remote/local plugins compiled to `plugin.dll` (bundled
    TinyCC first, then `gcc`, `clang`, or `cc`). Remote plugin caching works
    the same as on Linux.
  - Not yet wired up on Windows: the Discord **Settings → VexoCord** page,
    live theme recolouring, the **Platform Indicators** drawing layer, and
    plugin notification toasts.
  - Pass `--no-mods` to start Discord Phoenix directly without VexoCord
    proxying (profile preparation is skipped as well).

## Uninstall

Removing Early-Rust deletes VexoCord's installed payload and user files
(`~/.config/vexocord`, `~/.local/share/vexocord` on Linux;
`%APPDATA%\vexocord`, `%LOCALAPPDATA%\vexocord` on Windows). On Linux,
`--purge` with `--uninstall` also removes Discord Phoenix user data; on
Windows, delete `%APPDATA%\discord-phoenix` and `%LOCALAPPDATA%\discord-phoenix`
if present to remove local Discord data.
