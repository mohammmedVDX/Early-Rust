#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    const char *name;
    const char *version;
    bool busy;
} read_all_ctx_t;

static read_all_ctx_t g_ctx = {
    .name = "read_all",
    .version = "0.1.0",
    .busy = false
};

/* Replace these two with the host function pointers from docs.md */
static int host_collect_unread_ids(char ***out_ids, size_t *out_count) {
    *out_ids = NULL;
    *out_count = 0;
    return 0;
}

static int host_ack_target(const char *id) {
    (void)id;
    return 0;
}

int early_plugin_init(void) {
    fprintf(stderr, "[%s] loaded (%s)\n", g_ctx.name, g_ctx.version);
    return 0;
}

void early_plugin_on_read_all(void) {
    if (g_ctx.busy) {
        return;
    }
    g_ctx.busy = true;

    char **ids = NULL;
    size_t count = 0;
    if (host_collect_unread_ids(&ids, &count) == 0 && ids != NULL) {
        for (size_t i = 0; i < count; i++) {
            host_ack_target(ids[i]);
            free(ids[i]);
            usleep(120000);
        }
        free(ids);
    }

    g_ctx.busy = false;
}

void early_plugin_shutdown(void) {
    fprintf(stderr, "[%s] unloaded\n", g_ctx.name);
}
