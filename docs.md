# VexoCord (built into Early-Rust)

VexoCord is the mod layer that ships with Early-Rust. VexoCord starts
automatically before Discord Phoenix and gives you **Plugins**, **Themes**, and
**Cloud (WIP)**. This guide covers installing plugins, writing your own
plugins, and creating themes.

On Linux, open Discord's **Settings → VexoCord** to manage plugins and themes
in the client. On Windows, VexoCord starts with Discord and at Windows sign-in
and runs its proxy-side built-in plugins, remote plugin loader, and the
in-client `/vexocord` plugin panel, including plugin toggles/settings and the
clickable **Update needed** control. The native **Settings → VexoCord** page,
the rail/bottom-bar drawing hooks, and live theme recolouring are not available
there yet.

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
- **Read All** — built in as `read-all`: `/read-all` (and the Read All button
  under Home in the server rail on Linux) marks every unread channel and DM as
  read through Discord's bulk ack endpoint. It learns read states at login, so
  restart Discord after turning it on. An external folder whose manifest uses
  the id `read-all` is ignored unless it sets `"override_builtin": true`; old
  external read-all stubs are cleaned up by remote sync and stale `debounce_ms`
  config keys are migrated away.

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
  yourself; install a compiled `plugin.dll` there and use `/vexocord` in
  Discord to toggle and configure your plugins).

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

Restart Early-Rust after adding or changing a local plugin. To debug a bound
action through the running control socket, use `vexocord act <plugin-id>
<action-name>` (for example `vexocord act read-all read_all`).

The loader supports **C ABI v1 and v2**. A library that does not export
`vexocord_plugin_abi_version()` is treated as v1. Export it (returning `2`) to
use v2; a v2 plugin may be loaded by an older host only if it keeps working
with the v1 struct prefix. The loader validates `plugin.json` and logs clear
warnings for invalid ids, unsafe entry names, duplicate setting keys, missing
choice options, bad min/max ranges, or `builtin: true`. External plugins with
the same id as a built-in are skipped unless their manifest sets
`"override_builtin": true`. Dropping/unloading a plugin clears its callbacks,
actions, controls, buttons, cached session/read state, and calls its shutdown
export before closing the library, so a reload starts clean.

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
- `override_builtin` — optional boolean. When `true`, an external plugin may
  replace a built-in with the same id (for example `read-all`). Otherwise a
  colliding external folder is ignored with a warning.
- `events` — optional list of gateway event names (`"*"` for all) that a v2
  plugin subscribes to. Omitted means `"*"` for v2 and `MESSAGE_CREATE` only
  for v1.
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

### Plugin C ABI (versions 1 and 2)

Every shared library exports `vexocord_plugin_init(VexoHost *)` and
`vexocord_plugin_shutdown(void)`. A v1 library is detected when it does not
export `vexocord_plugin_abi_version()`; a v2 library exports that function and
returns `2`. The `VexoHost` struct is append-only: v1 plugins use the first six
callback fields, and v2 plugins may also use the remaining callbacks.

```c
#include <stddef.h>
#include <string.h>

typedef struct VexoHost {
    int abi_version;
    /* ABI v1 */
    void (*log)(const char *message);
    const char *(*get_config)(const char *key);
    void (*set_config)(const char *key, const char *value);
    const char *(*data_dir)(void);
    void (*on_message)(void (*callback)(const char *message_json));
    /* ABI v2 */
    void (*on_event)(void (*callback)(const char *event_json));
    void (*on_fetch_result)(void (*callback)(const char *result_json));
    void (*enqueue_fetch)(const char *fetch_json);
    void (*send_gateway)(unsigned char op, const char *payload_json);
    void (*register_action)(const char *name, const char *(*handler)(const char *request_json));
    void (*register_control)(const char *name, const char *(*handler)(const char *name, const char *input_json));
    void (*register_button)(const char *label, const char *action);
    const char *(*session_json)(void);
    const char *(*read_state_json)(void);
} VexoHost;

static VexoHost *host;

static void on_event(const char *event_json) {
    if (!host || !event_json) return;
    if (strstr(event_json, "\"type\":\"READY\"") != NULL) {
        if (host->log) {
            const char *read = host->read_state_json ? host->read_state_json() : NULL;
            host->log(read ? read : "read state unavailable");
        }
        if (host->enqueue_fetch)
            host->enqueue_fetch("{\"method\":\"GET\",\"route\":\"/users/@me\",\"tag\":\"me\"}");
    }
}

static void on_fetch_result(const char *result_json) {
    if (host && host->log && result_json) host->log(result_json);
}

static const char *on_action(const char *request_json) {
    (void)request_json;
    return "{\"ok\":true}";
}

static const char *on_control(const char *name, const char *input_json) {
    (void)name;
    (void)input_json;
    return "{\"ok\":true}";
}

int vexocord_plugin_abi_version(void) { return 2; }

int vexocord_plugin_init(VexoHost *api) {
    if (!api || api->abi_version < 1) return 1;  /* non-zero = load failure */
    host = api;
    if (api->abi_version >= 2) {
        if (api->on_event) api->on_event(on_event);
        if (api->on_fetch_result) api->on_fetch_result(on_fetch_result);
        if (api->register_action) api->register_action("demo", on_action);
        if (api->register_control) api->register_control("demo", on_control);
        if (api->register_button) api->register_button("Example", "demo");
    } else if (api->on_message) {
        api->on_message(NULL);
    }
    if (host->log) host->log("my plugin loaded");
    return 0;
}

void vexocord_plugin_shutdown(void) {
    if (host && host->log) host->log("my plugin stopped");
    host = NULL;
}
```

