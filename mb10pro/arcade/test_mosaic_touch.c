/* Feed firmware-shaped events into the page callback without booting LVGL. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define MB10P_ARCADE_UI_H
#define LV_ALIGN_TOP_LEFT 1
#define ARCADE_CLICKABLE 2

typedef struct {
    uint32_t color, flags;
    bool shown;
    int x, y;
} lv_obj_t;

typedef struct {
    void *current_target, *target;
    uint32_t code;
    void *user_data;
    const void *param;
} lv_event_t;

static lv_obj_t pool[145];
static unsigned used;
static lv_obj_t *arc_box(lv_obj_t *p, int x, int y, int w, int h, uint32_t color)
{
    (void)p; (void)w; (void)h;
    assert(used < sizeof(pool) / sizeof(pool[0]));
    lv_obj_t *o = &pool[used++];
    o->x = x;
    o->y = y;
    o->color = color;
    o->shown = true;
    return o;
}
static lv_obj_t *arc_label(lv_obj_t *p, int y, const char *text)
{
    (void)text;
    return arc_box(p, 0, y, 0, 0, 0);
}
static lv_obj_t *arc_button(lv_obj_t *p, int x, int y, int w, int h,
                            const char *text, void (*action)(lv_event_t *), int key)
{
    (void)text; (void)action; (void)key;
    return arc_box(p, x, y, w, h, 0);
}
static unsigned lv_obj_get_event_code(lv_obj_t *e) { return ((lv_event_t *)e)->code; }
static void *lv_event_get_user_data(lv_event_t *e) { return e->user_data; }
static void lv_obj_set_style_bg_color(lv_obj_t *o, uint32_t c, int state)
{
    (void)state;
    o->color = c;
}
static void lv_obj_add_flag(lv_obj_t *o, uint32_t flags) { o->flags |= flags; }
static void lv_obj_clear_flag(lv_obj_t *o, uint32_t flags) { o->flags &= ~flags; }
static void arc_show(lv_obj_t *o, bool shown) { o->shown = shown; }
static void lv_obj_align(lv_obj_t *o, int align, int x, int y)
{
    (void)align;
    o->x = x;
    o->y = y;
}
static void lv_label_set_text(lv_obj_t *o, const char *s) { (void)o; (void)s; }
static void lv_obj_set_width(lv_obj_t *o, int w) { (void)o; (void)w; }
static void lv_obj_set_style_text_align(lv_obj_t *o, int a, int s)
{ (void)o; (void)a; (void)s; }
static void lv_obj_set_style_bg_opa(lv_obj_t *o, int a, int s)
{ (void)o; (void)a; (void)s; }
static void lv_obj_add_event_cb(lv_obj_t *o, void (*cb)(lv_event_t *), uint8_t c, void *d)
{ (void)o; (void)cb; (void)c; (void)d; }

#include "blocks_ui.c"

static void event(unsigned code)
{
    lv_event_t e = {.code = code, .user_data = catcher};
    press(&e);
}

static void at(int x, int y, unsigned code)
{
    ArcadePoint point = {x, y};
    ArcadeHitTest hit = {.point = &point};
    lv_event_t e = {.code = TOUCH_HIT_TEST, .user_data = catcher, .param = &hit};
    press(&e);
    event(code);
}

int main(void)
{
    arcade_blocks_create(NULL, NULL, NULL);
    game.pieces[0] = 2;
    game.pieces[1] = 2;
    game.pieces[2] = 1;
    at(GRID_X + 8, TRAY_Y + 18, TOUCH_PRESSED);
    at(GRID_X + 10, 104, TOUCH_PRESSING);
    assert(ghost->shown);
    at(GRID_X + CELL + 9, GRID_Y + 2 * CELL + DRAG_LIFT + 5, TOUCH_PRESSING);
    assert(!ghost->shown && game.points == 0);
    assert(cells[17]->color == hint_colors[0] && cells[18]->color == hint_colors[0]);
    event(TOUCH_RELEASED);
    assert(game.row[2] == 6 && game.points == 2 && !game.pieces[0]);
    assert(cells[17]->color == tile_colors[0] && cells[18]->color == tile_colors[0]);

    at(GRID_X + TRAY_STEP + 8, TRAY_Y + 18, TOUCH_PRESSED);
    at(GRID_X + CELL + 9, GRID_Y + 2 * CELL + DRAG_LIFT + 5, TOUCH_PRESSING);
    assert(cells[17]->color == 0xff843c54u);
    event(TOUCH_RELEASED);
    assert(game.points == 2 && game.pieces[1] == 2);
    at(GRID_X + TRAY_STEP + 8, TRAY_Y + 18, TOUCH_PRESSED);
    at(GRID_X + CELL + 9, GRID_Y + DRAG_LIFT + 5, TOUCH_PRESSING);
    event(TOUCH_LOST);
    event(TOUCH_RELEASED);
    assert(game.points == 2 && !game.row[0] && cells[1]->color == empty_color);

    at(GRID_X + 2 * TRAY_STEP + 8, TRAY_Y + 18, TOUCH_PRESSED);
    event(TOUCH_RELEASED);
    at(GRID_X + 9, GRID_Y + 5, TOUCH_PRESSED);
    event(TOUCH_RELEASED);
    assert(game.row[0] == 1 && game.points == 3);
    puts("Mosaic touch: drag ghost, snap, commit, overlap, lost touch and tap-to-place");
    return 0;
}
