#include <stddef.h>
#include "games.h"
#include "ui.h"

enum {
    CELL = 37, GRID_X = 20, GRID_Y = 94, TRAY_Y = 400, TRAY_STEP = 100,
    DRAG_TILE = 18, DRAG_LIFT = 41,
    TOUCH_PRESSED = 1, TOUCH_PRESSING = 2, TOUCH_LOST = 3, TOUCH_RELEASED = 8,
    TOUCH_HIT_TEST = 19, PRESS_LOCK = 1u << 13, GESTURE_BUBBLE = 1u << 15,
    ADVANCED_HIT_TEST = 1u << 16,
};

static const uint32_t tile_colors[3] = {0xff43c490u, 0xfff1bb6eu, 0xff9a9df5u};
static const uint32_t hint_colors[3] = {0xff286350u, 0xff775a30u, 0xff515483u};
static const uint32_t empty_color = 0xff232c40u;

static BlockGame game;
static lv_obj_t *cells[64], *tiles[3][16], *tray[3], *status, *message;
static lv_obj_t *catcher, *ghost, *ghost_tiles[16];
static uint32_t board_colors[64];
static uint8_t pigments[64];
static uint32_t seed = 0x5deece66u;
static int selected, touch_x, touch_y, start_x, start_y;
static bool ready, held, dragging, have_point;

/*
 * Vela LVGL 9 hit testing supplies a pointer to the local touch point as the
 * first member of lv_hit_test_info_t. The target firmware's event veneers
 * establish the struct layout through user_data (+0x0c); param follows at +0x10
 * in the Vela LVGL ABI. Do not use the payload from any other event.
 */
typedef struct { int32_t x, y; } ArcadePoint;
typedef struct { const ArcadePoint *point; } ArcadeHitTest;
typedef struct {
    void *current_target;
    void *target;
    uint32_t code;
    void *user_data;
    const ArcadeHitTest *param;
} ArcadeHitEvent;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(ArcadeHitEvent, param) == 16, "Vela ARM32 LVGL event layout");
#endif

static void read_point(lv_event_t *e)
{
    if (lv_obj_get_event_code((lv_obj_t *)e) != TOUCH_HIT_TEST ||
        lv_event_get_user_data(e) != catcher)
        return;

    const ArcadeHitTest *hit;
    __builtin_memcpy(&hit, (const unsigned char *)e + offsetof(ArcadeHitEvent, param), sizeof(hit));
    if (!hit || ((uintptr_t)hit & 3u)) return;
    const ArcadePoint *point = hit->point;
    if (!point || ((uintptr_t)point & 3u)) return;
    if ((unsigned)point->x >= 336 || (unsigned)point->y >= 480) return;
    touch_x = point->x;
    touch_y = point->y;
    have_point = true;
}

static unsigned shape(void)
{
    return selected >= 0 ? blocks_shape(game.pieces[selected]) : 0;
}

static bool project_to_board(int *column, int *row)
{
    int y = touch_y - DRAG_LIFT;
    if (touch_x < GRID_X || touch_x >= GRID_X + 8 * CELL ||
        y < GRID_Y || y >= GRID_Y + 8 * CELL)
        return false;
    *column = (touch_x - GRID_X) / CELL;
    *row = (y - GRID_Y) / CELL;
    return true;
}

static bool moved(void)
{
    int dx = touch_x - start_x;
    int dy = touch_y - start_y;
    return dx * dx + dy * dy > 36;
}

static void paint_board(int column, int row)
{
    unsigned mask = shape();
    bool valid = blocks_can_place(&game, selected, column, row);
    for (int i = 0; i < 64; ++i) {
        int x = i & 7, y = i >> 3;
        uint32_t color = pigments[i] ? tile_colors[pigments[i] - 1] : empty_color;
        if (column >= 0 && x >= column && y >= row &&
            x < column + 4 && y < row + 4 &&
            (mask & (1u << (4 * (y - row) + x - column))))
            color = valid ? hint_colors[selected] : 0xff843c54u;
        if (color != board_colors[i]) {
            lv_obj_set_style_bg_color(cells[i], color, 0);
            board_colors[i] = color;
        }
    }
}

static void show_selection(void)
{
    for (int n = 0; n < 3; ++n) {
        unsigned mask = blocks_shape(game.pieces[n]);
        lv_obj_set_style_bg_color(tray[n], n == selected ? 0xff354765u : 0xff182134u, 0);
        for (int i = 0; i < 16; ++i)
            arc_show(tiles[n][i], mask & (1u << i));
    }
    if (selected >= 0) {
        unsigned mask = shape();
        for (int i = 0; i < 16; ++i) {
            arc_show(ghost_tiles[i], mask & (1u << i));
            if (mask & (1u << i))
                lv_obj_set_style_bg_color(ghost_tiles[i], tile_colors[selected], 0);
        }
    }
}

static void show_status(void)
{
    char text[32];
    snprintf(text, sizeof(text), "SCORE  %u", game.points);
    lv_label_set_text(status, text);
    lv_label_set_text(message, blocks_has_move(&game) ? "" : "No moves  /  tap NEW");
}

static void cancel_touch(void)
{
    held = false;
    dragging = false;
    have_point = false;
    lv_obj_add_flag(catcher, GESTURE_BUBBLE);
    arc_show(ghost, false);
    paint_board(-1, -1);
}