Host callbacks (all strings are NUL-terminated UTF-8 JSON; callbacks run on
the proxy thread and must return quickly):

- `log(message)` — write a line to VexoCord's log.
- `get_config(key)` / `set_config(key, value)` — read/write the plugin's
  current setting values as text (`"1"`/`"0"` for bool, decimal for integer,
  comma-separated values for lists).
- `data_dir()` — plugin-owned data directory (`.../plugins/<id>/data`).
- `on_message(callback)` — v1 callback receiving `MESSAGE_CREATE` payloads as
  `{"type":"MESSAGE_CREATE","data":{...}}`.
- `on_event(callback)` — v2 callback receiving every subscribed gateway event
  as `{"type":"<EVENT>","seq":<number>,"data":{...}}`.
- `on_fetch_result(callback)` — v2 callback receiving each completed
  enqueued fetch as JSON with `tag`, `ok`, `status`, `content_type`,
  `body_base64`, `body_text`, `json` (or `error` on failure).
- `enqueue_fetch(fetch_json)` — v2 fetch enqueue. Accepts one request object
  or an array. Keys: `method`, and one of `route` (Discord API), `url` (web)
  or `stored` (stored response); optional `tag`, `store`, `headers`
  (object or `{name,value}` array), `body` (JSON), `raw`
  (`{content_type,base64}`), `follow_redirects: false`.
- `send_gateway(op, payload_json)` — v2 enqueue of a gateway command with
  numeric Discord opcode and JSON or text payload.
- `register_action(name, handler)` — register a named action callable through
  the control protocol (`vexocord act <plugin-id> <name>` and the Actions
  view). Pass `NULL` as the handler to remove it. The callback receives
  `{"action":"<name>"}` and returns a JSON string (or `NULL` for none).
- `register_control(name, handler)` — register a named structured control
  callable through the control/plugin API. The callback receives the control
  name and JSON input, and returns a JSON string (or `NULL` for `null`).
- `register_button(label, action)` — v2 declaration of a button label and its
  action (JSON string or object). Registered buttons are returned by the
  `buttons` query (`vexocord query <plugin-id> buttons`).
- `session_json()` — read-only snapshot of the current Discord session
  (`logged_in`, `user_id`, `user`, `premium_type`, `user_flags`,
  `blocked_users`, `channel_guilds`, `emoji_guilds`, `sticker_guilds`,
  `gateway_session`).
- `read_state_json()` — read-only snapshot of observed read state (`ready`,
  `partial`, `entries`, `acks`, `last_unread_update`).

