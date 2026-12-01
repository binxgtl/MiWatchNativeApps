#include "chess.h"
#include "ui.h"

enum { BTN_NEW = 64, BTN_MODE, BTN_DRAW, BTN_QUEEN, BTN_ROOK,
       BTN_BISHOP, BTN_KNIGHT };
enum { CELL = 38, ORIGIN = 16, TOP = 82 };

static const char *const piece_image[] = {
    "/data/arc_bk.png", "/data/arc_bq.png", "/data/arc_br.png",
    "/data/arc_bb.png", "/data/arc_bn.png", "/data/arc_bp.png", 0,
    "/data/arc_wp.png", "/data/arc_wn.png", "/data/arc_wb.png",
    "/data/arc_wr.png", "/data/arc_wq.png", "/data/arc_wk.png",
};
static Chess game;
static lv_obj_t *cells[64], *pieces[64], *status, *mode;
static lv_obj_t *controls[3], *promotions[4];
static int8_t drawn[64];
static uint32_t colors[64];
static int source, destination;
static bool vs_bot, claim_mode, ready;

static void render(void)
{
    bool promote = destination >= 0;
    for (int n = 0; n < 3; ++n) arc_show(controls[n], !promote);
    for (int n = 0; n < 4; ++n) arc_show(promotions[n], promote);
    for (int sq = 0; sq < 64; ++sq) {
        uint32_t color = ((sq & 7) + (sq >> 3)) & 1 ? 0xff557882u : 0xffe2cda8u;
        if (source == sq) color = ARCADE_GOLD;
        else if (source >= 0 && chess_legal(&game.pos, source, sq)) color = ARCADE_MINT;
        if (colors[sq] != color) {
            lv_obj_set_style_bg_color(cells[sq], color, 0);
            colors[sq] = color;
        }
        int piece = game.pos.board[sq];
        if (drawn[sq] != piece) {
            if (piece) lv_image_set_src(pieces[sq], piece_image[piece + KING]);
            arc_show(pieces[sq], piece != 0);
            drawn[sq] = piece;
        }
    }
    static const char *const results[] = {
        0, "White wins", "Black wins", "Stalemate",
        "Draw: material", "Draw: repetition", "Draw: move limit",
    };
    const char *message = results[game.result];
    if (!message) {
        if (promote) message = "Promote pawn";
        else if (claim_mode) message = "Select move to claim";
        else if (chess_checked(&game.pos, game.pos.side))
            message = game.pos.side == WHITE ? "White in check" : "Black in check";
        else message = game.pos.side == WHITE ? "White to move" : "Black to move";
    }
    lv_label_set_text(status, message);
    lvx_btn_set_text_fmt(mode, "%s", vs_bot ? "BOT" : "2P");
}

static void reset(void)
{
    chess_reset(&game);
    source = -1;
    destination = -1;
    claim_mode = false;
}

static void move(int to, int promotion)
{
    if (claim_mode) {
        bool accepted = chess_claim_move(&game, source, to, promotion);
        if (accepted) claim_mode = false;
    } else if (chess_play(&game, source, to, promotion) && vs_bot &&
               game.pos.side == BLACK) {
        chess_bot(&game);
    }
    source = -1;
    destination = -1;
}

static void press(lv_event_t *e)
{
    if (!ready) return;
    int key = arc_key(e);
    if (key == BTN_NEW) reset();
    else if (key == BTN_MODE) {
        vs_bot = !vs_bot;
        reset();
    } else if (game.result != PLAYING) return;
    else if (key == BTN_DRAW) {
        if (!claim_mode && chess_claim(&game)) source = -1;
        else claim_mode = !claim_mode;
    } else if (destination >= 0) {
        static const int promote[] = {QUEEN, ROOK, BISHOP, KNIGHT};
        if (key >= BTN_QUEEN && key <= BTN_KNIGHT) move(destination, promote[key - BTN_QUEEN]);
    } else if (key < 64) {
        if (source == key) source = -1;
        else if (game.pos.board[key] * game.pos.side > 0) source = key;
        else if (source >= 0 && chess_legal(&game.pos, source, key)) {
            if (chess_promotes(&game.pos, source, key)) destination = key;
            else move(key, QUEEN);
        }
    }
    render();
}

int arcade_chess_create(void *page, lv_obj_t *parent, void *data)
{
    (void)page;
    (void)data;
    ready = false;
    lv_obj_t *root = arc_box(parent, 0, 0, 336, 480, ARCADE_BG);
    if (!root || !arc_label(root, 14, "CHESS")) return 0;
    status = arc_label(root, 47, "");
    if (!status) return 0;
    for (int sq = 0; sq < 64; ++sq) {
        int x = ORIGIN + (sq & 7) * CELL;
        int y = TOP + (7 - (sq >> 3)) * CELL;
        cells[sq] = arc_box(root, x, y, CELL, CELL, ARCADE_BG);
        if (!cells[sq]) return 0;
        lv_obj_add_flag(cells[sq], ARCADE_CLICKABLE);
        lv_obj_add_event_cb(cells[sq], press, ARCADE_EVENT_CLICKED, (void *)(intptr_t)sq);
        pieces[sq] = lv_image_create(cells[sq], 0);
        if (!pieces[sq]) return 0;
        lv_obj_clear_flag(pieces[sq], ARCADE_CLICKABLE);
        lv_obj_align(pieces[sq], LV_ALIGN_CENTER, 0, 0);
        drawn[sq] = 99;
        colors[sq] = 0;
    }
    static const char *const names[] = {"NEW", "2P", "DRAW"};
    for (int i = 0; i < 3; ++i) {
        controls[i] = arc_button(root, 16 + i * 104, 408, 96, 55, names[i], press, BTN_NEW + i);
        if (!controls[i]) return 0;
    }
    mode = controls[1];
    static const char *const options[] = {"Q", "R", "B", "N"};
    for (int i = 0; i < 4; ++i) {
        promotions[i] = arc_button(root, 16 + i * 78, 408, 70, 55, options[i], press, BTN_QUEEN + i);
        if (!promotions[i]) return 0;
    }
    reset();
    ready = true;
    render();
    return 0;
}
