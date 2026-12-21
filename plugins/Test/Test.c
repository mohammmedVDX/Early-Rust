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

int vexocord_plugin_init(VexoHost *api) {
    if (!api || api->abi_version != 1) return 1;
    host = api;
    if (host->log) host->log("Test plugin loaded");
    return 0;
}

void vexocord_plugin_shutdown(void) {
    if (host && host->log) host->log("Test plugin stopped");
    host = NULL;
}
