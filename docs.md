# VexoCord (built into Early-Rust)

VexoCord is the in-client mod layer that ships with Early-Rust. Open Discord's
**Settings → VexoCord** to reach **Plugins**, **Themes**, and **Cloud (WIP)**.
This guide covers installing plugins, writing your own plugins, and creating
themes.

## Plugins

### Built-in plugins

- **Platform Indicators** — real Discord platform icons (desktop, web, console,
  mobile) beside users, with online/idle/dnd colours.
- **Message Logger** — deleted messages stay in place as a collapsed
  **Deleted message** row; click it to reveal the original content. The plugin
  page has settings for delete/edit logging, style, logging size, and images.
- **Fake Nitro** — unlocks Nitro-only pickers/emoji/stickers, replaces unusable
  emojis and stickers with image links, and exposes 2K / 60 fps screenshare
  preset settings.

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

On every Linux launch, VexoCord:

1. Reads the GitHub tree for `plugins/*`, including each file's version (Git
   blob SHA).
2. Compares that version with the local copy in
   `~/.config/vexocord/plugins/<Folder>/.vexocord-remote`. If the `.c` and
   `.json` versions have not changed, nothing is downloaded or recompiled.
3. Downloads only new or changed files. A changed `.json` updates the plugin
   manifest; a changed `.c` is compiled with `$CC`, `cc`, `gcc`, or `clang`
   using `-shared -fPIC -O2` into
   `~/.config/vexocord/plugins/<Folder>/plugin.so`. The Linux installer installs
   `gcc` if needed; you can also use your own compiler.
4. Writes a normalized `plugin.json` when needed and loads the plugin.
5. Removes local plugin folders it previously downloaded if their folder was
   deleted from GitHub.

The folder name is used as the plugin `id` if `id` is omitted, and the `entry`
field is set to `plugin.so` automatically, so you do **not** need to upload a
compiled `.so`. A local folder without VexoCord's remote marker is never
overwritten, so your hand-made plugins are safe. If GitHub is unreachable,
VexoCord keeps using the plugins already downloaded. Uploading a new folder
installs it on the next launch; changing a folder's files updates only those
files; deleting a folder from GitHub removes its local copy on the next launch.

Upload only the folder under `plugins/` — for example `plugins/Test/Test.c` and
`plugins/Test/Test.json`. The manifest can be named `plugin.json`,
`<Folder>.json`, or any `.json`; the source can be `plugin.c`, `<Folder>.c`, or
any `.c`.

### Local plugins

Custom plugins can also live directly in
`~/.config/vexocord/plugins/<plugin-id>/`. On the **Plugins** page click
**Add plugin** to create an example plugin and open the plugins folder. Each
local plugin folder has:

- `plugin.json` — manifest
- `plugin.so` on Linux (or `plugin.dll` on Windows) — shared library exporting
  `vexocord_plugin_init(VexoHost *)` and `vexocord_plugin_shutdown(void)`
- optional `plugin.c` source and a `data/` folder created at runtime

Compile a local plugin with:

```bash
cc -shared -fPIC -O2 plugin.c -o plugin.so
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

- `id` — unique plugin id (required for local plugins; remote folders fall back
  to the folder name). Use lowercase words separated by `-`.
- `name` — display name.
- `description` — shown on the plugin row/page.
- `entry` — the shared library filename inside the plugin folder
  (`plugin.so` on Linux). Remote sync sets this automatically.
- `builtin` — must be `false` or omitted for custom plugins.
- `settings` — optional list of settings shown in the plugin page:
  - `type: "bool"` with `default: true|false`
  - `type: "integer"` with `default`, optional `min` and `max`
  - `type: "text"` with `default: "..."`
  - `type: "choice"` or `"select"` with `default` and `options` (strings or
    `{ "value": "...", "label": "..." }`)
  - `type: "list"` or `"multi"` with `default` array and `options`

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

Themes are simple `.theme` files in `~/.config/vexocord/themes/`:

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
- Open **Settings → VexoCord → Themes** to pick **Discord theme (native)** or a
  bundled/user theme. Selecting a theme immediately recolours the native
  client; **Discord theme (native)** restores Phoenix's stock colours.
- Use **New theme** to create a user theme from the active colours, **Cycle
  theme** to switch quickly, or edit any `.theme` file directly. Copy a new
  `.theme` file into the themes folder and reopen/refresh the Themes page to
  see it.
- Bundled seed themes: **Vexo Dark**, **Vexo Midnight**, and **Vexo Light**.

## Cloud (WIP)

Settings sync is on the roadmap and is not wired up yet.

## Linux and Windows

- **Linux**: the curl installer is a single file with VexoCord bundled inside.
  The Early-Rust launcher runs `lib/vexocord/vexocord run` inside the installed
  app folder (`~/.early-rust` or `/opt/Early-Rust`), starting Discord Phoenix
  through VexoCord with plugins and themes active. Remote plugin
  fetching/compiling and in-client hooks are active here.
- **Windows**: the curl installer is also self-contained with VexoCord bundled
  inside. It deploys VexoCord's Windows launcher
  (`vexocord\vexocord.exe`) with the built-in themes, example plugin and docs,
  and seeds your profile under `%APPDATA%\vexocord` (with
  `%LOCALAPPDATA%\vexocord` for local state). The Windows launcher prepares the
  profile and starts `DiscordDevelopment.exe`; pass `--no-mods` to skip profile
  preparation. Native in-client injection (live plugin/theme hooks into the
  Discord process) is currently Linux-only.

## Uninstall

Removing Early-Rust deletes VexoCord's installed payload and user files
(`~/.config/vexocord`, `~/.local/share/vexocord` on Linux;
`%APPDATA%\vexocord`, `%LOCALAPPDATA%\vexocord` on Windows).
