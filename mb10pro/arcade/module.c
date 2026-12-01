#include <stdbool.h>
#include "ui.h"
#include "common/nuttx/syslog.h"

#define TAG "[arcade]"
/* Separate from Calculator's 0xC1. Runtime lookup must confirm all three. */
enum { ARCADE_CHESS = 0xC8, ARCADE_BLOCKS = 0xC9, ARCADE_DINO = 0xCA };
static void *post_timer_id;
static bool registered;

static char *chess_name(void) { return "Chess"; }
static char *blocks_name(void) { return "Mosaic"; }
static char *dino_name(void) { return "Dino Hop"; }

static miwear_app_t apps[] = {
    { .name = "com.binxgtl.arcade.chess", .icon = "/data/arc_chess.png",
      .app_id = ARCADE_CHESS, .app_get_name = chess_name },
    { .name = "com.binxgtl.arcade.mosaic", .icon = "/data/arc_blocks.png",
      .app_id = ARCADE_BLOCKS, .app_get_name = blocks_name },
    { .name = "com.binxgtl.arcade.dino", .icon = "/data/arc_runner.png",
      .app_id = ARCADE_DINO, .app_get_name = dino_name },
};
static miwear_page_t pages[] = {
    { .page_name = "main", .app_id = ARCADE_CHESS, .layer = 1, .on_create = arcade_chess_create },
    { .page_name = "main", .app_id = ARCADE_BLOCKS, .layer = 1, .on_create = arcade_blocks_create },
    { .page_name = "main", .app_id = ARCADE_DINO, .layer = 1,
      .on_create = arcade_dino_create, .on_resume = arcade_dino_resume,
      .on_pause = arcade_dino_close,
      .on_stop = arcade_dino_close, .on_destroy = arcade_dino_close },
};

static void register_apps(lv_timer_t *timer)
{
    lv_timer_delete(timer);
    post_timer_id = 0;
    for (unsigned i = 0; i < 3; ++i) {
        if (app_lookup(apps[i].app_id)) {
            syslog(LOG_ERR, "%s app ID 0x%x in use\n", TAG, apps[i].app_id);
            return;
        }
    }
    for (unsigned i = 0; i < 3; ++i) {
        miwear_page_t *one_page[] = { &pages[i] };
        int rc = g_packagemanager_api->install(&apps[i], one_page, 1);
        if (rc != 0) {
            syslog(LOG_ERR, "%s install failed %x rc=%d\n", TAG, apps[i].app_id, rc);
            return;
        }
        registered = true;
        rc = app_launcher_add(apps[i].app_id);
        syslog(LOG_WARN, "%s launcher %x rc=%d\n", TAG, apps[i].app_id, rc);
    }
    syslog(LOG_WARN, "%s registration finished\n", TAG);
}

__attribute__((constructor)) int module_initialize(void)
{
    post_timer_id = lv_timer_create(register_apps, 500, 0);
    if (!post_timer_id) syslog(LOG_ERR, "%s registration timer unavailable\n", TAG);
    return 0;
}

__attribute__((destructor, used)) static void module_uninitialize(void)
{
    if (registered || post_timer_id)
        syslog(LOG_ERR, "%s reboot required after registration; do not unload\n", TAG);
}
