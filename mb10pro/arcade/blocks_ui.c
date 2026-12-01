#include "games.h"
#include "ui.h"

static BlockGame game;
static lv_obj_t *cells[64], *tiles[3][16], *tray[3], *status;
static uint8_t drawn[8];
static uint32_t seed = 0x5deece66u;
static int selected;
static bool ready;

static void render(void)
{
    for (int y = 0; y < 8; ++y) {
        unsigned diff = drawn[y] ^ game.row[y];
        for (int x = 0; x < 8; ++x)
            if (diff & (1u << x))
                lv_obj_set_style_bg_color(cells[y * 8 + x],
                    game.row[y] & (1u << x) ? ARCADE_MINT : ARCADE_MUTED, 0);
        drawn[y] = game.row[y];
    }
    for (int n = 0; n < 3; ++n) {
        unsigned shape = blocks_shape(game.pieces[n]);
        lvx_btn_set_style_bg_color(tray[n], n == selected ? ARCADE_BLUE : ARCADE_MUTED);
        for (int i = 0; i < 16; ++i) arc_show(tiles[n][i], shape & (1u << i));
    }
    char text[40];
    if (!blocks_has_move(&game)) snprintf(text, sizeof(text), "No moves  |  %u", game.points);
    else snprintf(text, sizeof(text), "Score %u", game.points);
    lv_label_set_text(status, text);
}

static void press(lv_event_t *e)
{
    if (!ready) return;
    int key = arc_key(e);
    if (key == 67) {
        arcade_random(&seed);
        blocks_reset(&game, seed);
        selected = -1;
    } else if (key >= 64) {
        if (game.pieces[key - 64]) selected = key - 64;
    } else if (selected >= 0 && blocks_play(&game, selected, key & 7, key >> 3)) {
        selected = -1;
    }
    render();
}

int arcade_blocks_create(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)data;
    ready = false;
    lv_obj_t *root = arc_box(parent, 0, 0, 336, 480, ARCADE_BG);
    if (!root || !arc_label(root, 13, "MOSAIC")) return 0;
    status = arc_label(root, 47, "");
    if (!status) return 0;
    for (int i = 0; i < 64; ++i) {
        cells[i] = arc_box(root, 16 + 38 * (i & 7), 82 + 38 * (i >> 3),
                           36, 36, ARCADE_MUTED);
        if (!cells[i]) return 0;
        lv_obj_add_flag(cells[i], ARCADE_CLICKABLE);
        lv_obj_add_event_cb(cells[i], press, ARCADE_EVENT_CLICKED, (void *)(intptr_t)i);
    }
    for (int n = 0; n < 3; ++n) {
        tray[n] = arc_button(root, 16 + n * 76, 401, 70, 63, "", press, 64 + n);
        if (!tray[n]) return 0;
        for (int i = 0; i < 16; ++i) {
            tiles[n][i] = arc_box(tray[n], 9 + 10 * (i & 3), 7 + 10 * (i >> 2), 9, 9, ARCADE_GOLD);
            if (!tiles[n][i]) return 0;
        }
    }
    if (!arc_button(root, 244, 401, 76, 63, "NEW", press, 67)) return 0;
    for (int i = 0; i < 8; ++i) drawn[i] = 0;
    arcade_random(&seed);
    blocks_reset(&game, seed);
    selected = -1;
    ready = true;
    render();
    return 0;
}
