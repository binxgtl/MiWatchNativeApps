#include "games.h"
#include "ui.h"

static DinoGame game;
static lv_obj_t *dino, *rock, *status, *subtitle, *tap;
static void *timer;
static unsigned best;
static bool ready;
static uint32_t seed = 27;
enum { TRACK_Y = 310 };

static void stop(void)
{
    if (!timer) return;
    lv_timer_delete(timer);
    timer = 0;
}

static void score(void)
{
    char text[40];
    snprintf(text, sizeof(text), "Score %u  |  Best %u", game.score, best);
    lv_label_set_text(status, text);
}

static void render(void)
{
    lv_obj_align(dino, LV_ALIGN_TOP_LEFT, 18, TRACK_Y - 28 - game.lift);
    lv_obj_align(rock, LV_ALIGN_TOP_LEFT, game.x, TRACK_Y - game.height);
}

static void tick(lv_timer_t *t)
{
    (void)t;
    unsigned previous = game.score;
    bool alive = dino_tick(&game);
    if (game.score != previous) {
        lv_obj_set_size(rock, 16, game.height);
        score();
    }
    render();
    if (!alive) {
        if (game.score > best) best = game.score;
        stop();
        score();
        lv_label_set_text(subtitle, "Try again?");
        lvx_btn_set_text_fmt(tap, "%s", "RESTART");
    }
}

static void press(lv_event_t *e)
{
    (void)e;
    if (!ready) return;
    if (timer) {
        dino_jump(&game);
        return;
    }
    arcade_random(&seed);
    dino_reset(&game, seed);
    lv_obj_set_size(rock, 16, game.height);
    render();
    score();
    timer = lv_timer_create(tick, 40, 0);
    if (!timer) {
        lv_label_set_text(subtitle, "Timer unavailable");
        return;
    }
    lv_label_set_text(subtitle, " ");
    lvx_btn_set_text_fmt(tap, "%s", "JUMP");
}

int arcade_dino_close(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)parent;
    (void)data;
    stop();
    if (game.score > best) best = game.score;
    return 0;
}

static void on_delete(lv_event_t *e)
{
    (void)e;
    ready = false;
    stop();
}

int arcade_dino_create(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)data;
    stop();
    ready = false;
    lv_obj_t *root = arc_box(parent, 0, 0, 336, 480, ARCADE_BG);
    if (!root || !arc_label(root, 35, "DINO HOP")) return 0;
    status = arc_label(root, 78, "");
    subtitle = arc_label(root, 129, "Tap JUMP to clear rocks");
    lv_obj_t *track = arc_box(root, 16, 169, 304, 155, 0xff202a43u);
    if (!status || !subtitle || !track) return 0;
    if (!arc_box(root, 16, TRACK_Y, 304, 3, ARCADE_BLUE)) return 0;
    rock = arc_box(root, 302, TRACK_Y - 28, 16, 28, ARCADE_GOLD);
    dino = lv_image_create(root, 0);
    if (!rock || !dino) return 0;
    lv_image_set_src(dino, "/data/arc_dino.png");
    tap = arc_button(root, 24, 352, 288, 85, "START", press, 0);
    if (!tap) return 0;
    /* LVGL 9 DELETE event. Page pause/stop also release the timer. */
    lv_obj_add_event_cb(root, on_delete, 36u, 0);
    dino_reset(&game, seed);
    render();
    score();
    ready = true;
    return 0;
}

int arcade_dino_resume(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)parent;
    (void)data;
    if (ready && !timer) {
        lv_label_set_text(subtitle, "Tap to start a new run");
        lvx_btn_set_text_fmt(tap, "%s", "START");
        score();
    }
    return 0;
}
