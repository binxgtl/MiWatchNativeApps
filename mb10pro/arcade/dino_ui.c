#include "games.h"
#include "ui.h"

enum {
    GROUND = 162, SPRITE_H = 32, ROCK_W = 16,
    EVENT_PRESSED = 1, EVENT_DELETE = 36,
};
static const char *const poses[] = {
    "/data/arc_stride0.png", "/data/arc_stride1.png", "/data/arc_takeoff.png",
};
static const char *const rocks[] = {
    "/data/arc_rock0.png", "/data/arc_rock1.png",
};
static DinoGame game;
static lv_obj_t *dino, *rock, *status, *prompt;
static void *timer;
static unsigned best;
static bool ready;
static uint32_t seed = 27;
static int pose, last_lift;

static lv_obj_t *image(lv_obj_t *root, const char *src, int x, int y)
{
    lv_obj_t *object = lv_image_create(root, 0);
    if (object) {
        lv_obj_clear_flag(object, ARCADE_CLICKABLE | ARCADE_SCROLLABLE);
        lv_image_set_src(object, src);
        lv_obj_align(object, LV_ALIGN_TOP_LEFT, x, y);
    }
    return object;
}

static void stop(void)
{
    if (!timer) return;
    lv_timer_delete(timer);
    timer = 0;
}

static void score(void)
{
    char text[44];
    snprintf(text, sizeof(text), "%04u    BEST %04u", game.score, best);
    lv_label_set_text(status, text);
}

static void render_runner(void)
{
    int next = (game.lift || game.speed_y) ? 2 : (game.ticks / 3) & 1u;
    if (pose != next) {
        pose = next;
        lv_image_set_src(dino, poses[pose]);
    }
    if (last_lift != game.lift) {
        last_lift = game.lift;
        lv_obj_align(dino, LV_ALIGN_TOP_LEFT, DINO_X, GROUND - SPRITE_H - game.lift);
    }
}

static void render_rock(void)
{
    lv_obj_align(rock, LV_ALIGN_TOP_LEFT, game.x, GROUND - game.height);
}

static void set_rock(void)
{
    lv_image_set_src(rock, rocks[game.height > 27]);
    lv_obj_set_size(rock, ROCK_W, game.height);
    render_rock();
}

static void tick(lv_timer_t *t)
{
    (void)t;
    unsigned previous = game.score;
    bool alive = dino_tick(&game);
    render_runner();
    if (game.score != previous) {
        if (game.score > best) best = game.score;
        set_rock();
        score();
    } else {
        render_rock();
    }
    if (!alive) {
        stop();
        lv_image_set_src(dino, poses[0]);
        lv_label_set_text(prompt, "RUN ENDED  /  TAP TO RETRY");
    }
}

static void press(lv_event_t *e)
{
    (void)e;
    if (!ready) return;
    if (timer) {
        dino_jump(&game);
        render_runner();
        return;
    }
    arcade_random(&seed);
    dino_reset(&game, seed);
    set_rock();
    dino_jump(&game);
    render_runner();
    score();
    timer = lv_timer_create(tick, DINO_PERIOD_MS, 0);
    lv_label_set_text(prompt, timer ? "" : "Unable to start  /  tap to retry");
}

int arcade_dino_close(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)parent;
    (void)data;
    stop();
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
    lv_obj_t *root = arc_box(parent, 0, 0, 336, 480, 0xff11141bu);
    if (!root || !arc_label(root, 48, "DINO HOP")) return 0;
    status = arc_label(root, 90, "");
    prompt = arc_label(root, 377, "TAP THE FIELD TO JUMP");
    lv_obj_t *field = arc_box(root, 16, 148, 304, 206, 0xff171c26u);
    if (!status || !prompt || !field || !image(field, "/data/arc_saltflat.png", 0, 0))
        return 0;
    rock = image(field, rocks[1], 300, GROUND - 30);
    dino = image(field, poses[0], DINO_X, GROUND - SPRITE_H);
    if (!rock || !dino) return 0;
    lv_obj_t *touch = arc_box(root, 13, 146, 310, 291, 0);
    if (!touch) return 0;
    lv_obj_set_style_bg_opa(touch, 0, 0);
    lv_obj_add_flag(touch, ARCADE_CLICKABLE);
    lv_obj_add_event_cb(touch, press, EVENT_PRESSED, 0);
    lv_obj_add_event_cb(root, on_delete, EVENT_DELETE, 0);
    dino_reset(&game, seed);
    pose = -1;
    last_lift = -1;
    set_rock();
    render_runner();
    score();
    ready = true;
    return 0;
}

int arcade_dino_resume(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)parent;
    (void)data;
    if (ready && !timer) lv_label_set_text(prompt, "TAP THE FIELD TO START");
    return 0;
}