static void place(int x, int y)
{
    unsigned mask = shape();
    if (!blocks_play(&game, selected, x, y)) return;
    for (int i = 0; i < 16; ++i)
        if (mask & (1u << i)) pigments[(y + (i >> 2)) * 8 + x + (i & 3)] = selected + 1;
    for (int i = 0; i < 64; ++i)
        if (!(game.row[i >> 3] & (1u << (i & 7)))) pigments[i] = 0;
    selected = -1;
    show_selection();
    show_status();
}

static void press(lv_event_t *e)
{
    if (!ready) return;
    switch (lv_obj_get_event_code((lv_obj_t *)e)) {
    case TOUCH_HIT_TEST:
        read_point(e);
        break;
    case TOUCH_PRESSED:
        if (!have_point) break;
        start_x = touch_x;
        start_y = touch_y;
        if (start_y >= TRAY_Y) {
            int slot = (start_x - GRID_X) / TRAY_STEP;
            if (start_x < GRID_X || slot >= 3 || (start_x - GRID_X) % TRAY_STEP >= 95 ||
                !game.pieces[slot]) break;
            selected = slot;
            held = true;
            show_selection();
        }
        break;
    case TOUCH_PRESSING: {
        if (!held || !have_point) break;
        if (!dragging && !moved()) break;
        if (!dragging) lv_obj_clear_flag(catcher, GESTURE_BUBBLE);
        dragging = true;
        int column, row;
        bool on_board = project_to_board(&column, &row);
        arc_show(ghost, !on_board);
        if (!on_board)
            lv_obj_align(ghost, LV_ALIGN_TOP_LEFT, touch_x - DRAG_TILE / 2, touch_y - DRAG_LIFT);
        paint_board(on_board ? column : -1, on_board ? row : -1);
        break;
    }
    case TOUCH_RELEASED: {
        int x, y;
        if (dragging && have_point && project_to_board(&x, &y)) {
            place(x, y);
        } else if (!held && have_point && !moved() && selected >= 0 &&
                   touch_x >= GRID_X && touch_x < GRID_X + 8 * CELL &&
                   touch_y >= GRID_Y && touch_y < GRID_Y + 8 * CELL) {
            place((touch_x - GRID_X) / CELL, (touch_y - GRID_Y) / CELL);
        }
        cancel_touch();
        break;
    }
    case TOUCH_LOST:
        cancel_touch();
        break;
    }
}

static void reset(lv_event_t *event)
{
    (void)event;
    if (!ready) return;
    arcade_random(&seed);
    blocks_reset(&game, seed);
    for (int i = 0; i < 64; ++i) pigments[i] = 0;
    selected = -1;
    cancel_touch();
    show_selection();
    show_status();
}

int arcade_blocks_create(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)data;
    ready = false;
    lv_obj_t *root = arc_box(parent, 0, 0, 336, 480, 0xff101626u);
    if (!root) return 0;
    status = arc_label(root, 48, "");
    message = arc_label(root, 70, "");
    lv_obj_t *title = arc_label(root, 15, "MOSAIC");
    if (!title || !status || !message) return 0;
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 20, 14);
    lv_obj_set_width(title, 170);
    lv_obj_set_style_text_align(title, 0, 0);
    if (!arc_button(root, 244, 13, 72, 42, "NEW", reset, 0)) return 0;

    if (!arc_box(root, 15, 89, 306, 306, 0xff313b55u)) return 0;
    for (int i = 0; i < 64; ++i) {
        cells[i] = arc_box(root, GRID_X + CELL * (i & 7), GRID_Y + CELL * (i >> 3),
                           CELL - 3, CELL - 3, empty_color);
        if (!cells[i]) return 0;
        board_colors[i] = empty_color;
    }
    for (int n = 0; n < 3; ++n) {
        tray[n] = arc_box(root, GRID_X + n * TRAY_STEP, TRAY_Y, 95, 65, 0xff182134u);
        if (!tray[n]) return 0;
        for (int i = 0; i < 16; ++i) {
            tiles[n][i] = arc_box(tray[n], 17 + 15 * (i & 3), 3 + 15 * (i >> 2),
                                  13, 13, tile_colors[n]);
            if (!tiles[n][i]) return 0;
        }
    }

    ghost = arc_box(root, 0, 0, 4 * DRAG_TILE, 4 * DRAG_TILE, 0);
    if (!ghost) return 0;
    lv_obj_set_style_bg_opa(ghost, 0, 0);
    arc_show(ghost, false);
    for (int i = 0; i < 16; ++i) {
        ghost_tiles[i] = arc_box(ghost, DRAG_TILE * (i & 3), DRAG_TILE * (i >> 2),
                                 DRAG_TILE - 2, DRAG_TILE - 2, 0);
        if (!ghost_tiles[i]) return 0;
    }

    catcher = arc_box(root, 12, 91, 312, 375, 0);
    if (!catcher) return 0;
    lv_obj_set_style_bg_opa(catcher, 0, 0);
    lv_obj_add_flag(catcher, ARCADE_CLICKABLE | ADVANCED_HIT_TEST | GESTURE_BUBBLE);
    lv_obj_clear_flag(catcher, PRESS_LOCK);
    const uint8_t events[] = {TOUCH_HIT_TEST, TOUCH_PRESSED, TOUCH_PRESSING,
                              TOUCH_RELEASED, TOUCH_LOST};
    for (unsigned i = 0; i < sizeof(events); ++i)
        lv_obj_add_event_cb(catcher, press, events[i], catcher);
    ready = true;
    reset(0);
    return 0;
}