If `vexocord_plugin_init` returns non-zero or the library is missing the
required symbols, VexoCord logs a warning and keeps running without the plugin.
Errors from invalid fetches, manifests, or callback panics are logged without
taking down the proxy.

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
  endpoint, and local state), creates Desktop and Start Menu shortcuts named
  **Early-Rust** that launch `vexocord.exe`, and adds a Windows sign-in
  autostart entry (`HKCU\Software\Microsoft\Windows\CurrentVersion\Run` value
  `Early-Rust`) pointing at `vexocord.exe`. Re-running the installer from an
  older Early-Rust build updates VexoCord, restores the sign-in autostart
  entry, retargets existing Desktop/Start Menu/pinned shortcuts that still
  point at `DiscordDevelopment.exe`, and removes stale VexoCord payload files.
  - At launch, `vexocord.exe` starts `DiscordDevelopment.exe` suspended,
    injects `vexocord_shim.dll`, resumes Discord, and routes Discord's traffic
    through VexoCord's local TLS proxy. The shim redirects Discord's DNS and
    socket calls (`ws2_32`) to the proxy, disables WinHTTP proxy discovery, and
    makes Phoenix accept VexoCord's local certificate authority in-process for
    intercepted connections (no certificate is added to the Windows Root store,
    so no security prompt or administrator rights are needed).
  - The Windows sign-in autostart entry starts VexoCord automatically when you
    sign in to Windows, so Discord opens through VexoCord without launching it
    by hand. The launcher also registers this entry itself whenever it starts
    normally, so starting VexoCord from its shortcut once is enough. The
    uninstaller removes it.
  - Proxy-side features work today: **Message Logger**, **Fake Nitro** proxy
    rewrites, remote/local plugins compiled to `plugin.dll` (bundled TinyCC
    first, then `gcc`, `clang`, or `cc`), and the in-client `/vexocord` plugin
    panel inside Discord (toggles and settings for every plugin). Remote plugin
    caching works the same as on Linux.
  - Not yet wired up on Windows: the native Discord **Settings → VexoCord**
    page, live theme recolouring, the **Platform Indicators** drawing layer,
    and plugin notification toasts.
  - Update checks and the clickable **Update needed** control work on Windows
    through the `/vexocord` panel; Windows replacement is performed by the
    detached helper described under **Updating VexoCord**.
  - Pass `--no-mods` to start Discord Phoenix directly without VexoCord
    proxying (profile preparation is skipped as well).

## Updating VexoCord

VexoCord checks the upstream GitHub repository (`mohammmedVDX/Early-Rust`) on
startup and on demand. A newer release tag, or a newer branch commit when no
release is published, shows a clickable **Update needed** control:

- In Discord's `/vexocord` panel on Linux and Windows (overview row/button).
- On Linux, **Settings → VexoCord → Status** and a rail tile under Home.
- Through the launcher CLI:

```bash
vexocord update status          # cached status; no network request
vexocord update check           # ask GitHub now (uses ETag caching)
vexocord update apply --dry-run # print the plan, dirty files and backup path
vexocord update plan            # alias for apply --dry-run
vexocord update apply           # download/build, install, then restart Discord
```

Clicking **Update needed** starts the same apply flow (or shuts down VexoCord
if an update was already staged and is waiting for a restart).

What is excluded and preserved:

- Plugin folders are never changed by the updater: the repository
  `plugins/` tree is ignored for dirty detection, and the user plugin folder
  (`~/.config/vexocord/plugins` on Linux, `%APPDATA%\vexocord\plugins` on
  Windows) is never copied, deleted, or backed up.
- Modified **tracked** files outside `plugins/` in a local git checkout are
  copied to `backups/update-<timestamp>/` (with a manifest) before a source
  update; untracked files are left alone.
- Updater state, cache, lock, staged downloads, and backups live under
  VexoCord's data directory (`~/.local/share/vexocord/` on Linux,
  `%LOCALAPPDATA%\vexocord\` on Windows): `update-state.json`, `update.lock`,
  `updates/`, and `backups/`. They never live under `plugins/`.

How an update is installed:

- If a GitHub release has a matching prebuilt asset (`-linux-x86_64` on Linux,
  `-windows-msvc` on Windows), it is downloaded (SHA-256 verified when the
  release provides a digest), extracted, and staged.
- Otherwise VexoCord falls back to a local source checkout: `git pull --ff-only`
  followed by `cargo build --release --workspace` on Linux, or
  `cargo build --release -p vexocord -p vexocord-shim` on Windows. An installed
  copy without source cannot use this fallback and reports that no source
  checkout was found; environment overrides `VEXOCORD_UPDATE_REPO`,
  `VEXOCORD_UPDATE_BRANCH`, `VEXOCORD_UPDATE_API`, `VEXOCORD_SOURCE_DIR`, and
  `VEXOCORD_UPDATE_CURRENT_VERSION` are available for testing or forks.
- On Linux the new binary/shim is atomically renamed into place and a detached
  `sh` helper waits for VexoCord to exit, then relaunches `vexocord run`.
- On Windows a detached `cmd.exe` helper waits for the old process, moves the
  staged `vexocord.exe` and `vexocord_shim.dll` into place, starts the new
  `vexocord.exe run`, and deletes itself. The old launcher exits cleanly after
  the control response is sent.
- After restart, the control socket is re-created and the update state is
  re-verified.

## Uninstall

Removing Early-Rust deletes VexoCord's installed payload and user files
(`~/.config/vexocord`, `~/.local/share/vexocord` on Linux;
`%APPDATA%\vexocord`, `%LOCALAPPDATA%\vexocord` on Windows). On Linux,
`--purge` with `--uninstall` also removes Discord Phoenix user data; on
Windows, delete `%APPDATA%\discord-phoenix` and `%LOCALAPPDATA%\discord-phoenix`
if present to remove local Discord data.
